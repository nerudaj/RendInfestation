#include "appstate/Game/engine/GameRulesEngine.hpp"
#include "appstate/Game/builders/ActorBuilder.hpp"
#include "appstate/Game/builders/GameSceneBuilder.hpp"
#include "appstate/Game/definitions/Constants.hpp"
#include "appstate/Game/utility/EntityUtility.hpp"
#include "appstate/Game/utility/SpawnUtility.hpp"
#include <algorithm>
#include <limits>
#include <print>

void GameRulesEngine::operator()(const event::ActorToMeshCollision& e)
{
    if (auto inventory = scene.actors.try_get<ProjectileInventory>(e.entity))
    {
        if (!(inventory->traits & ProjectileTraits::Bouncy))
        {
            EntityUtility::spawnDamageMarkerForProjectile(
                scene.actors, e.entity, inventory);
            eventQueue.pushEvent<event::ProjectileDestroyed>(e.entity);
        }
    }
}

void GameRulesEngine::operator()(const event::ActorToActorCollision& e)
{
    // NOTE: See PhysicsEngine's invariants - projectiles and damage
    // markers should always be the second entity in collision event.
    handleProjectileToActorCollision(e.entity2, e.entity1);
    handleDamageMarkerToActorCollision(e.entity2, e.entity1);
    handleTriggerToActorCollision(e.entity2, e.entity1);
}

void GameRulesEngine::operator()(const event::ActorBounced& e)
{
    auto&& inventory = scene.actors.try_get<ProjectileInventory>(e.entity);

    if (!inventory || !(inventory->traits & ProjectileTraits::Bouncy)) return;

    audio.playAttenuated(
        SoundId::ProjectileBounce,
        scene.actors.get<Collider>(e.entity),
        SoundChannel::Ambient);
}

void GameRulesEngine::operator()(const event::ActorStartedAttack& e)
{
    auto& skin = scene.actors.get<Skin>(e.entity);
    if (skin.kind == EntityKind::Player)
    {
        ++scene.status.shotsFired;
        eventQueue.pushEvent<event::ActorFiredWeapon>(e.entity);
    }
}

void GameRulesEngine::operator()(const event::ActorFiredWeapon& e)
{
    auto&& [lookDirection, shooterCollider, shooterBody, weaponInventory] =
        scene.actors.get<LookDirection, Collider, PhysicsBody, WeaponInventory>(
            e.entity);

    auto&& weapon = getActiveWeapon(weaponInventory);
    assert(weapon.timeTillFire <= sf::Time::Zero);

    const auto count = scene.skinCounts[weapon.projectileSkin];
    weapon.cooldown = weapon.cooldownBase
                      + (count == 0 ? 0u : count - 1u)
                            * weapon.progressiveCooldownRate
                            * weapon.cooldownBase;
    weapon.timeTillFire = weapon.cooldown;

    if (e.entity == scene.playerEntity)
    {
        const bool shootsBig =
            weapon.defaultProjectileInventory.traits & ProjectileTraits::Big;
        audio.playPovSound(
            weapon.soundId,
            shootsBig ? SoundPostProcess::DropPitch : SoundPostProcess::None);
    }
    else
    {
        audio.playAttenuated(weapon.soundId, shooterCollider);
    }

    const auto unitDirection = dgm::Math::toUnit(lookDirection.get());
    for (auto&& _ : std::views::iota(0, weapon.numShots))
    {
        std::ignore = _;
        const auto spread = rand() % (weapon.spread * 2) - weapon.spread;

        const auto direction =
            unitDirection.rotatedBy(sf::degrees(static_cast<float>(spread)));

        auto projectile = ActorBuilder::createProjectile(
            scene.actors,
            shooterCollider.getPosition(),
            dgm::Math::toUnit(direction),
            atlas,
            weapon);

        auto&& projectileCollider = scene.actors.get<Collider>(projectile);

        const auto spawnOffset = dgm::Math::toUnit(direction)
                                 * (projectileCollider.getRadius()
                                    + shooterCollider.getRadius() + 1.f);
        projectileCollider.move(spawnOffset);
    }

    shooterBody.forward += -unitDirection * weapon.kickback;
}

void GameRulesEngine::operator()(const event::ProjectileDestroyed& e)
{
    auto&& inventory =
        scene.actors.get<ProjectileInventory>(e.projectileEntity);

    if (inventory.traits & ProjectileTraits::Explosive)
    {
        audio.playAttenuated(
            SoundId::Explosion,
            scene.actors.get<Collider>(e.projectileEntity),
            SoundChannel::Ambient);
    }

    if (inventory.traits & ProjectileTraits::SplitOnHit)
    {
        EntityUtility::shatterProjectile(scene.actors, e.projectileEntity);
    }
    else if (inventory.traits & ProjectileTraits::ShrapnellingBounce)
    {
        EntityUtility::shatterBounceProjectile(
            scene.actors, e.projectileEntity);
    }

    eventQueue.pushEvent<event::ObjectDestroyed>(e.projectileEntity);
}

