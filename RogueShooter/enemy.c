/**
 * enemy.c - Enemy Module Implementation
 *
 * Fixed enemy sizes (elite > normal), EXP orb tiers, poison debuff,
 * difficulty-based spawn probabilities.
 * C knowledge: enum switch, array pools, math, collision
 */

#include "enemy.h"
#include "utils.h"
#include <stdlib.h>
#include <math.h>

/* ========== Enemy Presets (fixed sizes!) ========== */

EnemyPreset GetEnemyPreset(EnemyType type) {
    EnemyPreset presets[ENEMY_TYPE_COUNT] = {
        /* ENEMY_NORMAL: medium size, green */
        {40.0f, 80.0f, 10.0f, 12, 18.0f, 1.0f,
         {100, 160, 60, 255}, "Zombie"},
        /* ENEMY_FAST: small, yellow-green */
        {25.0f, 140.0f, 8.0f, 8, 14.0f, 0.8f,
         {180, 210, 50, 255}, "Runner"},
        /* ENEMY_TANK: large, dark red */
        {120.0f, 45.0f, 18.0f, 30, 28.0f, 1.35f,
         {160, 50, 50, 255}, "Tank"},
        /* ENEMY_ELITE: very large, purple, clearly bigger than normal */
        {240.0f, 95.0f, 28.0f, 60, 34.0f, 1.55f,
         {180, 60, 200, 255}, "Elite"},
        /* ENEMY_BOSS: huge, red, scaled by bossLevel */
        {600.0f, 50.0f, 45.0f, 180, 60.0f, 2.5f,
         {220, 30, 30, 255}, "BOSS"}
    };
    return presets[type];
}

/* ========== Enemy Pool ========== */

void InitEnemyPool(Enemy enemies[], int maxEnemies) {
    for (int i = 0; i < maxEnemies; i++) {
        enemies[i].active = false;
    }
}

/* Difficulty-based enemy type probability */
static EnemyType RollEnemyType(float difficulty, float eliteChance) {
    int roll = RandomInt(1, 100);

    if (difficulty < 5.0f) {
        /* Early game: mostly normal, few fast, no elite */
        if (roll <= 70)       return ENEMY_NORMAL;
        else if (roll <= 90)  return ENEMY_FAST;
        else                  return ENEMY_TANK;
    } else if (difficulty < 12.0f) {
        /* Mid game: more variety, elites appear */
        if (roll <= 55)       return ENEMY_NORMAL;
        else if (roll <= 80)  return ENEMY_FAST;
        else if (roll <= 95)  return ENEMY_TANK;
        else                  return ENEMY_ELITE;
    } else if (difficulty < 20.0f) {
        /* Late mid: significant elite presence */
        if (roll <= 40)       return ENEMY_NORMAL;
        else if (roll <= 65)  return ENEMY_FAST;
        else if (roll <= 90)  return ENEMY_TANK;
        else                  return ENEMY_ELITE;
    } else {
        /* End game: heavy elites */
        if (roll <= 30)       return ENEMY_NORMAL;
        else if (roll <= 55)  return ENEMY_FAST;
        else if (roll <= 80)  return ENEMY_TANK;
        else                  return ENEMY_ELITE;
    }
}

