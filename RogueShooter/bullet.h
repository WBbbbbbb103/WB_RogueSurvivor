/**
 * bullet.h - Bullet Module
 *
 * Bullet with AOE, slow, and poison effects.
 * Bullet count hard cap raised to 32.
 */

#ifndef BULLET_H
#define BULLET_H

#include "raylib.h"
#include <stdbool.h>

#define MAX_BULLETS 600
#define MAX_BULLET_COUNT 32   /* Hard cap for bullets per shot */

typedef struct {
    bool active;
    Vector2 position;
    Vector2 velocity;
    float damage;
    int   pierce;
    float radius;
    bool  isCritical;

    /* AOE */
    bool  hasAOE;
    float aoeRadius;
    float aoeDamageRatio;

    /* Slow */
    bool  hasSlow;
    float slowRatio;
    float slowDuration;

    /* Poison */
    bool  hasPoison;
    float poisonDps;
    float poisonDuration;
} Bullet;

void InitBulletPool(Bullet bullets[], int maxBullets);

void FireBullet(Bullet bullets[], int maxBullets, Vector2 position,
                Vector2 direction, float damage, float bulletSpeed,
                int pierce, float critChance, float critMultiplier,
                float spreadAngle, int bulletCount,
                bool hasAOE, float aoeRadius, float aoeDamageRatio,
                bool hasSlow, float slowRatio, float slowDuration,
                bool hasPoison, float poisonDps, float poisonDuration);

void UpdateBullets(Bullet bullets[], int maxBullets, float delta,
                   float worldW, float worldH);

void DrawBullets(Bullet bullets[], int maxBullets);

#endif /* BULLET_H */
