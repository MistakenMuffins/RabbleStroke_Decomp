#include "data/registry.h"
#include "globals.h"
#include "levels/level.h"
#include "weapons/weapon_frame.h"

// Its two parts have already set their standard values themselves when RS_enemyWeaponSettingsInit does it again.
EnemyWeaponSettings::EnemyWeaponSettings()
{
    RS_enemyWeaponSettingsInit(this);
}

// Gives the weapons of the enemies their standard settings, before a level's registry changes them.
void RS_enemyWeaponSettingsInit(EnemyWeaponSettings *settings)
{
    RS_tieBombSettingsInit(&settings->tie_bombs);
    RS_enemyMissileSettingsInit(&settings->missiles);
}

// Gives the bombs of the TIE Bombers their standard settings.
void RS_tieBombSettingsInit(TieBombSettings *settings)
{
    settings->damage = 100;
    settings->radius = 4.0f;
}

// Gives the enemies' missiles their standard settings.
void RS_enemyMissileSettingsInit(EnemyMissileSettings *settings)
{
    settings->max_count = 25;
    settings->accuracy_decay = settings->accuracy_time = 0.0f;
}

// Reads the settings of the enemies' weapons from the level's registry.
void RS_wpnReadRegistry()
{
    if (!level_registry)
        return;

    RegistryKey *key = RS_regFind(level_registry, "Weapon_Settings/Enemy_TIE_bombs");
    if (key) {
        Global_800A0908 *level = current_game;

        RS_regGetS32(key, "damage points", &level->tie_bomber_bomb_damage);
        RS_regGetFloat(key, "radius", &level->tie_bomber_bomb_radius);
    }

    key = RS_regFind(level_registry, "Weapon_Settings/Enemy_missiles");
    if (key) {
        Global_800A0908 *level = current_game;

        RS_regGetU32(key, "max missile count", &level->max_rocket_count);
        RS_regGetFloat(key, "lose accuracy after", &level->rocket_accurate_time);
        RS_regGetFloat(key, "homing accuracy decay", &level->rocket_drift_time);
    }
}

void fn_7F313054()
{
}
