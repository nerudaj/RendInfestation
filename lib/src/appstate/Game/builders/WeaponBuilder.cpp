#include "appstate/Game/builders/WeaponBuilder.hpp"
#include "misc/Compatibility.hpp"

std::function<WeaponProperties(WeaponProperties)>
WeaponBuilder::createWeaponModuleTransformer(WeaponModule module)
{
    switch (module)
    {
        using enum WeaponModule;
    case None:
        return std::identity {};

    case SpreadBarrel_x4:
        return [](WeaponProperties props)
        {
            props.soundId = SoundId::Shotgun;
            props.numShots *= 4;
            // props.baseProjectileDamage /= 2;
            props.kickback += 100.f;
            props.fireDelay *= 1.5f;
            props.spread *= 8;
            return props;
        };

    case SpreadBarrel_x2:
        return [](WeaponProperties props)
        {
            props.soundId = SoundId::Shotgun;
            props.numShots *= 2;
            // props.baseProjectileDamage /= 2;
            props.kickback += 50.f;
            props.fireDelay *= 1.25f;
            props.spread *= 4;
            return props;
        };

    case CadenceBarrel:
        return [](WeaponProperties props)
        {
            props.fireDelay /= 4.f;
            props.kickback += 10.f;
            props.baseProjectileDamage -= props.baseProjectileDamage / 4;
            props.spread *= 2;
            return props;
        };

    case Ricochet:
        return [](WeaponProperties props)
        {
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Bouncy;
            return props;
        };

    case PassthruAmmo:
        return [](WeaponProperties props)
        {
            props.baseProjectileDamage /= 2;
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Passthru;
            props.projectileSkin = SkinType::Hyperbeam;
            props.soundId = SoundId::Hyperbeam;
            return props;
        };

    case BigBullet:
        return [](WeaponProperties props)
        {
            props.projectileSpeed /= 2.f;
            props.baseProjectileDamage *= 1.5f;
            props.kickback += 150.f;
            props.fireDelay *= 1.4f;
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Big;
            props.projectileLifetime *= 2.f;
            return props;
        };

    case Splitter:
        return [](WeaponProperties props)
        {
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::SplitOnHit;
            return props;
        };

    case Durable:
        // this is on purpose, must be handled as a last module
        return std::identity {};

    case Spikes:
        return [](WeaponProperties props)
        {
            static_assert(PassthruAmmo < Spikes);

            props.projectileSpeed /= 2.f;
            props.kickback += 50.f;
            props.projectileSkin =
                props.projectileTraits & ProjectileTraits::Passthru
                    ? SkinType::Forcefield
                    : SkinType::Spikes;
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Shrapnels;
            props.spread *= 4;
            props.projectileSpeedVariance = props.projectileSpeed * 0.1f;
            props.projectileLifetime = EXTENDED_PROJECTILE_LIFETIME;
            props.soundId = SoundId::ShrapnelFire;
            props.progressiveCooldownRate = 0.01f;
            return props;
        };

    case Push:
        return [](WeaponProperties props)
        {
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Push;
            return props;
        };

    case ExplosiveAmmo:
        return [](WeaponProperties props)
        {
            static_assert(PassthruAmmo < ExplosiveAmmo);
            static_assert(Spikes < ExplosiveAmmo);

            const bool isPassthru =
                props.projectileTraits & ProjectileTraits::Passthru;
            const bool isSpikes =
                props.projectileTraits & ProjectileTraits::Shrapnels;

            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Explosive;
            if (isSpikes)
            {
                props.projectileSkin = SkinType::Landmine;
                props.progressiveCooldownRate = 0.05f;
            }
            else
            {
                if (!isPassthru) props.projectileSkin = SkinType::Rocket;
                props.projectileSpeed /= 2.f;
                props.soundId = SoundId::RocketLauncher;
            }
            props.kickback += 100.f;
            props.fireDelay *= 2.f;
            props.baseProjectileDamage *= 4;
            return props;
        };

    case Turret:
        return [](WeaponProperties props)
        {
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Turret;
            props.projectileSkin = SkinType::TurretSpawner;
            props.kickback += 20.f;
            props.fireDelay *= 3.f;
            props.baseProjectileDamage /= 1.5f;
            props.projectileLifetime = sf::seconds(0.5f);
            props.projectileSpeedVariance = props.projectileSpeed * 0.1f;
            props.progressiveCooldownRate = 1.f;
            return props;
        };

    case Freeze:
        return [](WeaponProperties props)
        {
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Freezing;
            return props;
        };

    case ShatteringRicochet:
        return [](WeaponProperties props)
        {
            static_assert(Ricochet < ShatteringRicochet);
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::ShrapnellingBounce;
            if (props.projectileTraits & ProjectileTraits::Bouncy)
            {
                props.projectileTraits =
                    props.projectileTraits | ProjectileTraits::ChargeOnBounce;
            }
            else
            {
                props.projectileTraits =
                    props.projectileTraits | ProjectileTraits::Bouncy;
            }
            return props;
        };

    case PulseRounds:
        return [](WeaponProperties props)
        {
            props.projectileSpeed /= 1.1f;
            props.baseProjectileDamage *= 1.4f;
            props.kickback += 150.f;
            props.fireDelay *= 1.1f;
            props.projectileTraits =
                props.projectileTraits | ProjectileTraits::Big;
            props.projectileLifetime *= 1.5f;
            return props;
        };

    case AutomaticShotgun:
        return [](WeaponProperties props)
        {
            props.soundId = SoundId::Shotgun;
            props.numShots *= 3;
            props.kickback += 110.f;
            props.spread *= 11;
            props.fireDelay *= 1.35f;
            props.fireDelay /= 4.f;
            props.baseProjectileDamage -= props.baseProjectileDamage / 5;
            return props;
        };
    }

    return std::identity {};
}

