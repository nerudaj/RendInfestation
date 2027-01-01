#pragma once

#include "appstate/Game/definitions/GameScene.hpp"
#include "misc/DependencyContainer.hpp"

class [[nodiscard]] QueryUtility final
{
public:
    static const tgui::Texture& getWeaponModuleTexture(
        const WeaponModule module, const DependencyContainer& dic)
    {
        return dic.resmgr.get<tgui::Texture>(
            uni::format("ModuleIcon-{}", std::to_underlying(module)));
    }

    static bool isInUseModule(const WeaponModule module, const GameScene& scene)
    {
        for (auto&& loadout : scene.playerInventory.loadout.weapons)
        {
            if (std::ranges::find(loadout.modules, module)
                != loadout.modules.end())
                return true;
        }

        return false;
    }
};
