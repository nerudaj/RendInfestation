#include "appstate/Game/engine/AiEngine.hpp"
#include "appstate/Game/definitions/EnemyConstants.hpp"
#include "misc/Compatibility.hpp"
#include <DGM/classes/Raycaster.hpp>
#include <fsm/Builder.hpp>

void AiEngine::operator()(const event::ObjectDestroyed& e)
{
    auto&& blackboard = scene.actors.try_get<NpcBlackboard>(e.entity);
    if (blackboard && blackboard->hasBorrowedAttackTicket)
        ++scene.attackTickets;
}

void AiEngine::update(const dgm::Time&)
{
    // loop over all npcs (they have NpcInputs)
    // throw their logic into some FSM
    // update input

    for (auto&& [entity, blackboard] :
         scene.actors.view<NpcBlackboard>().each())
    {
        blackboard.input.clearInputs();
        updateBorrowedAttackTicket(blackboard);

        fsmsByKind.at(std::to_underlying(blackboard.kind)).tick(blackboard);
    }
}

void AiEngine::updateBorrowedAttackTicket(NpcBlackboard& blackboard)
{
    assert(blackboard.ownerEntity != entt::null);
    if (!scene.actors.any_of<EnemyTag>(blackboard.ownerEntity)) return;

    if (!blackboard.hasBorrowedAttackTicket) return;

    // When no longer playing attack animation, return attack ticket
    auto&& skin = scene.actors.get<Skin>(blackboard.ownerEntity);
    if (!skin.animation.getStateName().contains("attack"))
    {
        blackboard.hasBorrowedAttackTicket = false;
        ++scene.attackTickets;
    }
}

void AiEngine::waitTillAttackFinishes(NpcBlackboard& blackboard)
{
    const auto& actors = blackboard.scene.actors;
    blackboard.input.setAimDirection(dgm::Math::toUnit(
        actors.get<Collider>(blackboard.targetEntity).getPosition()
        - actors.get<Collider>(blackboard.ownerEntity).getPosition()));
}

void AiEngine::attack(NpcBlackboard& blackboard)
{
    if (blackboard.kind != NpcKind::Turret)
    {
        assert(blackboard.scene.attackTickets > 0);
        --blackboard.scene.attackTickets;
        blackboard.hasBorrowedAttackTicket = true;
    }

    blackboard.input.setShooting(true);
}

void AiEngine::moveTowardsWaypoint(NpcBlackboard& blackboard)
{
    assert(blackboard.waypoint);
    const auto position =
        blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
            .getPosition();
    const auto direction = dgm::Math::toUnit(*blackboard.waypoint - position);
    moveInDirection(blackboard, direction);
}

void AiEngine::moveTowardsTarget(NpcBlackboard& blackboard)
{
    const auto direction = getDirectionToTarget(blackboard);
    moveInDirection(blackboard, direction);
}

void AiEngine::generateWaypointInFrontOfTarget(NpcBlackboard& blackboard)
{
    const auto& actors = blackboard.scene.actors;

    const auto targetPosition =
        actors.get<Collider>(blackboard.targetEntity).getPosition();
    const auto targetDirection =
        actors.get<LookDirection>(blackboard.targetEntity).get();

    const auto raycasterResult = dgm::Raycaster::raycast(
        targetPosition, targetDirection, blackboard.scene.levelMesh);
    const auto directionToHit = raycasterResult.hitLocation - targetPosition;

    // NOTE: multiplying by 0.9f so the target location doesn't lie in a solid
    // wall
    computePathAndUpdateWaypoint(
        targetPosition + directionToHit * 0.9f,
        blackboard.scene.navMesh,
        blackboard);
}

void AiEngine::generateWaypointBehindOfTarget(NpcBlackboard& blackboard)
{
    const auto& actors = blackboard.scene.actors;

    const auto targetPosition =
        actors.get<Collider>(blackboard.targetEntity).getPosition();
    const auto targetDirection =
        actors.get<LookDirection>(blackboard.targetEntity).get();

    // NOTE: Inverted targetDirection
    const auto raycasterResult = dgm::Raycaster::raycast(
        targetPosition, -targetDirection, blackboard.scene.levelMesh);
    const auto directionToHit = raycasterResult.hitLocation - targetPosition;

    // FIX: Source position might get "poisoned" if target is falling
    // into a hole, which results in invalid hitLocation computed
    if (raycasterResult.hitLocation.x < 0 || raycasterResult.hitLocation.y < 0
        || raycasterResult.hitLocation.x
               >= blackboard.scene.levelMesh.getDataSize().x
                      * blackboard.scene.levelMesh.getVoxelSize().x
        || raycasterResult.hitLocation.y
               >= blackboard.scene.levelMesh.getDataSize().y
                      * blackboard.scene.levelMesh.getVoxelSize().y)
    {
        assert(false);
        return;
    }

    // NOTE: multiplying by 0.9f so the target location doesn't lie in a solid
    // wall
    computePathAndUpdateWaypoint(
        targetPosition + directionToHit * 0.9f,
        blackboard.scene.navMesh,
        blackboard);
}