void GameRulesEngine::operator()(const event::DoorOpened& e)
{
    auto&& collider = scene.actors.get<Collider>(e.doorEntity);
    collider.options.disabled = true;
    collider.options.nonblocking = true;
}

void GameRulesEngine::operator()(const event::DoorStartsClosing& e)
{
    auto&& collider = scene.actors.get<Collider>(e.doorEntity);
    collider.options.disabled = false;
    collider.options.nonblocking = false;
}

void GameRulesEngine::operator()(const event::ActorIsFalling& e)
{
    // Prevent further ragdolling once falling
    scene.actors.get<PhysicsBody>(e.entity).pinned = true;

    auto& skin = scene.actors.get<Skin>(e.entity);
    skin.scale -= FALL_SPEED * e.deltaTime;
    if (skin.scale <= 0.f)
    {
        skin.scale = 0.f;
        eventQueue.pushEvent<event::ObjectDestroyed>(e.entity);
    }

    if (auto&& einput = scene.actors.try_get<EntityInput>(e.entity))
    {
        einput->get()->freeze();
    }
}

void GameRulesEngine::operator()(const event::ObjectDestroyed& e)
{
    /* WHY THE TRACKER?
     * Since I moved PhysicsEngine to FixedUpdate, it can trigger multiple
     * times per single frame. If enemy is falling, it will emit one
     * event::ActorIsFalling per update.
     *
     * If the actor dies due to fall damage while there are other
     * event::ActorIsFalling in flight, the event::ObjectDestroyed gets emitted
     * multiple times.
     *
     * This gate filters out these excess events (amd possibly other excess
     * events, for example for projectiles).
     */
    if (perFrameKilledEnemyTracker.contains(e.entity)) return;
    perFrameKilledEnemyTracker.insert(e.entity);

    auto [skin, health] = scene.actors.try_get<Skin, Health>(e.entity);
    if (skin && skin->kind == EntityKind::Npc)
    {
        assert(skin->skinType != SkinType::Turret);
        eventQueue.pushEvent<event::EnemyNpcKilled>(skin->skinType);

        ActorBuilder::createParticleSystem(
            scene.actors,
            scene.actors.get<Collider>(e.entity).getPosition(),
            sf::Vector2f { 0.f, -1.f },
            ParticleSystemKind::BloodSpatter);

        if (health)
        {
            audio.playAttenuated(
                health->deathSound, scene.actors.get<Collider>(e.entity));
        }
    }
    // turrets also have entity kind player
    else if (
        skin && skin->skinType == SkinType::PlayerDefault
        && skin->kind == EntityKind::Player
        && scene.playerEntityLower != entt::null
        // There might be multiple "PlayerKilled" events in
        // a single frame, so prevent double-killing of the player
        && !scene.actors.any_of<StatusEffectInvincibility>(scene.playerEntity))
    {
        eventQueue.pushEvent<event::PlayerKilled>();
    }
}

void GameRulesEngine::operator()(const event::ActorDamaged& e)
{
    if (scene.actors.any_of<StatusEffectInvincibility>(e.entity)) return;

    auto&& health = scene.actors.try_get<Health>(e.entity);
    if (!health) return;

    auto&& body = scene.actors.get<PhysicsBody>(e.entity);

    const float damageMultiplier =
        scene.actors.any_of<StatusEffectFrozen>(e.entity)
            ? FROSTBURN_DAMAGE_MULTIPLICATOR
            : 1.f;

    health->value -= static_cast<int>(e.damageAmount * damageMultiplier);

    for (auto&& type : e.contractedStatusEffects)
    {
        EntityUtility::applyStatusEffect(scene.actors, e.entity, type);
    }

    if (e.impactForce.length() == 0.f || body.pinned) return;

    if (!body.ragdoll)
    {
        auto future = scene.actors.create();
        auto callback = scene.actors.emplace<TimedScript>(
            future,
            sf::seconds(0.5f),
            [&, entity = e.entity]
            {
                auto body2 = scene.actors.try_get<PhysicsBody>(entity);
                if (!body2) return;

                // Turn back original physics body behavior
                body2->ragdoll = false;
                body2->friction = ACTOR_FRICTION;
            });
    }

    // Turn the body into ragdoll
    body.forward += e.impactForce;
    body.ragdoll = true;
    body.friction = RAGDOLL_FRICTION;
}

void GameRulesEngine::operator()(const event::WaveEnded&)
{
    if (shallGainEmergencyRevive())
    {
        scene.playerInventory.emergencyReviveActive = true;
        eventQueue.pushEvent<event::EmergencyReviveAcquired>();
    }

    auto&& health = scene.actors.try_get<Health>(scene.playerEntity);
    if (!health) return;

    *health = Health(std::clamp(
        health->value + 10, 0, scene.playerInventory.playerMaxHealth));

    assert(scene.survivalContext);
    scene.status.waveBeaten = scene.survivalContext->wave;
}