void SpawnEnemy(Enemy enemies[], int maxEnemies, Camera2D camera,
                float difficultyMult, float worldW, float worldH, float eliteChance) {
    for (int i = 0; i < maxEnemies; i++) {
        if (!enemies[i].active) {
            Enemy *e = &enemies[i];
            EnemyType type = RollEnemyType(difficultyMult, eliteChance);
            EnemyPreset preset = GetEnemyPreset(type);

            e->type = type;
            e->isBoss = false;

            /* Apply difficulty scaling */
            float hpMult = 1.0f;
            if (difficultyMult <= 10.0f)
                hpMult = 1.0f + 0.13f * difficultyMult;
            else if (difficultyMult <= 20.0f)
                hpMult = 2.3f + 0.07f * (difficultyMult - 10.0f);
            else
                hpMult = 3.0f + 0.035f * (difficultyMult - 20.0f);

            float dmgMult = 1.0f;
            if (difficultyMult <= 10.0f)
                dmgMult = 1.0f + 0.08f * difficultyMult;
            else if (difficultyMult <= 20.0f)
                dmgMult = 1.8f + 0.05f * (difficultyMult - 10.0f);
            else
                dmgMult = 2.3f + 0.035f * (difficultyMult - 20.0f);

            float spdMult = 1.0f;
            if (difficultyMult <= 10.0f)
                spdMult = 1.0f + 0.025f * difficultyMult;
            else if (difficultyMult <= 20.0f)
                spdMult = 1.25f + 0.018f * (difficultyMult - 10.0f);
            else
                spdMult = 1.43f + 0.012f * (difficultyMult - 20.0f);

            e->hp = preset.baseHp * hpMult;
            e->maxHp = e->hp;
            e->speed = preset.baseSpeed * spdMult;
            e->damage = preset.baseDamage * dmgMult;
            e->expValue = (int)(preset.baseExp + e->maxHp * 0.08f + e->damage * 0.5f);
            e->size = preset.size;
            e->drawScale = preset.drawScale;
            e->color = preset.color;
            e->hitFlashTimer = 0.0f;
            e->slowTimer = 0.0f;
            e->slowRatio = 1.0f;
            e->poisonTimer = 0.0f;
            e->poisonDps = 0.0f;
            e->poisoned = false;

            /* Spawn at camera view edge */
            float viewW = (float)GetScreenWidth();
            float viewH = (float)GetScreenHeight();
            float viewLeft = camera.target.x - viewW / 2.0f;
            float viewRight = camera.target.x + viewW / 2.0f;
            float viewTop = camera.target.y - viewH / 2.0f;
            float viewBottom = camera.target.y + viewH / 2.0f;
            float margin = 100.0f;
            float spawnX, spawnY;
            int edge = RandomInt(0, 3);
            switch (edge) {
                case 0: spawnX = RandomFloat(viewLeft - margin, viewRight + margin);
                        spawnY = viewTop - margin; break;
                case 1: spawnX = RandomFloat(viewLeft - margin, viewRight + margin);
                        spawnY = viewBottom + margin; break;
                case 2: spawnX = viewLeft - margin;
                        spawnY = RandomFloat(viewTop - margin, viewBottom + margin); break;
                case 3: spawnX = viewRight + margin;
                        spawnY = RandomFloat(viewTop - margin, viewBottom + margin); break;
                default: spawnX = viewLeft - margin; spawnY = viewTop - margin; break;
            }
            e->position.x = Clamp(spawnX, 0.0f, worldW);
            e->position.y = Clamp(spawnY, 0.0f, worldH);
            e->active = true;
            return;
        }
    }
}

void SpawnBoss(Enemy enemies[], int maxEnemies, Camera2D camera,
               int bossLevel, float worldW, float worldH) {
    for (int i = 0; i < maxEnemies; i++) {
        if (!enemies[i].active) {
            Enemy *e = &enemies[i];
            EnemyPreset preset = GetEnemyPreset(ENEMY_BOSS);

            e->type = ENEMY_BOSS;
            e->isBoss = true;
            /* Boss scaling: linear growth, not exponential */
            float bossScale = 1.0f + (float)(bossLevel - 1) * 0.5f;
            e->hp = preset.baseHp * bossScale;
            e->maxHp = e->hp;
            e->speed = preset.baseSpeed * (1.0f + (float)(bossLevel - 1) * 0.08f);
            e->damage = preset.baseDamage * (1.0f + (float)(bossLevel - 1) * 0.3f);
            e->expValue = preset.baseExp + bossLevel * 60;
            e->size = preset.size + (float)(bossLevel - 1) * 4.0f;
            e->drawScale = preset.drawScale + (float)(bossLevel - 1) * 0.15f;
            e->color = (Color){220, 30, 30, 255};
            e->hitFlashTimer = 0.0f;
            e->slowTimer = 0.0f;
            e->slowRatio = 1.0f;
            e->poisonTimer = 0.0f;
            e->poisonDps = 0.0f;
            e->poisoned = false;

            /* Spawn at random edge */
            float viewW = (float)GetScreenWidth();
            float viewH = (float)GetScreenHeight();
            float viewLeft = camera.target.x - viewW / 2.0f;
            float margin = 150.0f;
            int edge = RandomInt(0, 3);
            float sx, sy;
            switch (edge) {
                case 0: sx = RandomFloat(viewLeft - margin, viewLeft + viewW + margin);
                        sy = camera.target.y - viewH / 2.0f - margin; break;
                case 1: sx = RandomFloat(viewLeft - margin, viewLeft + viewW + margin);
                        sy = camera.target.y + viewH / 2.0f + margin; break;
                case 2: sx = viewLeft - margin;
                        sy = RandomFloat(camera.target.y - viewH / 2.0f - margin,
                                         camera.target.y + viewH / 2.0f + margin); break;
                case 3: sx = viewLeft + viewW + margin;
                        sy = RandomFloat(camera.target.y - viewH / 2.0f - margin,
                                         camera.target.y + viewH / 2.0f + margin); break;
                default: sx = viewLeft - margin; sy = camera.target.y - margin; break;
            }
            e->position.x = Clamp(sx, 0.0f, worldW);
            e->position.y = Clamp(sy, 0.0f, worldH);
            e->active = true;
            return;
        }
    }
}