void AiEngine::generateWaypointShortestPath(NpcBlackboard& blackboard)
{
    computePathAndUpdateWaypoint(
        blackboard.scene.actors.get<Collider>(blackboard.targetEntity)
            .getPosition(),
        blackboard.scene.navMesh,
        blackboard);
}

void AiEngine::generateWaypointForFlyingNpc(NpcBlackboard& blackboard)
{
    computePathAndUpdateWaypoint(
        blackboard.scene.actors.get<Collider>(blackboard.targetEntity)
            .getPosition(),
        blackboard.scene.altNavMesh,
        blackboard);
}

void AiEngine::lookAtTarget(NpcBlackboard& blackboard)
{
    waitTillAttackFinishes(blackboard);
}

void AiEngine::choosePlayerAsTarget(NpcBlackboard& blackboard)
{
    blackboard.targetEntity = blackboard.scene.playerEntity;
}

void AiEngine::chooseTargetForEnemyNpc(NpcBlackboard& blackboard)
{
    if (auto entity = chooseTarget(
            EntityKind::Player,
            blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
                .getPosition(),
            blackboard.scene.actors))
    {
        blackboard.targetEntity = *entity;
    }
}

void AiEngine::chooseTargetForFriendlyNpc(NpcBlackboard& blackboard)
{
    if (auto entity = chooseTarget(
            EntityKind::Npc,
            blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
                .getPosition(),
            blackboard.scene.actors))
    {
        blackboard.targetEntity = *entity;
    }
}

void AiEngine::invalidateWaypoint(NpcBlackboard& blackboard)
{
    blackboard.waypoint.reset();
}

void AiEngine::triggerBigheadSelfDestruct(NpcBlackboard& blackboard)
{
    auto&& inventory =
        blackboard.scene.actors.get<WeaponInventory>(blackboard.ownerEntity);
    inventory.swapWeapon();

    blackboard.scene.actors.get<Skin>(blackboard.ownerEntity)
        .animation.setState(DEATH_ANIMATION_STATE);
}

// ==========
// PREDICATES
// ==========

bool AiEngine::isTargetVisible(const NpcBlackboard& blackboard)
{
    return dgm::Raycaster::hasDirectVisibility(
        blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
            .getPosition(),
        blackboard.scene.actors.get<Collider>(blackboard.targetEntity)
            .getPosition(),
        blackboard.scene.levelMesh);
}

bool AiEngine::isTargetVisibleOnAltMesh(const NpcBlackboard& blackboard)
{
    return dgm::Raycaster::hasDirectVisibility(
        blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
            .getPosition(),
        blackboard.scene.actors.get<Collider>(blackboard.targetEntity)
            .getPosition(),
        blackboard.scene.altLevelMesh);
}

bool AiEngine::isTargetInMeleeRange(const NpcBlackboard& blackboard)
{
    return getDirectionToTarget(blackboard).length() <= 20.f;
}

bool AiEngine::isTargetInShootingRange(const NpcBlackboard& blackboard)
{
    return getDirectionToTarget(blackboard).length() <= 160.f;
}

bool AiEngine::isOwnerIdleOrWalking(const NpcBlackboard& blackboard)
{
    const auto& name = blackboard.scene.actors.get<Skin>(blackboard.ownerEntity)
                           .animation.getStateName();
    return name == WALK_ANIMATION_STATE || name == IDLE_ANIMATION_STATE;
}

bool AiEngine::hasNpcReachedWaypoint(const NpcBlackboard& blackboard)
{
    if (!blackboard.waypoint) return true;

    if (blackboard.waypoint == sf::Vector2f {}) return true;
    const auto position =
        blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
            .getPosition();
    return (position - *blackboard.waypoint).length() <= 1.f;
}

bool AiEngine::isTargetVisibleForShooting(const NpcBlackboard& blackboard)
{
    return dgm::Raycaster::hasDirectVisibility(
        blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
            .getPosition(),
        blackboard.scene.actors.get<Collider>(blackboard.targetEntity)
            .getPosition(),
        blackboard.scene.altLevelMesh);
}

