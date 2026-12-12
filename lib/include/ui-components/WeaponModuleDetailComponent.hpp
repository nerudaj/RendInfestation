#pragma once

#include "appstate/Game/enums/WeaponModule.hpp"
#include "misc/DependencyContainer.hpp"
#include <functional>
#include <optional>

class [[nodiscard]] WeaponModuleDetailComponent final
{
public:
    explicit WeaponModuleDetailComponent(
        DependencyContainer& dic,
        std::function<tgui::Texture(const WeaponModule)>
            getWeaponModuleTexture) noexcept
        : dic(dic), getWeaponModuleTexture(std::move(getWeaponModuleTexture))
    {
    }

public:
    tgui::Container::Ptr buildLayout(
        std::optional<std::function<tgui::Container::Ptr()>> buildFooterLayout =
            std::nullopt);

    void refreshDetail(const WeaponModule module);

private:
    DependencyContainer& dic;
    std::function<tgui::Texture(const WeaponModule)> getWeaponModuleTexture;
};