/* ========== Update (movement, debuffs, collision) ========== */

void UpdateEnemies(Enemy enemies[], int maxEnemies, Player *player, float delta) {
    for (int i = 0; i < maxEnemies; i++) {
        if (!enemies[i].active) continue;

        Enemy *e = &enemies[i];

        /* Poison damage-over-time */
        if (e->poisoned && e->poisonTimer > 0.0f) {
            e->hp -= e->poisonDps * delta;
            e->poisonTimer -= delta;
            if (e->poisonTimer <= 0.0f) {
                e->poisoned = false;
                e->poisonDps = 0.0f;
                e->poisonTimer = 0.0f;
            }
            /* Enemy died from poison */
            if (e->hp <= 0.0f) {
                e->active = false;
                /* killCount/spawn handled by game.c return-check */
                continue;
            }
        }

        /* Slow timer */
        if (e->slowTimer > 0.0f) {
            e->slowTimer -= delta;
        }

        /* Move toward player */
        float dx = player->position.x - e->position.x;
        float dy = player->position.y - e->position.y;
        float dist = sqrtf(dx * dx + dy * dy);

        float effectiveSpeed = e->speed;
        if (e->slowTimer > 0.0f) {
            effectiveSpeed *= e->slowRatio;
        }

        if (dist > 0.5f) {
            float nx = dx / dist;
            float ny = dy / dist;
            e->position.x += nx * effectiveSpeed * delta;
            e->position.y += ny * effectiveSpeed * delta;
        }

        /* Hit flash timer */
        if (e->hitFlashTimer > 0.0f) {
            e->hitFlashTimer -= delta;
        }

        /* Player collision */
        float collisionDist = e->size + PLAYER_HALF_SIZE;
        if (CheckCollisionCircles(e->position, e->size,
                                  player->position, PLAYER_HALF_SIZE)) {
            TakeDamage(player, e->damage);
            if (dist < collisionDist && dist > 0.1f) {
                float pushBack = collisionDist - dist;
                float nx = dx / dist;
                float ny = dy / dist;
                e->position.x -= nx * pushBack;
                e->position.y -= ny * pushBack;
            }
        }
    }
}

/* ========== Draw ========== */