bool AiEngine::isGunReady(const NpcBlackboard& blackboard)
{
    auto&& weaponInventory = blackboard.scene.actors.try_get<WeaponInventory>(
        blackboard.ownerEntity);
    if (!weaponInventory) return false;

    return weaponInventory->weapons[weaponInventory->activeWeapon].timeTillFire
           <= sf::Time::Zero;
}

bool AiEngine::isTargetValidAndVisibleAndInShootingRange(
    const NpcBlackboard& blackboard)
{
    return hasValidTarget(blackboard) && isTargetVisibleForShooting(blackboard)
           && isTargetInShootingRange(blackboard);
}

bool AiEngine::enemyOnly_isTargetEligibleForMeleeAttacking(
    const NpcBlackboard& blackboard)
{
    return isTargetInMeleeRange(blackboard)
           && blackboard.scene.attackTickets > 0;
}

bool AiEngine::enemyOnly_isTargetEligibleForRangedAttacking(
    const NpcBlackboard& blackboard)
{
    return isTargetValidAndVisibleAndInShootingRange(blackboard)
           && blackboard.scene.skinCounts[SkinType::Fireball] <= 2
           && blackboard.scene.attackTickets > 0;
}

bool AiEngine::thereAreNoMoreAttackTickets(const NpcBlackboard& blackboard)
{
    return blackboard.scene.attackTickets == 0;
}

bool AiEngine::shouldTriggerSelfDestruct(const NpcBlackboard& blackboard)
{
    auto&& health =
        blackboard.scene.actors.try_get<Health>(blackboard.ownerEntity);
    assert(health);
    if (!health) return false;

    auto&& skin = blackboard.scene.actors.get<Skin>(blackboard.ownerEntity);
    return health->value * 3 < ENEMY_CONFIGS.at(skin.skinType).health; // 30%
}

// =====
// UTILS
// =====
sf::Vector2f AiEngine::getDirectionToTarget(const NpcBlackboard& blackboard)
{
    const auto position =
        blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
            .getPosition();
    const auto targetPosition =
        blackboard.scene.actors.get<Collider>(blackboard.targetEntity)
            .getPosition();
    return targetPosition - position;
}

void AiEngine::moveInDirection(
    NpcBlackboard& blackboard, const sf::Vector2f& direction)
{
    const auto unitDirection = dgm::Math::toUnit(direction);
    blackboard.input.setForward(unitDirection);
    blackboard.input.setAimDirection(unitDirection);
}

void AiEngine::computePathAndUpdateWaypoint(
    const sf::Vector2f& targetPosition,
    dgm::WorldNavMesh& navigationMesh,
    NpcBlackboard& blackboard)
{
    const auto position =
        blackboard.scene.actors.get<Collider>(blackboard.ownerEntity)
            .getPosition();

    try
    {
        auto path = navigationMesh.computePath(position, targetPosition);
        if (!path.isTraversed())
            blackboard.waypoint = path.getCurrentPoint().coord;
    }
    catch (...)
    {
        /* it happened to me that the target was outside of the play area */
    }
}

std::optional<entt::entity> AiEngine::chooseTarget(
    EntityKind eligibleEntityKind,
    const sf::Vector2f& thisEntityPosition,
    const entt::registry& actors)
{
    using EntityPositionPair = std::pair<entt::entity, sf::Vector2f>;

    auto&& targets = std::vector<EntityPositionPair>();

    for (auto&& [entity, collider, skin] : actors.view<Collider, Skin>().each())
    {
        if (skin.kind != eligibleEntityKind) continue;

        targets.push_back({ entity, collider.getPosition() });
    }

    uni::ranges::sort(
        targets,
        [&](const EntityPositionPair& a, const EntityPositionPair& b) -> bool
        {
            const auto aDist = (a.second - thisEntityPosition).lengthSquared();
            const auto bDist = (b.second - thisEntityPosition).lengthSquared();
            return aDist < bDist;
        });

    if (targets.empty()) return std::nullopt;
    return targets.front().first;
}

#define NOT(x) [](const NpcBlackboard& b) -> bool { return !x(b); }

