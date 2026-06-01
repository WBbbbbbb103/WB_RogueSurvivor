/**
 * upgrade.h - Upgrade System Module
 *
 * Defines upgrade types and UI for level-up selection.
 * C knowledge: enum, struct, function encapsulation
 */

#ifndef UPGRADE_H
#define UPGRADE_H

#include "raylib.h"
#include <stdbool.h>
#include "player.h"

#define UPGRADE_OPTIONS_COUNT 3

typedef enum {
    UPGRADE_DAMAGE = 0,
    UPGRADE_FIRE_RATE,
    UPGRADE_BULLET_COUNT,
    UPGRADE_BULLET_SPEED,
    UPGRADE_PIERCE,
    UPGRADE_MAX_HP,
    UPGRADE_HEAL,
    UPGRADE_MOVE_SPEED,
    UPGRADE_CRIT_CHANCE,
    UPGRADE_CRIT_MULTIPLIER,
    UPGRADE_AOE_RADIUS,
    UPGRADE_SLOW_DURATION,
    UPGRADE_POISON_DURATION,    /* Only if player has poison */
    UPGRADE_POISON_DPS,         /* Only if player has poison */
    UPGRADE_TYPE_COUNT
} UpgradeType;

typedef struct {
    UpgradeType type;
    char name[32];
    char description[128];
    float value;
    bool  isHeal;
} UpgradeOption;

typedef enum {
    RARITY_COMMON = 0,
    RARITY_UNCOMMON,
    RARITY_RARE
} UpgradeRarity;

void GenerateUpgrades(UpgradeOption options[], int count, WeaponStats *weapon);
void DrawUpgradeUI(UpgradeOption options[], int count, int screenW, int screenH);
int  GetClickedUpgrade(UpgradeOption options[], int count, Vector2 mousePos,
                       int screenW, int screenH);
void ApplyUpgrade(Player *player, WeaponStats *weapon, UpgradeOption *upgrade);

UpgradeRarity GetUpgradeRarity(UpgradeType type);
Color GetRarityColor(UpgradeRarity rarity);

#endif /* UPGRADE_H */