void DrawEnemies(Enemy enemies[], int maxEnemies) {
    for (int i = 0; i < maxEnemies; i++) {
        if (!enemies[i].active) continue;

        Enemy *e = &enemies[i];
        Color drawColor = e->color;

        if (e->hitFlashTimer > 0.0f) {
            drawColor = WHITE;
        }
        if (e->poisoned) {
            /* Green tint when poisoned */
            drawColor.g = (unsigned char)(drawColor.g + 60 > 255 ? 255 : drawColor.g + 60);
        }
        if (e->slowTimer > 0.0f) {
            drawColor.r = (unsigned char)(drawColor.r * 0.6f);
            drawColor.g = (unsigned char)(drawColor.g * 0.6f);
            drawColor.b = (unsigned char)(drawColor.b + 80 > 255 ? 255 : drawColor.b + 80);
        }

        int px = (int)e->position.x;
        int py = (int)e->position.y;
        float scale = e->drawScale;
        int bodyW = (int)(12.0f * scale);
        int bodyH = (int)(12.0f * scale);
        int headSz = (int)(8.0f * scale);

        if (e->isBoss) {
            /* Boss: largest, crown, bigger eyes */
            bodyW = (int)(24.0f * scale);
            bodyH = (int)(24.0f * scale);
            headSz = (int)(16.0f * scale);
            DrawRectangle(px - bodyW/2, py - bodyH/2, bodyW, bodyH, drawColor);
            /* Crown */
            DrawRectangle(px - bodyW/2, py - bodyH/2 - (int)(6.0f * scale), bodyW,
                          (int)(6.0f * scale), GOLD);
            /* Eyes */
            int eyeS = (int)(4.0f * scale);
            DrawRectangle(px - (int)(6.0f * scale), py - bodyH/2 + (int)(4.0f * scale),
                          eyeS, eyeS, RED);
            DrawRectangle(px + (int)(2.0f * scale), py - bodyH/2 + (int)(4.0f * scale),
                          eyeS, eyeS, RED);
        } else {
            /* Normal enemy: body + head */
            DrawRectangle(px - bodyW/2, py - bodyH/2, bodyW, bodyH, drawColor);
            DrawRectangle(px - headSz/2, py - bodyH/2 - headSz, headSz, headSz, drawColor);
            int eyeS = (headSz > 5) ? (int)(2.0f * scale) : 1;
            DrawRectangle(px - (int)(2.0f * scale) - eyeS/2,
                          py - bodyH/2 - headSz + (int)(2.0f * scale), eyeS, eyeS, RED);
            DrawRectangle(px + (int)(2.0f * scale) - eyeS/2,
                          py - bodyH/2 - headSz + (int)(2.0f * scale), eyeS, eyeS, RED);
        }

        /* HP bar (tanks, elites, bosses) */
        if (e->type == ENEMY_TANK || e->type == ENEMY_ELITE || e->isBoss) {
            float hpRatio = e->hp / e->maxHp;
            int barW = (int)(bodyW * 1.2f);
            int barH = e->isBoss ? 5 : 3;
            int barY = py - bodyH/2 - headSz - (e->isBoss ? 14 : 10);

            DrawRectangle(px - barW/2, barY, barW, barH, DARKGRAY);
            Color hpColor = (hpRatio > 0.5f) ? RED : (hpRatio > 0.25f) ? ORANGE : MAROON;
            DrawRectangle(px - barW/2, barY, (int)(barW * hpRatio), barH, hpColor);
        }
    }
}

/* ========== Combat ========== */

bool DamageEnemy(Enemy *enemy, float damage) {
    if (!enemy->active) return false;
    enemy->hp -= damage;
    enemy->hitFlashTimer = 0.1f;
    if (enemy->hp <= 0.0f) {
        enemy->active = false;
        return true;
    }
    return false;
}

void SlowEnemy(Enemy *enemy, float slowRatio, float duration) {
    if (!enemy->active) return;
    enemy->slowTimer = duration;
    enemy->slowRatio = slowRatio;
}

void PoisonEnemy(Enemy *enemy, float dps, float duration) {
    if (!enemy->active) return;
    /* Boss takes reduced poison (40% effect) */
    if (enemy->isBoss) {
        dps *= 0.4f;
        duration *= 0.4f;
    }
    /* Refresh or stack: use larger values */
    if (enemy->poisoned) {
        if (dps > enemy->poisonDps) enemy->poisonDps = dps;
        if (duration > enemy->poisonTimer) enemy->poisonTimer = duration;
    } else {
        enemy->poisoned = true;
        enemy->poisonDps = dps;
        enemy->poisonTimer = duration;
    }
}

Enemy *GetActiveBoss(Enemy enemies[], int maxEnemies) {
    for (int i = 0; i < maxEnemies; i++) {
        if (enemies[i].active && enemies[i].isBoss) return &enemies[i];
    }
    return NULL;
}