fsm::Fsm<NpcBlackboard> AiEngine::buildFsmForScuttlebug()
{
    // clang-format off
    return fsm::Builder<NpcBlackboard>()
        .withErrorMachine()
            .useGlobalEntryCondition(NOT(hasValidTarget))
                .withEntryState("Start")
                    .exec(chooseTargetForEnemyNpc)
                    .andRestart()
            .done()
        .withMainMachine()
            .withEntryState("Start")
                .when(enemyOnly_isTargetEligibleForMeleeAttacking)
                    .goToState("Attack")
                .orWhen(isTargetVisible)
                    .goToState("InvalidateWaypoint")
                .orWhen(hasNpcReachedWaypoint)
                    .goToState("GenerateWaypoint")
                .otherwiseExec(moveTowardsWaypoint)
                .andLoop()
            .withState("InvalidateWaypoint")
                .exec(invalidateWaypoint)
                .andGoToState("MoveTowardsTarget")
            .withState("MoveTowardsTarget")
                .when(enemyOnly_isTargetEligibleForMeleeAttacking)
                    .goToState("Attack")
                .orWhen(NOT(isTargetVisible))
                    .goToState("Start")
                .otherwiseExec(moveTowardsTarget)
                .andLoop()
            .withState("GenerateWaypoint")
                .exec(generateWaypointInFrontOfTarget)
                .andGoToState("Start")
            .withState("Attack")
                .when(thereAreNoMoreAttackTickets)
                    .goToState("Start")
                .otherwiseExec(attack)
                .andGoToState("WaitUntilAttackFinishes")
            .withState("WaitUntilAttackFinishes")
                .when(isOwnerIdleOrWalking)
                    .goToState("Start")
                .otherwiseExec(waitTillAttackFinishes)
                .andLoop()
        .done()
    .build();
    // clang-format on
}

fsm::Fsm<NpcBlackboard> AiEngine::buildFsmForGreaterScuttlebug()
{
    // clang-format off
    return fsm::Builder<NpcBlackboard>()
        .withErrorMachine()
            .useGlobalEntryCondition(NOT(hasValidTarget))
                .withEntryState("Start")
                    .exec(chooseTargetForEnemyNpc)
                    .andRestart()
            .done()
        .withMainMachine()
            .withEntryState("Start")
                .when(enemyOnly_isTargetEligibleForMeleeAttacking)
                    .goToState("Attack")
                .orWhen(isTargetVisible)
                    .goToState("InvalidateWaypoint")
                .orWhen(hasNpcReachedWaypoint)
                    .goToState("GenerateWaypoint")
                .otherwiseExec(moveTowardsWaypoint)
                .andLoop()
            .withState("InvalidateWaypoint")
                .exec(invalidateWaypoint)
                .andGoToState("MoveTowardsTarget")
            .withState("MoveTowardsTarget")
                .when(enemyOnly_isTargetEligibleForMeleeAttacking)
                    .goToState("Attack")
                .orWhen(NOT(isTargetVisible))
                    .goToState("Start")
                .otherwiseExec(moveTowardsTarget)
                .andLoop()
            .withState("GenerateWaypoint")
                .exec(generateWaypointBehindOfTarget)
                .andGoToState("Start")
            .withState("Attack")
                .when(thereAreNoMoreAttackTickets)
                    .goToState("Start")
                .otherwiseExec(attack)
                .andGoToState("WaitUntilAttackFinishes")
            .withState("WaitUntilAttackFinishes")
                .when(isOwnerIdleOrWalking)
                    .goToState("Start")
                .otherwiseExec(waitTillAttackFinishes)
                .andLoop()
        .done()
    .build();
    // clang-format on
}

fsm::Fsm<NpcBlackboard> AiEngine::buildFsmForBighead()
{
    // clang-format off
    return fsm::Builder<NpcBlackboard>()
        .withErrorMachine()
            .useGlobalEntryCondition(NOT(hasValidTarget))
                .withEntryState("Start")
                    .exec(choosePlayerAsTarget)
                    .andRestart()
            .done()
        .withMainMachine()
            .withEntryState("Start")
                .when(shouldTriggerSelfDestruct)
                    .goToState("StartSelfDestruct")
                .orWhen(enemyOnly_isTargetEligibleForMeleeAttacking)
                    .goToState("Attack")
                .orWhen(isTargetVisible)
                    .goToState("InvalidateWaypoint")
                .orWhen(hasNpcReachedWaypoint)
                    .goToState("GenerateWaypoint")
                .otherwiseExec(moveTowardsWaypoint)
                .andLoop()
            .withState("InvalidateWaypoint")
                .exec(invalidateWaypoint)
                .andGoToState("MoveTowardsTarget")
            .withState("MoveTowardsTarget")
                .when(shouldTriggerSelfDestruct)
                    .goToState("StartSelfDestruct")
                .orWhen(enemyOnly_isTargetEligibleForMeleeAttacking)
                    .goToState("Attack")
                .orWhen(NOT(isTargetVisible))
                    .goToState("Start")
                .otherwiseExec(moveTowardsTarget)
                .andLoop()
            .withState("GenerateWaypoint")
                .exec(generateWaypointShortestPath)
                .andGoToState("Start")
            .withState("Attack")
                .when(thereAreNoMoreAttackTickets)
                    .goToState("Start")
                .otherwiseExec(attack)
                .andGoToState("WaitUntilAttackFinishes")
            .withState("WaitUntilAttackFinishes")
                .when(isOwnerIdleOrWalking)
                    .goToState("Start")
                .otherwiseExec(waitTillAttackFinishes)
                .andLoop()
            .withState("StartSelfDestruct")
                .exec(triggerBigheadSelfDestruct)
                .andGoToState("SelfDestructing")
            .withState("SelfDestructing")
                .exec(doNothing)
                .andLoop()
        .done()
    .build();
    // clang-format on
}

