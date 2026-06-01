/**
 * bullet.c - Bullet Module Implementation
 *
 * Fire bullets with AOE, slow, poison effects.
 * Bullet count clamped to MAX_BULLET_COUNT (32).
 * Symmetric spread pattern for multi-shot.
 */

#include "bullet.h"
#include "utils.h"
#include <stdlib.h>
#include <math.h>

void InitBulletPool(Bullet bullets[], int maxBullets) {
    for (int i = 0; i < maxBullets; i++) {
        bullets[i].active = false;
    }
}

void FireBullet(Bullet bullets[], int maxBullets, Vector2 position,
                Vector2 direction, float damage, float bulletSpeed,
                int pierce, float critChance, float critMultiplier,
                float spreadAngle, int bulletCount,
                bool hasAOE, float aoeRadius, float aoeDamageRatio,
                bool hasSlow, float slowRatio, float slowDuration,
                bool hasPoison, float poisonDps, float poisonDuration) {
    Vector2 baseDir = Vector2NormalizeSafe(direction);
    if (baseDir.x == 0.0f && baseDir.y == 0.0f) {
        baseDir = (Vector2){1.0f, 0.0f};
    }

    /* Clamp bullet count to hard cap */
    if (bulletCount > MAX_BULLET_COUNT) bulletCount = MAX_BULLET_COUNT;
    if (bulletCount < 1) bulletCount = 1;

    /* Auto-scale spread for high bullet counts */
    float effectiveSpread = spreadAngle;
    if (bulletCount > 5) {
        effectiveSpread *= 0.5f + (float)bulletCount * 0.05f;
    }

    for (int b = 0; b < bulletCount; b++) {
        /* Symmetric spread around aim direction */
        float angleOffset = 0.0f;
        if (bulletCount > 1) {
            float halfSpread = effectiveSpread * (float)(bulletCount - 1) * 0.5f;
            angleOffset = -halfSpread + effectiveSpread * (float)b;
        }

        float baseAngle = atan2f(baseDir.y, baseDir.x);
        float finalAngle = baseAngle + angleOffset;
        Vector2 bulletDir = {cosf(finalAngle), sinf(finalAngle)};

        /* Find free slot */
        for (int i = 0; i < maxBullets; i++) {
            if (!bullets[i].active) {
                Bullet *blt = &bullets[i];
                bool isCrit = (RandomFloat(0.0f, 1.0f) < critChance);
                float finalDamage = isCrit ? damage * critMultiplier : damage;

                blt->active = true;
                blt->position = position;
                blt->velocity = (Vector2){bulletDir.x * bulletSpeed, bulletDir.y * bulletSpeed};
                blt->damage = finalDamage;
                blt->pierce = pierce;
                blt->radius = isCrit ? 3.5f : 2.5f;
                blt->isCritical = isCrit;
                blt->hasAOE = hasAOE;
                blt->aoeRadius = aoeRadius;
                blt->aoeDamageRatio = aoeDamageRatio;
                blt->hasSlow = hasSlow;
                blt->slowRatio = slowRatio;
                blt->slowDuration = slowDuration;
                blt->hasPoison = hasPoison;
                blt->poisonDps = poisonDps;
                blt->poisonDuration = poisonDuration;
                break;
            }
        }
    }
}

void UpdateBullets(Bullet bullets[], int maxBullets, float delta,
                   float worldW, float worldH) {
    for (int i = 0; i < maxBullets; i++) {
        if (!bullets[i].active) continue;
        Bullet *b = &bullets[i];
        b->position.x += b->velocity.x * delta;
        b->position.y += b->velocity.y * delta;
        if (b->position.x < -50.0f || b->position.x > worldW + 50.0f ||
            b->position.y < -50.0f || b->position.y > worldH + 50.0f) {
            b->active = false;
        }
    }
}

void DrawBullets(Bullet bullets[], int maxBullets) {
    for (int i = 0; i < maxBullets; i++) {
        if (!bullets[i].active) continue;
        Bullet *b = &bullets[i];
        int bx = (int)b->position.x;
        int by = (int)b->position.y;

        if (b->isCritical) {
            DrawCircle(bx, by, 5, (Color){255, 200, 0, 100});
            DrawCircle(bx, by, 3, YELLOW);
            DrawCircle(bx, by, 1, WHITE);
        } else if (b->hasPoison) {
            DrawCircle(bx, by, 4, (Color){100, 255, 60, 120});
            DrawCircle(bx, by, 2, GREEN);
        } else if (b->hasAOE) {
            DrawCircle(bx, by, 4, (Color){255, 150, 50, 120});
            DrawCircle(bx, by, 2, ORANGE);
        } else if (b->hasSlow) {
            DrawCircle(bx, by, 4, (Color){50, 150, 255, 120});
            DrawCircle(bx, by, 2, SKYBLUE);
        } else {
            DrawCircle(bx, by, 3, (Color){255, 255, 100, 100});
            DrawCircle(bx, by, 2, YELLOW);
        }
    }
}
