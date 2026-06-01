/**
 * enemy.h - Enemy Module
 *
 * Enemy types (including Boss), poison/slow debuff tracking,
 * exp orb struct with size tiers.
 * C knowledge: enum, struct, array pool management
 */

#ifndef ENEMY_H
#define ENEMY_H

#include "raylib.h"
#include <stdbool.h>
#include "player.h"

#define MAX_ENEMIES     300
#define MAX_EXP_ORBS    400

/* ========== Enemy Type Enum ========== */
typedef enum {
    ENEMY_NORMAL = 0,
    ENEMY_FAST,
    ENEMY_TANK,
    ENEMY_ELITE,
    ENEMY_BOSS,
    ENEMY_TYPE_COUNT
} EnemyType;

/* ========== Exp Orb Tier ========== */
typedef enum {
    ORB_SMALL = 0,   /* exp < 15, blue, radius 5-7 */
    ORB_MEDIUM,       /* exp 15-34, cyan/green, radius 8-10 */
    ORB_LARGE,        /* exp 35-79, purple, radius 12-15 */
    ORB_HUGE          /* exp >= 80, gold, radius 18-24 */
} ExpOrbTier;

/* ========== Enemy Struct ========== */
typedef struct {
    bool active;
    Vector2 position;
    float hp;
    float maxHp;
    float speed;
    float damage;
    int   expValue;
    EnemyType type;
    float size;              /* Collision radius */
    float drawScale;         /* Visual scale multiplier */

    float hitFlashTimer;
    Color color;
    bool  isBoss;

    /* Slow debuff */
    float slowTimer;
    float slowRatio;

    /* Poison debuff */
    float poisonTimer;
    float poisonDps;
    bool  poisoned;
} Enemy;

/* ========== Exp Orb Struct ========== */
typedef struct {
    bool active;
    Vector2 position;
    int  expValue;
    ExpOrbTier tier;
    float lifetime;
    float bobOffset;
    float radius;
    Color color;
} ExpOrb;

/* ========== Enemy Preset ========== */
typedef struct {
    float baseHp;
    float baseSpeed;
    float baseDamage;
    int   baseExp;
    float size;           /* Collision radius */
    float drawScale;      /* Visual scale */
    Color color;
    const char *name;
} EnemyPreset;

EnemyPreset GetEnemyPreset(EnemyType type);

/* ========== Function Declarations ========== */

void InitEnemyPool(Enemy enemies[], int maxEnemies);

void SpawnEnemy(Enemy enemies[], int maxEnemies, Camera2D camera,
                float difficultyMult, float worldW, float worldH, float eliteChance);

void SpawnBoss(Enemy enemies[], int maxEnemies, Camera2D camera,
               int bossLevel, float worldW, float worldH);

void UpdateEnemies(Enemy enemies[], int maxEnemies, Player *player, float delta);

void DrawEnemies(Enemy enemies[], int maxEnemies);

bool DamageEnemy(Enemy *enemy, float damage);
void SlowEnemy(Enemy *enemy, float slowRatio, float duration);
void PoisonEnemy(Enemy *enemy, float dps, float duration);

Enemy *GetActiveBoss(Enemy enemies[], int maxEnemies);
int CountActiveEnemies(Enemy enemies[], int maxEnemies);

/* ---- Exp Orbs ---- */
void InitExpOrbPool(ExpOrb orbs[], int maxOrbs);
void SpawnExpOrb(ExpOrb orbs[], int maxOrbs, Vector2 position, int expValue);
void UpdateExpOrbs(ExpOrb orbs[], int maxOrbs, Vector2 playerPos, float delta);
void DrawExpOrbs(ExpOrb orbs[], int maxOrbs);
ExpOrbTier GetExpOrbTier(int expValue);

#endif /* ENEMY_H */