Weapon WeaponBuilder::createWeapon(EntityKind ownerKind, WeaponConfig config)
{
    std::ranges::sort(config.modules);

    auto properties = WeaponProperties();

    if (uni::ranges::contains(config.modules, WeaponModule::Turret))
    {
        properties =
            createWeaponModuleTransformer(WeaponModule::Turret)(properties);
    }
    else
    {
        for (auto module : config.modules)
        {
            properties = createWeaponModuleTransformer(module)(properties);
        }
    }

    if (uni::ranges::contains(config.modules, WeaponModule::Durable))
    {
        properties.projectileLifetime =
            sf::seconds(properties.projectileLifetime.asSeconds() * 3u);
    }

    return Weapon {
        .soundId = properties.soundId,
        .cooldown = properties.fireDelay,
        .cooldownBase = properties.fireDelay,
        .projectileLifetime = properties.projectileLifetime,
        .kickback = properties.kickback,
        .projectileSpeed = properties.projectileSpeed,
        .projectileSpeedVariance = properties.projectileSpeedVariance,
        .spread = properties.spread,
        .numShots = properties.numShots,
        .projectileSkin = properties.projectileSkin,
        .defaultProjectileInventory =
            ProjectileInventory {
                .damage = properties.baseProjectileDamage,
                .traits = properties.projectileTraits,
                .originator = ownerKind,
                .spawnerDef = config.modules
                              | uni::views::filter(
                                  [](WeaponModule mod)
                                  { return mod != WeaponModule::Turret; })
                              | uni::ranges::to<std::vector>(),
            },
        .progressiveCooldownRate = properties.progressiveCooldownRate,
    };
}

Weapon WeaponBuilder::createEnemyWeapon(int damage, EnemyWeaponKind weaponKind)
{
    switch (weaponKind)
    {
        using enum EnemyWeaponKind;

    case Slash:
        return Weapon {
            .soundId = SoundId::ScuttlebugAttack,
            .cooldownBase = sf::seconds(0.5f),
            .projectileLifetime = sf::Time::Zero,
            .kickback = 20.f,
            .projectileSpeed = 0.f,
            .projectileSkin = SkinType::SmallBullet,
            .defaultProjectileInventory =
                ProjectileInventory {
                    .damage = damage,
                    .originator = EntityKind::Npc,
                },
        };
    case Slash2:
        return Weapon {
            .soundId = SoundId::GreaterScuttlebugAttack,
            .cooldownBase = sf::seconds(0.5f),
            .projectileLifetime = sf::Time::Zero,
            .kickback = 20.f,
            .projectileSpeed = 0.f,
            .projectileSkin = SkinType::SmallBullet,
            .defaultProjectileInventory =
                ProjectileInventory {
                    .damage = damage,
                    .originator = EntityKind::Npc,
                },
        };
    case Headbutt:
        return Weapon {
            .soundId = SoundId::BigheadAttack,
            .cooldownBase = sf::seconds(0.5f),
            .projectileLifetime = sf::Time::Zero,
            .kickback = 20.f,
            .projectileSpeed = 0.f,
            .projectileSkin = SkinType::SmallBullet,
            .defaultProjectileInventory =
                ProjectileInventory {
                    .damage = damage,
                    .originator = EntityKind::Npc,
                },
        };
    case SelfDestruct:
        return Weapon {
            .soundId = SoundId::BehemothAttack,
            .cooldownBase = sf::seconds(1.f),
            .projectileLifetime = sf::Time::Zero,
            .kickback = 0.f,
            .projectileSpeed = 0.f,
            .projectileSkin = SkinType::Fireball,
            .defaultProjectileInventory =
                ProjectileInventory {
                    .damage = damage,
                    .traits = ProjectileTraits::Explosive,
                    .originator = EntityKind::Npc,
                },
        };
    /*case BounceBall:
        return Weapon {
            .soundId = SoundId::BigheadRangedAttack,
            .cooldownBase = sf::seconds(1.5f),
            .projectileLifetime = BASE_PROJECTILE_LIFETIME,
            .kickback = 50.f,
            .projectileSpeed = BASE_PROJECTILE_SPEED / 2.f,
            .projectileSkin = SkinType::PinkFireball,
            .defaultProjectileInventory =
                ProjectileInventory {
                    .damage = damage,
                    .traits = ProjectileTraits::Bouncy,
                    .originator = EntityKind::Npc,
                },
        };*/
    case Fireball:
        return Weapon {
            .soundId = SoundId::BehemothAttack,
            .cooldownBase = sf::seconds(1.5f),
            .projectileLifetime = BASE_PROJECTILE_LIFETIME,
            .kickback = 10.f,
            .projectileSpeed = BASE_PROJECTILE_SPEED / 3.f,
            .projectileSkin = SkinType::Fireball,
            .defaultProjectileInventory =
                ProjectileInventory {
                    .damage = damage,
                    .originator = EntityKind::Npc,
                },
        };
    }

    assert(false);
    return Weapon {};
}