int CountActiveEnemies(Enemy enemies[], int maxEnemies) {
    int count = 0;
    for (int i = 0; i < maxEnemies; i++) {
        if (enemies[i].active) count++;
    }
    return count;
}

/* ========== Exp Orbs (Tier System) ========== */

ExpOrbTier GetExpOrbTier(int expValue) {
    if (expValue < 15)  return ORB_SMALL;
    if (expValue < 35)  return ORB_MEDIUM;
    if (expValue < 80)  return ORB_LARGE;
    return ORB_HUGE;
}

void InitExpOrbPool(ExpOrb orbs[], int maxOrbs) {
    for (int i = 0; i < maxOrbs; i++) {
        orbs[i].active = false;
    }
}

void SpawnExpOrb(ExpOrb orbs[], int maxOrbs, Vector2 position, int expValue) {
    for (int i = 0; i < maxOrbs; i++) {
        if (!orbs[i].active) {
            orbs[i].active = true;
            orbs[i].position = position;
            orbs[i].expValue = expValue;
            orbs[i].tier = GetExpOrbTier(expValue);
            orbs[i].lifetime = 35.0f;
            orbs[i].bobOffset = 0.0f;

            /* Set radius and color based on tier */
            switch (orbs[i].tier) {
                case ORB_SMALL:
                    orbs[i].radius = 5.0f + RandomFloat(0.0f, 2.0f);
                    orbs[i].color = (Color){80, 160, 255, 255};
                    break;
                case ORB_MEDIUM:
                    orbs[i].radius = 8.0f + RandomFloat(0.0f, 2.0f);
                    orbs[i].color = (Color){60, 220, 180, 255};
                    break;
                case ORB_LARGE:
                    orbs[i].radius = 12.0f + RandomFloat(0.0f, 3.0f);
                    orbs[i].color = (Color){180, 80, 255, 255};
                    break;
                case ORB_HUGE:
                    orbs[i].radius = 18.0f + RandomFloat(0.0f, 6.0f);
                    orbs[i].color = (Color){255, 200, 40, 255};
                    break;
            }
            return;
        }
    }
}

void UpdateExpOrbs(ExpOrb orbs[], int maxOrbs, Vector2 playerPos, float delta) {
    for (int i = 0; i < maxOrbs; i++) {
        if (!orbs[i].active) continue;

        ExpOrb *orb = &orbs[i];
        orb->lifetime -= delta;
        if (orb->lifetime <= 0.0f) {
            orb->active = false;
            continue;
        }

        orb->bobOffset += delta * 3.0f;

        /* Attract toward player (range scaled by tier) */
        float dx = playerPos.x - orb->position.x;
        float dy = playerPos.y - orb->position.y;
        float dist = sqrtf(dx * dx + dy * dy);

        /* Larger orbs attract from further away */
        float attractRange = 80.0f + orb->radius * 3.0f;
        if (dist < attractRange && dist > 0.5f) {
            float attractSpeed = 350.0f * (1.0f - dist / attractRange) + 70.0f;
            float nx = dx / dist;
            float ny = dy / dist;
            orb->position.x += nx * attractSpeed * delta;
            orb->position.y += ny * attractSpeed * delta;
        }
    }
}

void DrawExpOrbs(ExpOrb orbs[], int maxOrbs) {
    for (int i = 0; i < maxOrbs; i++) {
        if (!orbs[i].active) continue;

        ExpOrb *orb = &orbs[i];
        float alpha = (orb->lifetime > 5.0f) ? 1.0f : (orb->lifetime / 5.0f);
        int px = (int)orb->position.x;
        int py = (int)(orb->position.y + sinf(orb->bobOffset) * 3.0f);
        int r = (int)orb->radius;

        /* Outer glow */
        DrawCircle(px, py, r + 3,
                   (Color){orb->color.r, orb->color.g, orb->color.b, (unsigned char)(60 * alpha)});
        /* Body */
        DrawCircle(px, py, r,
                   (Color){orb->color.r, orb->color.g, orb->color.b, (unsigned char)(220 * alpha)});
        /* Core */
        DrawCircle(px, py, (r > 10) ? 3 : 2, WHITE);
    }
}
