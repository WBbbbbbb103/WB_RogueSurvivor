/**
 * player.h - Player Module
 *
 * Defines Player struct, weapon structs, buff system.
 * C knowledge: struct definitions, enum types, pointer parameters
 */

#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"
#include <stdbool.h>

/* ========== Player Constants ========== */
#define PLAYER_INITIAL_MAX_HP       100.0f
#define PLAYER_INITIAL_MOVE_SPEED   180.0f
#define PLAYER_INITIAL_SPRINT_SPEED 280.0f
#define PLAYER_SIZE                 20.0f
#define PLAYER_HALF_SIZE            (PLAYER_SIZE / 2.0f)

/* Sprint stamina */
#define SPRINT_MAX_STAMINA          100.0f
#define SPRINT_DRAIN_RATE           50.0f
#define SPRINT_RECHARGE_RATE        30.0f
#define SPRINT_MIN_THRESHOLD        20.0f

/* Invincibility after taking damage */
#define INVINCIBLE_DURATION         1.0f

/* Max active buffs */
#define MAX_BUFFS                   8

/* ========== Weapon Type Enum ========== */
typedef enum {
    WEAPON_RIFLE = 0,       /* Balanced all-rounder */
    WEAPON_SHOTGUN,         /* High spread, multi-bullet */
    WEAPON_SMG,             /* High fire rate, low damage */
    WEAPON_SNIPER           /* High damage, slow, pierces */
} WeaponType;

/* ========== Weapon Stats Struct ========== */
typedef struct {
    WeaponType type;
    float damage;
    float fireRate;
    float bulletSpeed;
    int   bulletCount;
    float spreadAngle;
    int   pierce;
    float critChance;
    float critMultiplier;
    float fireTimer;

    /* Special effects */
    bool  hasAOE;
    float aoeRadius;
    float aoeDamageRatio;

    bool  hasSlow;
    float slowRatio;
    float slowDuration;

    bool  hasPoison;
    float poisonDps;
    float poisonDuration;
} WeaponStats;

/* ========== Buff Types ========== */
typedef enum {
    BUFF_NONE = 0,
    BUFF_DAMAGE_BOOST,      /* +damage% for duration */
    BUFF_FIRE_RATE_BOOST,   /* +fire rate% for duration */
    BUFF_SPEED_BOOST,       /* +move speed% for duration */
    BUFF_SHIELD,            /* Blocks one hit */
    BUFF_MAGNET             /* Increased pickup range */
} BuffType;

/* ========== Buff Struct ========== */
typedef struct {
    bool active;
    BuffType type;
    float remainingTime;
    float value;            /* e.g. 0.30 = +30% */
    bool consumed;          /* For one-shot buffs like shield */
} Buff;

/* ========== Player Struct ========== */
typedef struct {
    Vector2 position;
    float hp;
    float maxHp;
    float moveSpeed;
    float sprintSpeed;
    int   exp;
    int   level;
    int   expToNextLevel;
    int   killCount;
    int   score;
    float invincibleTimer;
    float sprintStamina;
    bool  isSprinting;

    /* Shield */
    bool  hasShield;
} Player;

/* ========== Function Declarations ========== */

void InitPlayer(Player *player);
void InitWeaponStats(WeaponStats *w, WeaponType type);

void UpdatePlayer(Player *player, WeaponStats *weapon,
                  Buff buffs[], int maxBuffs, float delta,
                  float worldW, float worldH);

void DrawPlayer(Player *player);
void TakeDamage(Player *player, float damage);
bool AddExp(Player *player, int exp);
void LevelUpPlayer(Player *player);
bool IsPlayerDead(Player *player);

/* ---- Buff Management ---- */
void InitBuffPool(Buff buffs[], int maxBuffs);
void AddBuff(Buff buffs[], int maxBuffs, BuffType type, float value, float duration);
void UpdateBuffs(Buff buffs[], int maxBuffs, Player *player, WeaponStats *weapon, float delta);
void ClearBuffs(Buff buffs[], int maxBuffs);
bool HasBuff(Buff buffs[], int maxBuffs, BuffType type);
const char *GetBuffName(BuffType type);

/* ---- Weapon ---- */
const char *GetWeaponName(WeaponType type);
void SwitchWeapon(WeaponStats *weapon, WeaponType newType);

#endif /* PLAYER_H */
