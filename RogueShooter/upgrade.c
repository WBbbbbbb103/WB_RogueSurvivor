/**
 * upgrade.c - Upgrade System Implementation
 *
 * Random upgrade generation, upgrade card UI, click detection.
 * All text in English to avoid font rendering issues.
 * C knowledge: random selection, switch-case, UI drawing
 */

#include "upgrade.h"
#include "utils.h"
#include <string.h>
#include <stdio.h>

static void GetUpgradeInfo(UpgradeType type, float value, char *name, char *desc) {
    switch (type) {
        case UPGRADE_DAMAGE:
            sprintf(name, "Damage Up");
            sprintf(desc, "Weapon damage +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_FIRE_RATE:
            sprintf(name, "Fire Rate Up");
            sprintf(desc, "Fire rate +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_BULLET_COUNT:
            sprintf(name, "Multi Shot");
            sprintf(desc, "Bullets per shot +%.0f", value);
            break;
        case UPGRADE_BULLET_SPEED:
            sprintf(name, "Bullet Speed Up");
            sprintf(desc, "Bullet speed +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_PIERCE:
            sprintf(name, "Piercing Rounds");
            sprintf(desc, "Pierce +%.0f", value);
            break;
        case UPGRADE_MAX_HP:
            sprintf(name, "Vitality Up");
            sprintf(desc, "Max HP +%.0f", value);
            break;
        case UPGRADE_HEAL:
            sprintf(name, "Med Kit");
            sprintf(desc, "Restore %.0f%% HP", value * 100.0f);
            break;
        case UPGRADE_MOVE_SPEED:
            sprintf(name, "Speed Up");
            sprintf(desc, "Move speed +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_CRIT_CHANCE:
            sprintf(name, "Critical Eye");
            sprintf(desc, "Crit chance +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_CRIT_MULTIPLIER:
            sprintf(name, "Deadly Strike");
            sprintf(desc, "Crit damage +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_AOE_RADIUS:
            sprintf(name, "Blast Radius");
            sprintf(desc, "AOE radius +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_SLOW_DURATION:
            sprintf(name, "Cryo Rounds");
            sprintf(desc, "Slow duration +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_POISON_DURATION:
            sprintf(name, "Toxic Duration");
            sprintf(desc, "Poison duration +%.0f%%", value * 100.0f);
            break;
        case UPGRADE_POISON_DPS:
            sprintf(name, "Virulent Poison");
            sprintf(desc, "Poison DPS +%.0f%%", value * 100.0f);
            break;
        default:
            sprintf(name, "???");
            sprintf(desc, "Unknown upgrade");
            break;
    }
}

static float GetUpgradeValue(UpgradeType type) {
    switch (type) {
        case UPGRADE_DAMAGE:           return 0.25f;
        case UPGRADE_FIRE_RATE:        return 0.15f;
        case UPGRADE_BULLET_COUNT:     return 1.0f;
        case UPGRADE_BULLET_SPEED:     return 0.20f;
        case UPGRADE_PIERCE:           return 1.0f;
        case UPGRADE_MAX_HP:           return 25.0f;
        case UPGRADE_HEAL:             return 0.30f;
        case UPGRADE_MOVE_SPEED:       return 0.10f;
        case UPGRADE_CRIT_CHANCE:      return 0.05f;
        case UPGRADE_CRIT_MULTIPLIER:  return 0.25f;
        case UPGRADE_AOE_RADIUS:       return 0.20f;
        case UPGRADE_SLOW_DURATION:    return 0.25f;
        case UPGRADE_POISON_DURATION:  return 0.25f;
        case UPGRADE_POISON_DPS:       return 0.20f;
        default:                       return 0.0f;
    }
}

UpgradeRarity GetUpgradeRarity(UpgradeType type) {
    switch (type) {
        case UPGRADE_DAMAGE:
        case UPGRADE_MAX_HP:
        case UPGRADE_HEAL:
            return RARITY_COMMON;
        case UPGRADE_FIRE_RATE:
        case UPGRADE_MOVE_SPEED:
        case UPGRADE_CRIT_CHANCE:
            return RARITY_UNCOMMON;
        case UPGRADE_BULLET_COUNT:
        case UPGRADE_PIERCE:
        case UPGRADE_BULLET_SPEED:
        case UPGRADE_CRIT_MULTIPLIER:
        case UPGRADE_AOE_RADIUS:
        case UPGRADE_SLOW_DURATION:
        case UPGRADE_POISON_DURATION:
        case UPGRADE_POISON_DPS:
            return RARITY_RARE;
        default:
            return RARITY_COMMON;
    }
}

Color GetRarityColor(UpgradeRarity rarity) {
    switch (rarity) {
        case RARITY_COMMON:   return (Color){180, 180, 180, 255};
        case RARITY_UNCOMMON: return (Color){80, 150, 255, 255};
        case RARITY_RARE:     return (Color){200, 100, 255, 255};
        default:              return WHITE;
    }
}

void GenerateUpgrades(UpgradeOption options[], int count, WeaponStats *weapon) {
    bool used[UPGRADE_TYPE_COUNT] = {false};

    /* Hide AOE/Slow options if player doesn't have them */
    if (!weapon->hasAOE)  used[UPGRADE_AOE_RADIUS] = true;
    if (!weapon->hasSlow) used[UPGRADE_SLOW_DURATION] = true;
    if (!weapon->hasPoison) {
        used[UPGRADE_POISON_DURATION] = true;
        used[UPGRADE_POISON_DPS] = true;
    }

    for (int i = 0; i < count; i++) {
        int attempts = 0;
        UpgradeType chosenType;

        do {
            chosenType = (UpgradeType)RandomInt(0, UPGRADE_TYPE_COUNT - 1);
            attempts++;
        } while (used[chosenType] && attempts < 100);

        used[chosenType] = true;
        options[i].type = chosenType;
        options[i].value = GetUpgradeValue(chosenType);
        options[i].isHeal = (chosenType == UPGRADE_HEAL);
        GetUpgradeInfo(chosenType, options[i].value,
                       options[i].name, options[i].description);
    }
}

void DrawUpgradeUI(UpgradeOption options[], int count, int screenW, int screenH) {
    /* Dark overlay */
    DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});

    /* Title */
    const char *title = "LEVEL UP! Choose One";
    int titleWidth = MeasureText(title, 30);
    DrawText(title, screenW / 2 - titleWidth / 2, screenH / 2 - 140, 30, GOLD);

    int cardWidth = 200;
    int cardHeight = 150;
    int cardSpacing = 30;
    int totalWidth = count * cardWidth + (count - 1) * cardSpacing;
    int startX = screenW / 2 - totalWidth / 2;
    int cardY = screenH / 2 - cardHeight / 2;

    for (int i = 0; i < count; i++) {
        int cardX = startX + i * (cardWidth + cardSpacing);

        /* Card background */
        DrawRectangle(cardX, cardY, cardWidth, cardHeight, (Color){30, 30, 50, 230});

        /* Rarity border */
        UpgradeRarity rarity = GetUpgradeRarity(options[i].type);
        Color borderColor = GetRarityColor(rarity);
        DrawRectangleLines(cardX, cardY, cardWidth, cardHeight, borderColor);
        DrawRectangleLines(cardX + 1, cardY + 1, cardWidth - 2, cardHeight - 2, borderColor);

        /* Rarity label */
        const char *rarityText = "";
        switch (rarity) {
            case RARITY_COMMON:   rarityText = "Common"; break;
            case RARITY_UNCOMMON: rarityText = "Uncommon"; break;
            case RARITY_RARE:     rarityText = "Rare"; break;
        }
        int rlw = MeasureText(rarityText, 14);
        DrawText(rarityText, cardX + cardWidth / 2 - rlw / 2, cardY + 8, 14, borderColor);

        /* Name */
        int nameW = MeasureText(options[i].name, 20);
        DrawText(options[i].name, cardX + cardWidth / 2 - nameW / 2, cardY + 30, 20, WHITE);

        /* Divider */
        DrawLine(cardX + 15, cardY + 58, cardX + cardWidth - 15, cardY + 58,
                 (Color){100, 100, 100, 150});

        /* Description */
        DrawText(options[i].description, cardX + 15, cardY + 65, 16,
                 (Color){200, 200, 200, 255});

        /* Click hint */
        const char *hint = "Click to select";
        int hw = MeasureText(hint, 12);
        DrawText(hint, cardX + cardWidth / 2 - hw / 2, cardY + cardHeight - 24, 12,
                 (Color){150, 150, 150, 255});
    }

    const char *bottomHint = "Click a card to choose your upgrade";
    int bw = MeasureText(bottomHint, 18);
    DrawText(bottomHint, screenW / 2 - bw / 2, screenH / 2 + 100, 18,
             (Color){200, 200, 200, 200});
}

int GetClickedUpgrade(UpgradeOption options[], int count, Vector2 mousePos,
                      int screenW, int screenH) {
    int cardWidth = 200;
    int cardHeight = 150;
    int cardSpacing = 30;
    int totalWidth = count * cardWidth + (count - 1) * cardSpacing;
    int startX = screenW / 2 - totalWidth / 2;
    int cardY = screenH / 2 - cardHeight / 2;

    for (int i = 0; i < count; i++) {
        int cardX = startX + i * (cardWidth + cardSpacing);
        if (mousePos.x >= cardX && mousePos.x <= cardX + cardWidth &&
            mousePos.y >= cardY && mousePos.y <= cardY + cardHeight) {
            return i;
        }
    }
    return -1;
}

void ApplyUpgrade(Player *player, WeaponStats *weapon, UpgradeOption *upgrade) {
    switch (upgrade->type) {
        case UPGRADE_DAMAGE:
            weapon->damage *= (1.0f + upgrade->value);
            break;
        case UPGRADE_FIRE_RATE:
            weapon->fireRate *= (1.0f + upgrade->value);
            break;
        case UPGRADE_BULLET_COUNT:
            weapon->bulletCount += (int)upgrade->value;
            if (weapon->bulletCount > 10) weapon->bulletCount = 10;
            break;
        case UPGRADE_BULLET_SPEED:
            weapon->bulletSpeed *= (1.0f + upgrade->value);
            break;
        case UPGRADE_PIERCE:
            weapon->pierce += (int)upgrade->value;
            break;
        case UPGRADE_MAX_HP:
            player->maxHp += upgrade->value;
            player->hp += upgrade->value;
            if (player->hp > player->maxHp) player->hp = player->maxHp;
            break;
        case UPGRADE_HEAL:
            player->hp += player->maxHp * upgrade->value;
            if (player->hp > player->maxHp) player->hp = player->maxHp;
            break;
        case UPGRADE_MOVE_SPEED:
            player->moveSpeed *= (1.0f + upgrade->value);
            player->sprintSpeed *= (1.0f + upgrade->value);
            break;
        case UPGRADE_CRIT_CHANCE:
            weapon->critChance += upgrade->value;
            if (weapon->critChance > 0.75f) weapon->critChance = 0.75f;
            break;
        case UPGRADE_CRIT_MULTIPLIER:
            weapon->critMultiplier *= (1.0f + upgrade->value);
            break;
        case UPGRADE_AOE_RADIUS:
            weapon->aoeRadius *= (1.0f + upgrade->value);
            break;
        case UPGRADE_SLOW_DURATION:
            weapon->slowDuration *= (1.0f + upgrade->value);
            break;
        case UPGRADE_POISON_DURATION:
            weapon->poisonDuration *= (1.0f + upgrade->value);
            break;
        case UPGRADE_POISON_DPS:
            weapon->poisonDps *= (1.0f + upgrade->value);
            break;
        default:
            break;
    }
}