fsm::Fsm<NpcBlackboard> AiEngine::buildFsmForBeholder()
{
    // clang-format off
    return fsm::Builder<NpcBlackboard>()
        .withErrorMachine()
            .useGlobalEntryCondition(NOT(hasValidTarget))
                .withEntryState("Start")
                    .exec(choosePlayerAsTarget)
                    .andRestart()
            .done()
        .withMainMachine()
            .withEntryState("Start")
                .when(enemyOnly_isTargetEligibleForRangedAttacking)
                    .goToState("Attack")
                .orWhen(isTargetVisibleOnAltMesh)
                    .goToState("InvalidateWaypoint")
                .orWhen(hasNpcReachedWaypoint)
                    .goToState("GenerateWaypoint")
                .otherwiseExec(moveTowardsWaypoint)
                .andLoop()
            .withState("InvalidateWaypoint")
                .exec(invalidateWaypoint)
                .andGoToState("MoveTowardsTarget")
            .withState("MoveTowardsTarget")
                .when(enemyOnly_isTargetEligibleForRangedAttacking)
                    .goToState("Attack")
                .orWhen(NOT(isTargetVisible))
                    .goToState("Start")
                .otherwiseExec(moveTowardsTarget)
                .andLoop()
            .withState("GenerateWaypoint")
                .exec(generateWaypointForFlyingNpc)
                .andGoToState("Start")
            .withState("Attack")
                .when(thereAreNoMoreAttackTickets)
                    .goToState("Start")
                .otherwiseExec(attack)
                .andGoToState("WaitUntilAttackFinishes")
            .withState("WaitUntilAttackFinishes")
                .when(isOwnerIdleOrWalking)
                    .goToState("Start")
                .otherwiseExec(waitTillAttackFinishes)
                .andLoop()
        .done()
    .build();
    // clang-format on
}

fsm::Fsm<NpcBlackboard> AiEngine::buildFsmForTurretNpc()
{
    // clang-format off
    return fsm::Builder<NpcBlackboard>()
        .withErrorMachine()
            .useGlobalEntryCondition(NOT(hasValidTarget))
                .withEntryState("Sink")
                    .exec(chooseTargetForFriendlyNpc)
                    .andRestart()
            .done()
        .withMainMachine()
            .withEntryState("Start")
                .exec(chooseTargetForFriendlyNpc)
                .andGoToState("WaitingForSpawnToFinish")
            .withState("WaitingForSpawnToFinish")
                .when(isOwnerIdleOrWalking)
                    .goToState("Idle")
                .otherwiseExec(doNothing)
                .andLoop()
            .withState("Idle")
                .when(NOT(isTargetValidAndVisibleAndInShootingRange))
                    .goToState("Start")
                .otherwiseExec(lookAtTarget)
                .andGoToState("WaitForGunReady")
            .withState("WaitForGunReady")
                .when(NOT(isTargetValidAndVisibleAndInShootingRange))
                    .goToState("Start")
                .orWhen(isGunReady)
                    .goToState("Attack")
                .otherwiseExec(lookAtTarget)
                .andLoop()
            .withState("Attack")
            .exec(attack)
            .andGoToState("WaitUntilAttackFinishes")
        .withState("WaitUntilAttackFinishes")
            .when(isOwnerIdleOrWalking)
                .goToState("Idle")
            .otherwiseExec(lookAtTarget)
            .andLoop()
        .done()
    .build();
    // clang-format on
}

#undef NOT
