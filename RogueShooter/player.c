/**
 * player.c - Player Module Implementation
 *
 * Player movement, sprint, invincibility, experience, buff management,
 * weapon switching. All text in English.
 */

#include "player.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

/* ========== Init ========== */

void InitPlayer(Player *player) {
    player->position = (Vector2){1600.0f, 1600.0f};
    player->hp = PLAYER_INITIAL_MAX_HP;
    player->maxHp = PLAYER_INITIAL_MAX_HP;
    player->moveSpeed = PLAYER_INITIAL_MOVE_SPEED;
    player->sprintSpeed = PLAYER_INITIAL_SPRINT_SPEED;
    player->exp = 0;
    player->level = 1;
    player->expToNextLevel = 100;
    player->killCount = 0;
    player->score = 0;
    player->invincibleTimer = 0.0f;
    player->sprintStamina = SPRINT_MAX_STAMINA;
    player->isSprinting = false;
    player->hasShield = false;
}

void InitWeaponStats(WeaponStats *w, WeaponType type) {
    w->type = type;
    w->fireTimer = 0.0f;
    w->hasAOE = false;
    w->aoeRadius = 0.0f;
    w->aoeDamageRatio = 0.0f;
    w->hasSlow = false;
    w->slowRatio = 0.0f;
    w->slowDuration = 0.0f;
    w->hasPoison = false;
    w->poisonDps = 0.0f;
    w->poisonDuration = 0.0f;

    switch (type) {
        case WEAPON_RIFLE:
            w->damage = 20.0f;
            w->fireRate = 6.0f;
            w->bulletSpeed = 600.0f;
            w->bulletCount = 1;
            w->spreadAngle = 0.15f;
            w->pierce = 0;
            w->critChance = 0.05f;
            w->critMultiplier = 2.0f;
            break;

        case WEAPON_SHOTGUN:
            w->damage = 14.0f;
            w->fireRate = 3.0f;
            w->bulletSpeed = 400.0f;
            w->bulletCount = 5;
            w->spreadAngle = 0.35f;
            w->pierce = 0;
            w->critChance = 0.05f;
            w->critMultiplier = 2.0f;
            break;

        case WEAPON_SMG:
            w->damage = 10.0f;
            w->fireRate = 14.0f;
            w->bulletSpeed = 550.0f;
            w->bulletCount = 1;
            w->spreadAngle = 0.20f;
            w->pierce = 0;
            w->critChance = 0.03f;
            w->critMultiplier = 1.5f;
            break;

        case WEAPON_SNIPER:
            w->damage = 80.0f;
            w->fireRate = 1.5f;
            w->bulletSpeed = 1000.0f;
            w->bulletCount = 1;
            w->spreadAngle = 0.0f;
            w->pierce = 3;
            w->critChance = 0.20f;
            w->critMultiplier = 3.0f;
            break;
    }
}

const char *GetWeaponName(WeaponType type) {
    switch (type) {
        case WEAPON_RIFLE:   return "Rifle";
        case WEAPON_SHOTGUN: return "Shotgun";
        case WEAPON_SMG:     return "SMG";
        case WEAPON_SNIPER:  return "Sniper";
        default:             return "Unknown";
    }
}

void SwitchWeapon(WeaponStats *weapon, WeaponType newType) {
    /* Preserve special effects */
    bool hadAOE = weapon->hasAOE;
    float aoeR = weapon->aoeRadius;
    float aoeD = weapon->aoeDamageRatio;
    bool hadSlow = weapon->hasSlow;
    float slowR = weapon->slowRatio;
    float slowD = weapon->slowDuration;
    bool hadPoison = weapon->hasPoison;
    float psnDps = weapon->poisonDps;
    float psnDur = weapon->poisonDuration;
    float fireTimer = weapon->fireTimer;

    InitWeaponStats(weapon, newType);

    /* Restore special effects */
    weapon->hasAOE = hadAOE;
    weapon->aoeRadius = aoeR;
    weapon->aoeDamageRatio = aoeD;
    weapon->hasSlow = hadSlow;
    weapon->slowRatio = slowR;
    weapon->slowDuration = slowD;
    weapon->hasPoison = hadPoison;
    weapon->poisonDps = psnDps;
    weapon->poisonDuration = psnDur;
    weapon->fireTimer = fireTimer;
}

/* ========== Update ========== */

void UpdatePlayer(Player *player, WeaponStats *weapon,
                  Buff buffs[], int maxBuffs, float delta,
                  float worldW, float worldH) {
    /* Sprint stamina */
    if (player->isSprinting && player->sprintStamina > 0.0f) {
        player->sprintStamina -= SPRINT_DRAIN_RATE * delta;
        if (player->sprintStamina <= 0.0f) {
            player->sprintStamina = 0.0f;
            player->isSprinting = false;
        }
    } else {
        player->sprintStamina += SPRINT_RECHARGE_RATE * delta;
        if (player->sprintStamina > SPRINT_MAX_STAMINA)
            player->sprintStamina = SPRINT_MAX_STAMINA;
    }

    /* Movement input */
    Vector2 moveDir = {0.0f, 0.0f};
    if (IsKeyDown(KEY_W)) moveDir.y -= 1.0f;
    if (IsKeyDown(KEY_S)) moveDir.y += 1.0f;
    if (IsKeyDown(KEY_A)) moveDir.x -= 1.0f;
    if (IsKeyDown(KEY_D)) moveDir.x += 1.0f;

    player->isSprinting = IsKeyDown(KEY_LEFT_SHIFT)
                       && player->sprintStamina > SPRINT_MIN_THRESHOLD
                       && (moveDir.x != 0.0f || moveDir.y != 0.0f);

    moveDir = Vector2NormalizeSafe(moveDir);

    float currentSpeed = player->isSprinting ? player->sprintSpeed : player->moveSpeed;
    player->position.x += moveDir.x * currentSpeed * delta;
    player->position.y += moveDir.y * currentSpeed * delta;

    player->position.x = Clamp(player->position.x, PLAYER_HALF_SIZE, worldW - PLAYER_HALF_SIZE);
    player->position.y = Clamp(player->position.y, PLAYER_HALF_SIZE, worldH - PLAYER_HALF_SIZE);

    /* Invincibility timer */
    if (player->invincibleTimer > 0.0f) {
        player->invincibleTimer -= delta;
        if (player->invincibleTimer < 0.0f) player->invincibleTimer = 0.0f;
    }

    /* Fire cooldown */
    if (weapon->fireTimer > 0.0f)
        weapon->fireTimer -= delta;

    /* Update buffs */
    UpdateBuffs(buffs, maxBuffs, player, weapon, delta);
}