void GameRulesEngine::operator()(const event::PlayerKilled&)
{
    if (!scene.playerInventory.emergencyReviveActive)
    {
        eventQueue.pushEvent<event::PlayerKilledForGood>();
        return;
    }

    // Respawn at location
    auto&& [collider, health] =
        scene.actors.get<Collider, Health>(scene.playerEntity);
    collider.setPosition(SpawnUtility::getIdealPlayerRespawnLocation(scene));
    health = Health(scene.playerInventory.playerMaxHealth);
    scene.playerInventory.emergencyReviveActive = false;

    EntityUtility::applyStatusEffect(
        scene.actors, scene.playerEntity, StatusEffectType::Invincibility);

    eventQueue.pushEvent<event::PlayerRevived>();
}

void GameRulesEngine::operator()(const event::PlayerKilledForGood&)
{
    audio.playPovSound(SoundId::PlayerDeathScream);
    scene.status.finished = true;
    scene.actors.destroy(scene.playerEntityLower);
    scene.playerEntityLower = entt::null;
    scene.actors.remove<EntityInput>(scene.playerEntity);
    scene.actors.remove<Health>(scene.playerEntity);
}

void GameRulesEngine::update(const dgm::Time& time)
{
    perFrameKilledEnemyTracker.clear();

    // NOTE: TimedScript probably should've just been an Interval
    // with custom destruction logic
    for (auto&& [entity, interval] : scene.actors.view<Interval>().each())
    {
        if (interval.timer > sf::Time::Zero)
        {
            interval.timer -= time.getElapsed();
        }
    }

    for (auto&& [entity, script] : scene.actors.view<TimedScript>().each())
    {
        if (script.timer > sf::Time::Zero)
            script.timer -= time.getElapsed();
        else
        {
            script.callback();
            eventQueue.pushEvent<event::ObjectDestroyed>(entity);
        }
    }
}

void GameRulesEngine::handleProjectileToActorCollision(
    entt::entity projectile, entt::entity actor)
{
    auto inventory = scene.actors.try_get<ProjectileInventory>(projectile);
    if (!inventory) return;

    auto skin = scene.actors.try_get<Skin>(actor);
    if (!skin) return;

    if (skin->kind == inventory->originator) return;

    const bool isPasshtruLandmine =
        inventory->traits & ProjectileTraits::Passthru
        && inventory->traits & ProjectileTraits::Explosive
        && inventory->traits & ProjectileTraits::Shrapnels;
    if (isPasshtruLandmine) return;

    EntityUtility::spawnDamageMarkerForProjectile(
        scene.actors, projectile, inventory);

    if (inventory->traits & ProjectileTraits::Passthru) return;

    eventQueue.pushEvent<event::ProjectileDestroyed>(projectile);
}

void GameRulesEngine::handleDamageMarkerToActorCollision(
    entt::entity marker, entt::entity actor)
{
    auto inventory = scene.actors.try_get<DamageMarkerInventory>(marker);
    if (!inventory) return;

    auto [skin, health] = scene.actors.try_get<Skin, Health>(actor);
    if (!skin || !health || skin->kind == inventory->originator) return;

    auto&& contractedStatusEffect = std::vector<StatusEffectType>();
    for (auto&& [type, chance] : inventory->statusEffectChances)
    {
        const auto roll = rand() % 100;
        if (roll / 100.f <= chance) contractedStatusEffect.push_back(type);
    }

    eventQueue.pushEvent<event::ActorDamaged>(
        actor,
        inventory->damage,
        inventory->impactForceImpulse,
        inventory->statusEffectChances
            | uni::views::filter(
                [](const std::pair<StatusEffectType, float>& kv)
                {
                    const auto roll = rand() % 100;
                    return roll / 100.f <= kv.second;
                })
            | uni::views::keys | uni::ranges::to<std::vector>());
}

void GameRulesEngine::handleTriggerToActorCollision(
    entt::entity triggerIdx, entt::entity actorIdx)
{
    // Nobody except for the player can interact with stuff
    auto skin = scene.actors.try_get<Skin>(actorIdx);
    if (!skin || skin->skinType != SkinType::PlayerDefault) return;

    if (auto&& inventory =
            scene.actors.try_get<DelayedOnLeaveTriggerInventory>(triggerIdx))
    {
        inventory->delay = BASE_DOOR_CLOSE_DELAY;
        auto&& targetSkin = scene.actors.get<Skin>(inventory->targetEntity);

        if (targetSkin.animation.getStateName() == DOOR_CLOSED_ANIMATION_STATE)
        {
            targetSkin.animation.setState(
                DOOR_OPENING_ANIMATION_STATE, "looping"_false);
        }
    }
    else if (
        auto&& inventory2 =
            scene.actors.try_get<InteractionTriggerInventory>(triggerIdx))
    {
        scene.interactionTrigger = *inventory2;
    }
}

bool GameRulesEngine::shallGainEmergencyRevive() const noexcept
{
    if (scene.playerInventory.emergencyReviveActive)
        return false;
    else if (!scene.survivalContext)
        return false;

    const auto wave = scene.survivalContext->wave;

    // nobody is ever going to reach wave 40 :)
    return wave == 5 || wave == 20 || wave == 40 || wave == 80;
}
