#pragma once

#include "appstate/Game/definitions/Components.hpp"
#include "appstate/Game/definitions/Constants.hpp"
#include <SFML/System/Time.hpp>
#include <entt/entt.hpp>

class [[nodiscard]] EntityUtility final
{
public:
    static void destroyProp(entt::registry& actors, entt::entity entity);

    static void
    shatterProjectile(entt::registry& actors, entt::entity projectile);

    static void
    shatterBounceProjectile(entt::registry& actors, entt::entity projectile);

    template<class EffectType>
    static void applyStatusEffect(
        entt::registry& actors, entt::entity target, const sf::Time duration)
    {
        actors.emplace<EffectType>(target);

        auto future = actors.create();
        actors.emplace<TimedScript>(
            future,
            duration,
            [target = target, &actors] { actors.erase<EffectType>(target); });
    }

    template<>
    void applyStatusEffect<StatusEffectFrozen>(
        entt::registry& actors, entt::entity target, const sf::Time duration)
    {
        if (actors.any_of<StatusEffectFrozen>(target)) return;

        {
            auto&& body = actors.try_get<PhysicsBody>(target);
            if (!body) return;

            actors.emplace<StatusEffectFrozen>(target, body->maxSpeed);
            actors.get<PhysicsBody>(target).maxSpeed *=
                FROSTBURN_SPEED_MULTIPLIER;
        }

        auto future = actors.create();
        actors.emplace<TimedScript>(
            future,
            duration,
            [target = target, &actors]
            {
                auto&& [body, effect] =
                    actors.try_get<PhysicsBody, StatusEffectFrozen>(target);
                if (body && effect) body->maxSpeed = effect->oldMaxSpeed;
                if (effect) actors.erase<StatusEffectFrozen>(target);
            });
    }

    static void applyStatusEffect(
        entt::registry& actors,
        entt::entity target,
        const StatusEffectType type)
    {
        switch (type)
        {
            using enum StatusEffectType;

        case None:
            break;
        case Invincibility:
            applyStatusEffect<StatusEffectInvincibility>(
                actors, target, RESPAWN_INVINCIBILITY_DURATION);
            break;
        case Frost:
            applyStatusEffect<StatusEffectFrozen>(
                actors, target, FROSTBURN_DURATION);
            break;
        default:
            break;
        }
    }

    static void spawnDamageMarkerForProjectile(
        entt::registry& actors,
        entt::entity projectile,
        ProjectileInventory* inventory);
};
