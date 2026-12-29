#pragma once

#include "appstate/Game/definitions/GameEvents.hpp"
#include "appstate/Game/definitions/GameScene.hpp"
#include "appstate/Game/definitions/NpcBlackboard.hpp"
#include "appstate/Game/enums/NpcKind.hpp"
#include <DGM/classes/Time.hpp>
#include <array>
#include <fsm/Fsm.hpp>
#include <fsm/logging/CsvLogger.hpp>
#include <map>

#ifdef _DEBUG
// #define FSM_LOGGING_ENABLED 0
#endif

class [[nodiscard]] AiEngine final
{
public:
    AiEngine(GameScene& _scene)
        : scene(_scene)
#ifdef FSM_LOGGING_ENABLED
        , logger("ai_log.csv")
#endif
        , fsmsByKind(std::array { buildFsmForScuttlebug(),
                                  buildFsmForGreaterScuttlebug(),
                                  buildFsmForBighead(),
                                  buildFsmForBeholder(),
                                  buildFsmForTurretNpc() })
    {
#ifdef FSM_LOGGING_ENABLED
        for (auto& fsm : fsmsByKind)
            fsm.setLogger(logger);
#endif
    }

public:
    void operator()(const event::ObjectDestroyed& e);

    void operator()(const auto&) {}

    void setAttackTicketCount(int newCount)
    {
        scene.attackTickets = newCount;
    }

    void update(const dgm::Time& time);

private:
    void updateBorrowedAttackTicket(NpcBlackboard& blackboard);

private: // Actions
    static void waitTillAttackFinishes(NpcBlackboard& blackboard);

    static void attack(NpcBlackboard& blackboard);

    static void moveTowardsWaypoint(NpcBlackboard& blackboard);

    static void moveTowardsTarget(NpcBlackboard& blackboard);

    static void generateWaypointInFrontOfTarget(NpcBlackboard& blackboard);

    static void generateWaypointBehindOfTarget(NpcBlackboard& blackboard);

    static void generateWaypointShortestPath(NpcBlackboard& blackboard);

    static void generateWaypointForFlyingNpc(NpcBlackboard& blackboard);

    static void lookAtTarget(NpcBlackboard& blackboard);

    static void choosePlayerAsTarget(NpcBlackboard& blackboard);

    static void chooseTargetForEnemyNpc(NpcBlackboard& blackboard);

    static void chooseTargetForFriendlyNpc(NpcBlackboard& blackboard);

    static void invalidateWaypoint(NpcBlackboard& blackboard);

    static void triggerBigheadSelfDestruct(NpcBlackboard& blackboard);

    static void doNothing(NpcBlackboard&) {}

private: // Predicates
    static bool isTargetVisible(const NpcBlackboard& blackboard);

    static bool isTargetVisibleOnAltMesh(const NpcBlackboard& blackboard);

    static bool isTargetInMeleeRange(const NpcBlackboard& blackboard);

    static bool isTargetInShootingRange(const NpcBlackboard& blackboard);

    static bool isOwnerIdleOrWalking(const NpcBlackboard& blackboard);

    static bool hasNpcReachedWaypoint(const NpcBlackboard& blackboard);

    static bool hasValidTarget(const NpcBlackboard& blackboard)
    {
        return blackboard.targetEntity != entt::null
               && blackboard.scene.actors.valid(blackboard.targetEntity);
    }

    static bool isTargetVisibleForShooting(const NpcBlackboard& blackboard);

    static bool isGunReady(const NpcBlackboard& blackboard);

    static bool
    isTargetValidAndVisibleAndInShootingRange(const NpcBlackboard& blackboard);

    static bool enemyOnly_isTargetEligibleForMeleeAttacking(
        const NpcBlackboard& blackboard);

    static bool enemyOnly_isTargetEligibleForRangedAttacking(
        const NpcBlackboard& blackboard);

    static bool thereAreNoMoreAttackTickets(const NpcBlackboard&);

    static bool shouldTriggerSelfDestruct(const NpcBlackboard& blackboard);

private: // Utils
    static sf::Vector2f getDirectionToTarget(const NpcBlackboard& blackboard);

    static void
    moveInDirection(NpcBlackboard& blackboard, const sf::Vector2f& direction);

    static void computePathAndUpdateWaypoint(
        const sf::Vector2f& targetPosition,
        dgm::WorldNavMesh& navigationMesh,
        NpcBlackboard& blackboard);

    static std::optional<entt::entity> chooseTarget(
        EntityKind eligibleEntityKind,
        const sf::Vector2f& thisEntityPosition,
        const entt::registry& actors);

    static fsm::Fsm<NpcBlackboard> buildFsmForScuttlebug();

    static fsm::Fsm<NpcBlackboard> buildFsmForGreaterScuttlebug();

    static fsm::Fsm<NpcBlackboard> buildFsmForBighead();

    static fsm::Fsm<NpcBlackboard> buildFsmForBeholder();

    static fsm::Fsm<NpcBlackboard> buildFsmForTurretNpc();

private:
    GameScene& scene;
#ifdef FSM_LOGGING_ENABLED
    fsm::CsvLogger logger;
#endif

    std::array<fsm::Fsm<NpcBlackboard>, static_cast<size_t>(NpcKind::Max)>
        fsmsByKind;
};