/* ========== Draw ========== */

void DrawPlayer(Player *player) {
    float px = player->position.x;
    float py = player->position.y;

    /* Blink during invincibility */
    if (player->invincibleTimer > 0.0f) {
        int blinkPhase = (int)(player->invincibleTimer * 10.0f);
        if (blinkPhase % 2 == 0) return;
    }

    /* Shield glow */
    if (player->hasShield) {
        DrawCircle((int)px, (int)py, (int)(PLAYER_SIZE * 1.2f),
                   (Color){100, 200, 255, 80});
    }

    /* Body (blue rectangle) */
    DrawRectangle((int)(px - 8), (int)(py - 8), 16, 16, (Color){60, 120, 220, 255});

    /* Head */
    DrawRectangle((int)(px - 5), (int)(py - 14), 10, 8, (Color){80, 160, 255, 255});

    /* Eyes */
    DrawRectangle((int)(px - 3), (int)(py - 12), 2, 2, WHITE);
    DrawRectangle((int)(px + 1), (int)(py - 12), 2, 2, WHITE);

    /* Gun barrel */
    DrawRectangle((int)(px + 8), (int)(py - 3), 8, 4, (Color){180, 180, 180, 255});

    /* Sprint trail */
    if (player->isSprinting) {
        DrawRectangle((int)(px - 12), (int)(py - 6), 8, 12, (Color){60, 120, 220, 100});
    }
}

/* ========== Combat ========== */

void TakeDamage(Player *player, float damage) {
    if (player->invincibleTimer > 0.0f) return;

    /* Shield absorbs one hit */
    if (player->hasShield) {
        player->hasShield = false;
        player->invincibleTimer = INVINCIBLE_DURATION;
        return;
    }

    player->hp -= damage;
    if (player->hp < 0.0f) player->hp = 0.0f;
    player->invincibleTimer = INVINCIBLE_DURATION;
}

bool AddExp(Player *player, int exp) {
    player->exp += exp;
    player->score += exp;
    return (player->exp >= player->expToNextLevel);
}

void LevelUpPlayer(Player *player) {
    player->level++;
    player->exp -= player->expToNextLevel;
    player->expToNextLevel = 50 + player->level * 50;
}

bool IsPlayerDead(Player *player) {
    return player->hp <= 0.0f;
}

/* ========== Buff System ========== */

void InitBuffPool(Buff buffs[], int maxBuffs) {
    for (int i = 0; i < maxBuffs; i++) {
        buffs[i].active = false;
    }
}

void AddBuff(Buff buffs[], int maxBuffs, BuffType type, float value, float duration) {
    /* If same buff exists, refresh duration instead of stacking */
    for (int i = 0; i < maxBuffs; i++) {
        if (buffs[i].active && buffs[i].type == type) {
            buffs[i].remainingTime = duration;
            buffs[i].value = value;
            return;
        }
    }

    /* Find free slot */
    for (int i = 0; i < maxBuffs; i++) {
        if (!buffs[i].active) {
            buffs[i].active = true;
            buffs[i].type = type;
            buffs[i].remainingTime = duration;
            buffs[i].value = value;
            buffs[i].consumed = false;
            return;
        }
    }
}

void UpdateBuffs(Buff buffs[], int maxBuffs, Player *player, WeaponStats *weapon, float delta) {
    for (int i = 0; i < maxBuffs; i++) {
        if (!buffs[i].active) continue;

        Buff *b = &buffs[i];

        if (b->type == BUFF_SHIELD) {
            /* Shield stays until consumed, set flag on player */
            if (!b->consumed) {
                player->hasShield = true;
            }
            /* Check if shield was consumed */
            if (!player->hasShield && !b->consumed) {
                b->consumed = true;
            }
            if (b->consumed) {
                b->active = false;
            }
        } else {
            /* Timed buffs */
            b->remainingTime -= delta;
            if (b->remainingTime <= 0.0f) {
                b->active = false;
            }
        }
    }
}

void ClearBuffs(Buff buffs[], int maxBuffs) {
    for (int i = 0; i < maxBuffs; i++) {
        buffs[i].active = false;
    }
}

bool HasBuff(Buff buffs[], int maxBuffs, BuffType type) {
    for (int i = 0; i < maxBuffs; i++) {
        if (buffs[i].active && buffs[i].type == type) return true;
    }
    return false;
}

const char *GetBuffName(BuffType type) {
    switch (type) {
        case BUFF_DAMAGE_BOOST:    return "DMG Up";
        case BUFF_FIRE_RATE_BOOST: return "FireRate Up";
        case BUFF_SPEED_BOOST:     return "Speed Up";
        case BUFF_SHIELD:          return "Shield";
        case BUFF_MAGNET:          return "Magnet";
        default:                   return "";
    }
}
