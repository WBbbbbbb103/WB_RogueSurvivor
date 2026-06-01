/**
 * game.c - Game Manager (Final)
 *
 * State machine, spawning, collision (AOE/slow/poison), drops, buffs,
 * difficulty rebalance, debug HUD.
 */

#include "game.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>

/* ========== Forward Declarations ========== */
static void UpdateMenu(Game *game);
static void UpdateModeSelect(Game *game);
static void UpdatePlaying(Game *game);
static void UpdatePaused(Game *game);
static void UpdateLevelUp(Game *game);
static void UpdateStageClear(Game *game);
static void UpdateGameOver(Game *game);

static void DrawMenu(Game *game);
static void DrawModeSelect(Game *game);
static void DrawPlaying(Game *game);
static void DrawPaused(Game *game);
static void DrawLevelUp(Game *game);
static void DrawStageClear(Game *game);
static void DrawGameOver(Game *game);
static void DrawHUD(Game *game);
static void DrawDebugHUD(Game *game);
static void DrawBossHPBar(Game *game);
static void DrawBackground(Game *game);

static void HandleShooting(Game *game);
static void HandleBulletEnemyCollisions(Game *game);
static void HandleExpCollection(Game *game);
static void HandleDropCollection(Game *game);
static void HandlePoisonDOT(Game *game, float delta);
static void HandleEnemySpawning(Game *game, float delta);
static void HandleBossSpawning(Game *game);
static void HandleStageSpawning(Game *game, float delta);
static void ShowAnnouncement(Game *game, const char *text);
static float CalcDifficulty(Game *game);

#define HIGHSCORE_FILE "highscore.txt"

/* ========== Init ========== */

void InitGame(Game *game) {
    srand((unsigned int)time(NULL));
    InitPlayer(&game->player);
    InitWeaponStats(&game->weapon, WEAPON_RIFLE);
    InitEnemyPool(game->enemies, MAX_ENEMIES);
    InitBulletPool(game->bullets, MAX_BULLETS);
    InitExpOrbPool(game->expOrbs, MAX_EXP_ORBS);
    InitDropPool(game->drops, MAX_DROPS);
    InitBuffPool(game->buffs, MAX_BUFFS);

    game->camera.target = game->player.position;
    game->camera.offset = (Vector2){SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f};
    game->camera.rotation = 0.0f; game->camera.zoom = 1.0f;

    game->gameTime = 0.0f; game->difficultyMult = 1.0f;
    game->spawnTimer = 0.0f; game->spawnInterval = 1.5f;
    game->bossActive = false; game->bossCount = 0; game->bossSpawnTimer = 0.0f;
    game->currentStage = 0; game->enemiesKilledThisStage = 0;
    game->enemiesNeededThisStage = 0; game->isBossStage = false;
    game->announcement[0] = '\0'; game->announcementTimer = 0.0f;
    game->highScore = LoadHighScore(); game->highScoreLoaded = true;
    game->state = STATE_MENU; game->menuSelection = 0;
}

void ResetGame(Game *game) {
    GameMode savedMode = game->mode;
    int savedHS = game->highScore;
    InitPlayer(&game->player);
    InitWeaponStats(&game->weapon, WEAPON_RIFLE);
    InitEnemyPool(game->enemies, MAX_ENEMIES);
    InitBulletPool(game->bullets, MAX_BULLETS);
    InitExpOrbPool(game->expOrbs, MAX_EXP_ORBS);
    InitDropPool(game->drops, MAX_DROPS);
    InitBuffPool(game->buffs, MAX_BUFFS);

    game->camera.target = game->player.position;
    game->gameTime = 0.0f; game->difficultyMult = 1.0f;
    game->spawnTimer = 0.0f; game->spawnInterval = 1.5f;
    game->bossActive = false; game->bossCount = 0; game->bossSpawnTimer = 0.0f;
    game->mode = savedMode; game->highScore = savedHS;
    game->announcement[0] = '\0'; game->announcementTimer = 0.0f;

    if (game->mode == MODE_STAGE) { game->currentStage = 0; AdvanceStage(game); }
    game->state = STATE_PLAYING;
}

void StartStage(Game *game, int stageNum) {
    game->currentStage = stageNum;
    game->enemiesKilledThisStage = 0;
    game->isBossStage = (stageNum % 5 == 0);
    if (game->isBossStage) {
        game->enemiesNeededThisStage = 0;
        char msg[64]; sprintf(msg, "STAGE %d - BOSS FIGHT!", stageNum);
        ShowAnnouncement(game, msg);
    } else {
        game->enemiesNeededThisStage = 12 + stageNum * 3;
        if (game->enemiesNeededThisStage > 80) game->enemiesNeededThisStage = 80;
        char msg[64]; sprintf(msg, "STAGE %d", stageNum);
        ShowAnnouncement(game, msg);
    }
}

void AdvanceStage(Game *game) {
    game->currentStage++;
    InitEnemyPool(game->enemies, MAX_ENEMIES);
    game->player.hp += game->player.maxHp * 0.1f;
    if (game->player.hp > game->player.maxHp) game->player.hp = game->player.maxHp;
    if (game->currentStage > 20) {
        game->state = STATE_STAGE_CLEAR;
        if (game->player.score > game->highScore) {
            game->highScore = game->player.score; SaveHighScore(game->highScore);
        }
        return;
    }
    StartStage(game, game->currentStage);
}

void ShowAnnouncement(Game *game, const char *text) {
    strncpy(game->announcement, text, 63); game->announcement[63] = '\0';
    game->announcementTimer = 3.0f;
}

static float CalcDifficulty(Game *game) {
    if (game->mode == MODE_STAGE) return (float)game->currentStage;
    return game->gameTime / 60.0f;
}

/* ========== Main Update ========== */

void UpdateGame(Game *game) {
    switch (game->state) {
        case STATE_MENU:         UpdateMenu(game);         break;
        case STATE_MODE_SELECT:  UpdateModeSelect(game);   break;
        case STATE_PLAYING:      UpdatePlaying(game);      break;
        case STATE_PAUSED:       UpdatePaused(game);       break;
        case STATE_LEVEL_UP:     UpdateLevelUp(game);      break;
        case STATE_STAGE_CLEAR:  UpdateStageClear(game);   break;
        case STATE_GAME_OVER:    UpdateGameOver(game);     break;
    }
}

/* ========== State Updates ========== */

static void UpdateMenu(Game *game) {
    if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        game->state = STATE_MODE_SELECT; game->menuSelection = 0;
    }
}

static void UpdateModeSelect(Game *game) {
    if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))
        game->menuSelection = (game->menuSelection - 1 + 2) % 2;
    if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))
        game->menuSelection = (game->menuSelection + 1) % 2;
    if (IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mp = GetMousePosition();
            int buttonY = SCREEN_HEIGHT / 2 - 20;
            for (int i = 0; i < 2; i++) {
                Rectangle btn = {SCREEN_WIDTH / 2.0f - 150, buttonY + i * 70.0f, 300, 50};
                if (CheckCollisionPointRec(mp, btn)) { game->menuSelection = i; break; }
            }
        }
        game->mode = (game->menuSelection == 0) ? MODE_ENDLESS : MODE_STAGE;
        ResetGame(game);
        if (game->mode == MODE_STAGE) StartStage(game, 1);
    }
}

static void UpdatePlaying(Game *game) {
    float delta = GetFrameTime();
    if (delta > 0.1f) delta = 0.1f;
    game->gameTime += delta;
    if (game->announcementTimer > 0.0f) game->announcementTimer -= delta;

    /* Difficulty */
    float diff = CalcDifficulty(game);
    if (diff <= 10.0f)
        game->difficultyMult = 1.0f + 0.13f * diff;
    else if (diff <= 20.0f)
        game->difficultyMult = 2.3f + 0.07f * (diff - 10.0f);
    else
        game->difficultyMult = 3.0f + 0.035f * (diff - 20.0f);

    /* Spawn interval */
    if (game->mode == MODE_ENDLESS) {
        game->spawnInterval = 1.5f - diff * 0.03f;
        if (game->spawnInterval < 0.2f) game->spawnInterval = 0.2f;
    } else {
        game->spawnInterval = 1.2f - (float)(game->currentStage - 1) * 0.04f;
        if (game->spawnInterval < 0.3f) game->spawnInterval = 0.3f;
    }

    /* Apply speed buff to player's movement stats before update */
    for (int i = 0; i < MAX_BUFFS; i++) {
        if (game->buffs[i].active && game->buffs[i].type == BUFF_SPEED_BOOST) {
            game->player.moveSpeed = PLAYER_INITIAL_MOVE_SPEED * (1.0f + game->buffs[i].value);
            game->player.sprintSpeed = PLAYER_INITIAL_SPRINT_SPEED * (1.0f + game->buffs[i].value);
        }
    }

    UpdatePlayer(&game->player, &game->weapon, game->buffs, MAX_BUFFS, delta,
                 WORLD_WIDTH, WORLD_HEIGHT);

    /* Restore base speed (buff will reapply next frame if still active) */
    if (!HasBuff(game->buffs, MAX_BUFFS, BUFF_SPEED_BOOST)) {
        game->player.moveSpeed = PLAYER_INITIAL_MOVE_SPEED;
        game->player.sprintSpeed = PLAYER_INITIAL_SPRINT_SPEED;
    }

    game->camera.target = game->player.position;
    HandleShooting(game);
    UpdateBullets(game->bullets, MAX_BULLETS, delta, WORLD_WIDTH, WORLD_HEIGHT);
    UpdateEnemies(game->enemies, MAX_ENEMIES, &game->player, delta);

    /* Poison DOT for enemies (before collision so fresh poison doesn't tick) */
    HandlePoisonDOT(game, delta);

    /* Spawning */
    if (game->mode == MODE_ENDLESS) {
        HandleEnemySpawning(game, delta);
        HandleBossSpawning(game);
    } else {
        HandleStageSpawning(game, delta);
    }

    HandleBulletEnemyCollisions(game);

    UpdateExpOrbs(game->expOrbs, MAX_EXP_ORBS, game->player.position, delta);
    HandleExpCollection(game);
    UpdateDrops(game->drops, MAX_DROPS, game->player.position, delta);
    HandleDropCollection(game);

    if (IsKeyPressed(KEY_ESCAPE)) game->state = STATE_PAUSED;
    if (IsPlayerDead(&game->player)) {
        if (game->player.score > game->highScore) {
            game->highScore = game->player.score; SaveHighScore(game->highScore);
        }
        game->state = STATE_GAME_OVER;
    }
}

static void UpdatePaused(Game *game) {
    if (IsKeyPressed(KEY_ESCAPE)) game->state = STATE_PLAYING;
}

static void UpdateLevelUp(Game *game) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mp = GetMousePosition();
        int clicked = GetClickedUpgrade(game->currentUpgrades, UPGRADE_OPTIONS_COUNT,
                                        mp, SCREEN_WIDTH, SCREEN_HEIGHT);
        if (clicked >= 0) {
            ApplyUpgrade(&game->player, &game->weapon, &game->currentUpgrades[clicked]);
            if (game->player.exp >= game->player.expToNextLevel)
                GenerateUpgrades(game->currentUpgrades, UPGRADE_OPTIONS_COUNT, &game->weapon);
            else
                game->state = STATE_PLAYING;
        }
    }
}

static void UpdateStageClear(Game *game) {
    if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) game->state = STATE_MENU;
}

static void UpdateGameOver(Game *game) {
    if (IsKeyPressed(KEY_R)) { ResetGame(game); if (game->mode == MODE_STAGE) StartStage(game, 1); }
    if (IsKeyPressed(KEY_ESCAPE)) game->state = STATE_MENU;
}

/* ========== Poison DOT Handler ========== */

static void HandlePoisonDOT(Game *game, float delta) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!game->enemies[i].active) continue;
        Enemy *e = &game->enemies[i];
        if (!e->poisoned) continue;

        /* Poison damage is applied in UpdateEnemies already.
         * Here we just handle enemy death from poison for rewards. */
        if (e->hp <= 0.0f && e->active) {
            /* Enemy died from poison - award kill */
            e->active = false;
            game->player.killCount++;
            game->enemiesKilledThisStage++;
            SpawnExpOrb(game->expOrbs, MAX_EXP_ORBS, e->position, e->expValue);

            if (e->isBoss) {
                game->bossActive = false;
                SpawnDrop(game->drops, MAX_DROPS, e->position, DROP_HEALTH, 30.0f);
                int rr = RandomInt(1, 100);
                if (rr <= 30) SpawnDrop(game->drops, MAX_DROPS, e->position, DROP_AOE_BULLET, 0.0f);
                else if (rr <= 55) SpawnDrop(game->drops, MAX_DROPS, e->position, DROP_SLOW_BULLET, 0.0f);
                else if (rr <= 75) SpawnDrop(game->drops, MAX_DROPS, e->position, DROP_POISON_BULLET, 0.0f);
                else if (rr <= 88) SpawnDrop(game->drops, MAX_DROPS, e->position, DROP_NEW_WEAPON, 0.0f);
                else if (rr <= 95) SpawnDrop(game->drops, MAX_DROPS, e->position, DROP_SHIELD, 0.0f);
                else SpawnDrop(game->drops, MAX_DROPS, e->position, DROP_MULTI_SHOT, 2.0f);
                for (int g = 0; g < 5; g++) {
                    Vector2 gp = {e->position.x + RandomFloat(-40,40), e->position.y + RandomFloat(-40,40)};
                    SpawnDrop(game->drops, MAX_DROPS, gp, DROP_EXP, (float)(e->expValue / 3));
                }
            } else if (e->type == ENEMY_ELITE) {
                if (RandomInt(1, 100) <= 20) {
                    DropType dt = (RandomInt(0,2)==0) ? DROP_DAMAGE_BOOST :
                                  (RandomInt(0,1)==0) ? DROP_FIRE_RATE_BOOST : DROP_SPEED_BOOST;
                    SpawnDrop(game->drops, MAX_DROPS, e->position, dt, 20.0f);
                }
            }
        }
    }
}

/* ========== Shooting ========== */

static void HandleShooting(Game *game) {
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return;
    WeaponStats *w = &game->weapon;
    if (w->fireTimer > 0.0f) return;

    float effRate = w->fireRate;
    for (int i = 0; i < MAX_BUFFS; i++)
        if (game->buffs[i].active && game->buffs[i].type == BUFF_FIRE_RATE_BOOST)
            effRate *= (1.0f + game->buffs[i].value);
    w->fireTimer = 1.0f / effRate;

    float effDmg = w->damage;
    for (int i = 0; i < MAX_BUFFS; i++)
        if (game->buffs[i].active && game->buffs[i].type == BUFF_DAMAGE_BOOST)
            effDmg *= (1.0f + game->buffs[i].value);

    Vector2 mw = GetScreenToWorld2D(GetMousePosition(), game->camera);
    Vector2 dir = {mw.x - game->player.position.x, mw.y - game->player.position.y};
    dir = Vector2NormalizeSafe(dir);

    FireBullet(game->bullets, MAX_BULLETS, game->player.position, dir,
               effDmg, w->bulletSpeed, w->pierce, w->critChance, w->critMultiplier,
               w->spreadAngle, w->bulletCount,
               w->hasAOE, w->aoeRadius, w->aoeDamageRatio,
               w->hasSlow, w->slowRatio, w->slowDuration,
               w->hasPoison, w->poisonDps, w->poisonDuration);
}

/* ========== Bullet-Enemy Collisions ========== */

static void HandleBulletEnemyCollisions(Game *game) {
    for (int b = 0; b < MAX_BULLETS; b++) {
        if (!game->bullets[b].active) continue;
        Bullet *blt = &game->bullets[b];

        for (int e = 0; e < MAX_ENEMIES; e++) {
            if (!game->enemies[e].active) continue;
            Enemy *en = &game->enemies[e];

            if (CheckCollisionCircles(blt->position, blt->radius, en->position, en->size)) {
                /* AOE splash */
                if (blt->hasAOE) {
                    for (int a = 0; a < MAX_ENEMIES; a++) {
                        if (!game->enemies[a].active || a == e) continue;
                        Enemy *o = &game->enemies[a];
                        if (CheckCollisionCircles(en->position, blt->aoeRadius, o->position, o->size)) {
                            float aoeDmg = blt->damage * blt->aoeDamageRatio;
                            bool killed = DamageEnemy(o, aoeDmg);
                            if (killed) { game->player.killCount++; game->enemiesKilledThisStage++;
                                SpawnExpOrb(game->expOrbs, MAX_EXP_ORBS, o->position, o->expValue); }
                        }
                    }
                }

                /* Slow */
                if (blt->hasSlow) SlowEnemy(en, blt->slowRatio, blt->slowDuration);

                /* Poison */
                if (blt->hasPoison) PoisonEnemy(en, blt->poisonDps, blt->poisonDuration);

                /* Direct hit */
                bool killed = DamageEnemy(en, blt->damage);
                if (killed) {
                    game->player.killCount++; game->enemiesKilledThisStage++;
                    SpawnExpOrb(game->expOrbs, MAX_EXP_ORBS, en->position, en->expValue);

                    if (en->isBoss) {
                        game->bossActive = false;
                        SpawnDrop(game->drops, MAX_DROPS, en->position, DROP_HEALTH, 30.0f);
                        int rr = RandomInt(1, 100);
                        if (rr <= 30) SpawnDrop(game->drops, MAX_DROPS, en->position, DROP_AOE_BULLET, 0.0f);
                        else if (rr <= 55) SpawnDrop(game->drops, MAX_DROPS, en->position, DROP_SLOW_BULLET, 0.0f);
                        else if (rr <= 75) SpawnDrop(game->drops, MAX_DROPS, en->position, DROP_POISON_BULLET, 0.0f);
                        else if (rr <= 88) SpawnDrop(game->drops, MAX_DROPS, en->position, DROP_NEW_WEAPON, 0.0f);
                        else if (rr <= 95) SpawnDrop(game->drops, MAX_DROPS, en->position, DROP_SHIELD, 0.0f);
                        else SpawnDrop(game->drops, MAX_DROPS, en->position, DROP_MULTI_SHOT, 2.0f);
                        for (int g = 0; g < 5; g++) {
                            Vector2 gp = {en->position.x + RandomFloat(-40,40), en->position.y + RandomFloat(-40,40)};
                            SpawnDrop(game->drops, MAX_DROPS, gp, DROP_EXP, (float)(en->expValue / 3));
                        }
                    } else if (en->type == ENEMY_ELITE) {
                        if (RandomInt(1, 100) <= 20) {
                            DropType dt = (RandomInt(0,2)==0) ? DROP_DAMAGE_BOOST :
                                          (RandomInt(0,1)==0) ? DROP_FIRE_RATE_BOOST : DROP_SPEED_BOOST;
                            SpawnDrop(game->drops, MAX_DROPS, en->position, dt, 20.0f);
                        }
                    }
                }

                if (blt->pierce > 0) blt->pierce--;
                else { blt->active = false; break; }
            }
        }
    }
}

/* ========== Exp / Drop Collection ========== */

static void HandleExpCollection(Game *game) {
    for (int i = 0; i < MAX_EXP_ORBS; i++) {
        if (!game->expOrbs[i].active) continue;
        ExpOrb *orb = &game->expOrbs[i];
        if (CheckCollisionCircles(orb->position, orb->radius, game->player.position, PLAYER_HALF_SIZE)) {
            bool canLvl = AddExp(&game->player, orb->expValue);
            orb->active = false;
            if (canLvl) {
                LevelUpPlayer(&game->player);
                GenerateUpgrades(game->currentUpgrades, UPGRADE_OPTIONS_COUNT, &game->weapon);
                game->state = STATE_LEVEL_UP;
                return;
            }
        }
    }
}

static void HandleDropCollection(Game *game) {
    for (int i = 0; i < MAX_DROPS; i++) {
        if (!game->drops[i].active) continue;
        DropItem *d = &game->drops[i];
        if (CheckCollisionCircles(d->position, d->radius, game->player.position, PLAYER_HALF_SIZE)) {
            switch (d->type) {
                case DROP_EXP: AddExp(&game->player, (int)d->value); break;
                case DROP_HEALTH:
                    game->player.hp += d->value;
                    if (game->player.hp > game->player.maxHp) game->player.hp = game->player.maxHp;
                    break;
                case DROP_DAMAGE_BOOST: AddBuff(game->buffs,MAX_BUFFS,BUFF_DAMAGE_BOOST,0.30f,20.0f); break;
                case DROP_FIRE_RATE_BOOST: AddBuff(game->buffs,MAX_BUFFS,BUFF_FIRE_RATE_BOOST,0.30f,20.0f); break;
                case DROP_SPEED_BOOST: AddBuff(game->buffs,MAX_BUFFS,BUFF_SPEED_BOOST,0.20f,20.0f); break;
                case DROP_SHIELD: AddBuff(game->buffs,MAX_BUFFS,BUFF_SHIELD,0.0f,999.0f); break;
                case DROP_AOE_BULLET:
                    game->weapon.hasAOE = true; game->weapon.aoeRadius = 80.0f; game->weapon.aoeDamageRatio = 0.40f;
                    ShowAnnouncement(game, "AOE Bullets Enabled!");
                    break;
                case DROP_SLOW_BULLET:
                    game->weapon.hasSlow = true; game->weapon.slowRatio = 0.40f; game->weapon.slowDuration = 2.0f;
                    ShowAnnouncement(game, "Slow Bullets Enabled!");
                    break;
                case DROP_POISON_BULLET:
                    game->weapon.hasPoison = true;
                    game->weapon.poisonDps = game->weapon.damage * 0.25f;
                    game->weapon.poisonDuration = 4.0f;
                    ShowAnnouncement(game, "Poison Bullets Enabled!");
                    break;
                case DROP_MULTI_SHOT:
                    game->weapon.bulletCount += (int)d->value;
                    if (game->weapon.bulletCount > MAX_BULLET_COUNT) game->weapon.bulletCount = MAX_BULLET_COUNT;
                    break;
                case DROP_NEW_WEAPON: {
                    WeaponType types[] = {WEAPON_SHOTGUN, WEAPON_SMG, WEAPON_SNIPER};
                    WeaponType nw = types[RandomInt(0,2)];
                    SwitchWeapon(&game->weapon, nw);
                    char msg[64]; sprintf(msg, "New Weapon: %s!", GetWeaponName(nw));
                    ShowAnnouncement(game, msg);
                    break;
                }
                case DROP_MAGNET:
                    AddBuff(game->buffs, MAX_BUFFS, BUFF_MAGNET, 0.0f, 15.0f);
                    ShowAnnouncement(game, "Magnet Active!");
                    break;
                default: break;
            }
            d->active = false;
        }
    }
}

/* ========== Spawning ========== */

static void HandleEnemySpawning(Game *game, float delta) {
    game->spawnTimer += delta;
    while (game->spawnTimer >= game->spawnInterval) {
        game->spawnTimer -= game->spawnInterval;
        int activeCount = CountActiveEnemies(game->enemies, MAX_ENEMIES);
        int maxActive = 50 + (int)(CalcDifficulty(game) * 3.0f);
        if (maxActive > MAX_ENEMIES) maxActive = MAX_ENEMIES;
        if (activeCount >= maxActive) continue;

        int spawnCount = 1;
        if (game->difficultyMult > 1.5f) spawnCount = 2;
        if (game->difficultyMult > 2.5f) spawnCount = 3;
        for (int s = 0; s < spawnCount && activeCount + s < maxActive; s++)
            SpawnEnemy(game->enemies, MAX_ENEMIES, game->camera, game->difficultyMult,
                      WORLD_WIDTH, WORLD_HEIGHT, 0.0f);
    }
}

static void HandleBossSpawning(Game *game) {
    float bossInterval = 90.0f;
    game->bossSpawnTimer += GetFrameTime();
    if (game->bossSpawnTimer >= bossInterval && !game->bossActive) {
        game->bossSpawnTimer -= bossInterval; game->bossCount++;
        if (CountActiveEnemies(game->enemies, MAX_ENEMIES) < MAX_ENEMIES - 1) {
            SpawnBoss(game->enemies, MAX_ENEMIES, game->camera, game->bossCount, WORLD_WIDTH, WORLD_HEIGHT);
            game->bossActive = true;
            ShowAnnouncement(game, "BOSS INCOMING!");
        }
    }
    if (game->bossActive)
        game->bossActive = (GetActiveBoss(game->enemies, MAX_ENEMIES) != NULL);
}

static void HandleStageSpawning(Game *game, float delta) {
    if (game->isBossStage) {
        if (!game->bossActive && GetActiveBoss(game->enemies, MAX_ENEMIES) == NULL) {
            SpawnBoss(game->enemies, MAX_ENEMIES, game->camera, game->currentStage / 5, WORLD_WIDTH, WORLD_HEIGHT);
            game->bossActive = true;
        } else if (game->bossActive && GetActiveBoss(game->enemies, MAX_ENEMIES) == NULL) {
            game->bossActive = false; AdvanceStage(game);
        }
        return;
    }
    game->spawnTimer += delta;
    while (game->spawnTimer >= game->spawnInterval) {
        game->spawnTimer -= game->spawnInterval;
        if (game->enemiesKilledThisStage >= game->enemiesNeededThisStage) { AdvanceStage(game); return; }
        int activeCount = CountActiveEnemies(game->enemies, MAX_ENEMIES);
        int maxActive = 30 + game->currentStage * 3;
        if (maxActive > 150) maxActive = 150;
        if (activeCount < maxActive)
            SpawnEnemy(game->enemies, MAX_ENEMIES, game->camera, game->difficultyMult,
                      WORLD_WIDTH, WORLD_HEIGHT, 0.0f);
    }
}

/* ========== Main Draw ========== */

void DrawGame(Game *game) {
    BeginDrawing(); ClearBackground(BLACK);
    switch (game->state) {
        case STATE_MENU:         DrawMenu(game);         break;
        case STATE_MODE_SELECT:  DrawModeSelect(game);   break;
        case STATE_PLAYING:      DrawPlaying(game);      break;
        case STATE_PAUSED:       DrawPaused(game);       break;
        case STATE_LEVEL_UP:     DrawLevelUp(game);      break;
        case STATE_STAGE_CLEAR:  DrawStageClear(game);   break;
        case STATE_GAME_OVER:    DrawGameOver(game);     break;
    }
    EndDrawing();
}

static void DrawMenu(Game *game) {
    (void)game;
    const char *t = "ROGUE SURVIVOR";
    int tw = MeasureText(t, 60);
    DrawText(t, SCREEN_WIDTH/2-tw/2, SCREEN_HEIGHT/3-40, 60, (Color){220,50,50,255});
    const char *s = "A Roguelike Shooter";
    int sw = MeasureText(s, 28);
    DrawText(s, SCREEN_WIDTH/2-sw/2, SCREEN_HEIGHT/3+30, 28, (Color){200,180,100,255});

    const char *ctrls[] = {
        "WASD - Move  |  Mouse - Shoot  |  Shift - Sprint",
        "ESC - Pause  |  R - Restart after death",
        "",
        "Press ENTER or Click to Start",
    };
    int sy = SCREEN_HEIGHT/2+20;
    for (int i = 0; i < 4; i++) {
        int w = MeasureText(ctrls[i], 18);
        Color c = (i==3)?(Color){255,255,150,255}:(Color){180,180,180,255};
        DrawText(ctrls[i], SCREEN_WIDTH/2-w/2, sy+i*28, 18, c);
    }
    if (game->highScore > 0) {
        char hs[64]; sprintf(hs, "High Score: %d", game->highScore);
        int hw = MeasureText(hs, 20);
        DrawText(hs, SCREEN_WIDTH/2-hw/2, SCREEN_HEIGHT-60, 20, GOLD);
    }
}

static void DrawModeSelect(Game *game) {
    const char *t = "SELECT MODE";
    int tw = MeasureText(t, 44);
    DrawText(t, SCREEN_WIDTH/2-tw/2, SCREEN_HEIGHT/4, 44, GOLD);
    const char *modes[] = {"ENDLESS - Survive as long as possible!","STAGE - Clear 20 stages to win!"};
    const char *labels[] = {"Endless Mode","Stage Mode"};
    int by = SCREEN_HEIGHT/2-20;
    for (int i = 0; i < 2; i++) {
        int y = by+i*70;
        Color bg = (i==game->menuSelection)?(Color){60,100,180,255}:(Color){40,40,60,255};
        Color bd = (i==game->menuSelection)?(Color){100,180,255,255}:(Color){80,80,100,255};
        DrawRectangle(SCREEN_WIDTH/2-150, y, 300, 50, bg);
        DrawRectangleLines(SCREEN_WIDTH/2-150, y, 300, 50, bd);
        int lw = MeasureText(labels[i], 24);
        DrawText(labels[i], SCREEN_WIDTH/2-lw/2, y+6, 24, WHITE);
        int dw = MeasureText(modes[i], 16);
        DrawText(modes[i], SCREEN_WIDTH/2-dw/2, y+32, 16, (Color){200,200,200,255});
    }
    const char *h = "W/S or Arrows to select  |  ENTER or Click to confirm";
    int hw = MeasureText(h, 16);
    DrawText(h, SCREEN_WIDTH/2-hw/2, SCREEN_HEIGHT-60, 16, (Color){180,180,180,255});
}

static void DrawPlaying(Game *game) {
    BeginMode2D(game->camera);
    DrawBackground(game);
    DrawDrops(game->drops, MAX_DROPS);
    DrawExpOrbs(game->expOrbs, MAX_EXP_ORBS);
    DrawBullets(game->bullets, MAX_BULLETS);
    DrawEnemies(game->enemies, MAX_ENEMIES);
    DrawPlayer(&game->player);
    EndMode2D();

    if (game->announcementTimer > 0.0f) {
        float a = (game->announcementTimer > 2.5f) ? 1.0f : (game->announcementTimer / 2.5f);
        int aw = MeasureText(game->announcement, 36);
        DrawText(game->announcement, SCREEN_WIDTH/2-aw/2, SCREEN_HEIGHT/2-100, 36,
                 (Color){255,220,50,(unsigned char)(255*a)});
    }
    DrawBossHPBar(game);
    DrawHUD(game);
    /* Toggle debug HUD with F1 */
    if (IsKeyDown(KEY_F1)) DrawDebugHUD(game);
}

static void DrawPaused(Game *game) {
    BeginMode2D(game->camera);
    DrawBackground(game); DrawDrops(game->drops, MAX_DROPS);
    DrawExpOrbs(game->expOrbs, MAX_EXP_ORBS); DrawBullets(game->bullets, MAX_BULLETS);
    DrawEnemies(game->enemies, MAX_ENEMIES); DrawPlayer(&game->player);
    EndMode2D();
    DrawRectangle(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,(Color){0,0,0,150});
    const char *p = "GAME PAUSED"; int pw = MeasureText(p,48);
    DrawText(p, SCREEN_WIDTH/2-pw/2, SCREEN_HEIGHT/2-40, 48, WHITE);
    const char *h = "Press ESC to Resume"; int hw = MeasureText(h,20);
    DrawText(h, SCREEN_WIDTH/2-hw/2, SCREEN_HEIGHT/2+20, 20, (Color){200,200,200,255});
    DrawHUD(game);
}

static void DrawLevelUp(Game *game) {
    BeginMode2D(game->camera);
    DrawBackground(game); DrawDrops(game->drops, MAX_DROPS);
    DrawExpOrbs(game->expOrbs, MAX_EXP_ORBS); DrawBullets(game->bullets, MAX_BULLETS);
    DrawEnemies(game->enemies, MAX_ENEMIES); DrawPlayer(&game->player);
    EndMode2D();
    DrawUpgradeUI(game->currentUpgrades, UPGRADE_OPTIONS_COUNT, SCREEN_WIDTH, SCREEN_HEIGHT);
}

static void DrawStageClear(Game *game) {
    DrawRectangle(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,(Color){20,20,50,220});
    const char *v = "VICTORY!"; int vw = MeasureText(v,56);
    DrawText(v, SCREEN_WIDTH/2-vw/2, SCREEN_HEIGHT/3-40, 56, GOLD);
    const char *sub = "You cleared all 20 stages!";
    int sw = MeasureText(sub,24);
    DrawText(sub, SCREEN_WIDTH/2-sw/2, SCREEN_HEIGHT/2-10, 24, WHITE);
    char st[4][64];
    sprintf(st[0],"Final Score: %d",game->player.score);
    sprintf(st[1],"Level: %d",game->player.level);
    sprintf(st[2],"Kills: %d",game->player.killCount);
    sprintf(st[3],"High Score: %d",game->highScore);
    int sy = SCREEN_HEIGHT/2+30;
    for (int i=0;i<4;i++) {
        int w = MeasureText(st[i],20);
        Color c = (i==3)?GOLD:(Color){220,220,220,255};
        DrawText(st[i], SCREEN_WIDTH/2-w/2, sy+i*28, 20, c);
    }
    const char *r = "Press R or ENTER to return to Menu";
    int rw = MeasureText(r,20);
    DrawText(r, SCREEN_WIDTH/2-rw/2, SCREEN_HEIGHT-80, 20, (Color){255,255,150,255});
}

static void DrawGameOver(Game *game) {
    BeginMode2D(game->camera);
    DrawBackground(game); DrawDrops(game->drops, MAX_DROPS);
    DrawExpOrbs(game->expOrbs, MAX_EXP_ORBS); DrawEnemies(game->enemies, MAX_ENEMIES);
    DrawPlayer(&game->player);
    EndMode2D();
    DrawRectangle(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,(Color){40,0,0,200});
    const char *g = "G A M E   O V E R"; int gw = MeasureText(g,56);
    DrawText(g, SCREEN_WIDTH/2-gw/2, SCREEN_HEIGHT/3-40, 56, RED);
    char st[5][64];
    sprintf(st[0],"Survival: %.1f sec",game->gameTime);
    sprintf(st[1],"Kills: %d",game->player.killCount);
    sprintf(st[2],"Level: %d",game->player.level);
    sprintf(st[3],"Score: %d",game->player.score);
    sprintf(st[4],"Best: %d",game->highScore);
    int sy = SCREEN_HEIGHT/2-20;
    for (int i=0;i<5;i++) {
        int w = MeasureText(st[i],22);
        Color c = (i==4)?GOLD:(Color){220,220,220,255};
        DrawText(st[i], SCREEN_WIDTH/2-w/2, sy+i*32, 22, c);
    }
    const char *r = "Press R to Retry  |  ESC to Menu";
    int rw = MeasureText(r,22);
    DrawText(r, SCREEN_WIDTH/2-rw/2, SCREEN_HEIGHT-80, 22, (Color){255,255,150,255});
}

/* ========== HUD ========== */

static void DrawHUD(Game *game) {
    Player *p = &game->player; WeaponStats *w = &game->weapon;
    int m = 10, pw = 230;

    /* HP bar */
    DrawRectangle(m, m, pw, 18, (Color){60,60,60,200});
    float hr = p->hp/p->maxHp;
    DrawRectangle(m, m, (int)(pw*hr), 18, (hr>0.5f)?GREEN:((hr>0.25f)?YELLOW:RED));
    DrawRectangleLines(m, m, pw, 18, (Color){150,150,150,200});
    char ht[32]; sprintf(ht,"HP: %.0f/%.0f",p->hp,p->maxHp);
    DrawText(ht, m+4, m+1, 13, WHITE);

    /* EXP bar */
    int ey = m+22;
    DrawRectangle(m, ey, pw, 12, (Color){40,40,80,200});
    float er = (float)p->exp/(float)p->expToNextLevel;
    DrawRectangle(m, ey, (int)(pw*er), 12, (Color){100,180,255,255});
    DrawRectangleLines(m, ey, pw, 12, (Color){120,120,180,200});
    char et[32]; sprintf(et,"EXP: %d/%d",p->exp,p->expToNextLevel);
    DrawText(et, m+4, ey-1, 10, WHITE);
    char lv[16]; sprintf(lv,"Lv.%d",p->level);
    DrawText(lv, m, ey+16, 18, GOLD);
    if (p->hasShield) DrawText("SHIELD", m, ey+36, 12, (Color){100,200,255,255});

    /* Right panel */
    int rx = SCREEN_WIDTH-m-pw;
    DrawRectangle(rx, m, pw, 10, (Color){50,50,50,200});
    float sr = p->sprintStamina/SPRINT_MAX_STAMINA;
    DrawRectangle(rx, m, (int)(pw*sr), 10, (sr>0.3f)?(Color){100,200,255,255}:(Color){200,100,100,255});
    DrawRectangleLines(rx, m, pw, 10, (Color){120,120,120,200});
    DrawText("Stamina", rx+2, m-1, 8, WHITE);

    char sc[32]; sprintf(sc,"Score: %d",p->score); DrawText(sc, rx, m+14, 16, WHITE);
    char kl[32]; sprintf(kl,"Kills: %d",p->killCount); DrawText(kl, rx, m+34, 16, WHITE);
    int mn = (int)game->gameTime/60, sec = (int)game->gameTime%60;
    char tm[32]; sprintf(tm,"Time: %02d:%02d",mn,sec); DrawText(tm, rx, m+54, 16, WHITE);
    const char *modeT = (game->mode==MODE_ENDLESS)?"Mode: Endless":"Mode: Stage";
    DrawText(modeT, rx, m+74, 16, GOLD);
    if (game->mode==MODE_STAGE) {
        char stg[32];
        if (game->isBossStage) sprintf(stg,"Stage %d - BOSS",game->currentStage);
        else sprintf(stg,"Stage %d: %d/%d",game->currentStage,game->enemiesKilledThisStage,game->enemiesNeededThisStage);
        DrawText(stg, rx, m+94, 16, (Color){255,200,100,255});
    }
    char hs[32]; sprintf(hs,"Best: %d",game->highScore); DrawText(hs, rx, m+114, 14, GOLD);

    /* Weapon info */
    int wy = SCREEN_HEIGHT-120;
    DrawRectangle(m-2, wy-2, pw+4, 110, (Color){20,20,30,200});
    DrawRectangleLines(m-2, wy-2, pw+4, 110, (Color){100,100,100,150});
    char wl[32]; sprintf(wl,"Weapon: %s",GetWeaponName(w->type));
    DrawText(wl, m+4, wy, 14, (Color){200,200,200,255});
    char ws[5][32];
    sprintf(ws[0],"DMG:%.0f  Rate:%.1f/s",w->damage,w->fireRate);
    sprintf(ws[1],"Bullets:%d  Pierce:%d",w->bulletCount,w->pierce);
    sprintf(ws[2],"Crit:%.0f%% x%.1f",w->critChance*100,w->critMultiplier);
    sprintf(ws[3],"AOE:%s Slow:%s PSN:%s",w->hasAOE?"ON":"--",w->hasSlow?"ON":"--",w->hasPoison?"ON":"--");
    sprintf(ws[4],"Bullet cap: %d",MAX_BULLET_COUNT);
    for (int i=0;i<5;i++) DrawText(ws[i], m+4, wy+18+i*14, 11, (Color){180,180,180,255});

    /* Active buffs */
    int bx = SCREEN_WIDTH/2-80, by = SCREEN_HEIGHT-40, bi=0;
    for (int i=0;i<MAX_BUFFS;i++) {
        if (game->buffs[i].active && game->buffs[i].type != BUFF_SHIELD) {
            char bt[48];
            sprintf(bt,"%s %.0fs",GetBuffName(game->buffs[i].type),game->buffs[i].remainingTime);
            DrawText(bt, bx, by+bi*14, 14, (Color){255,200,100,255});
            bi++;
        }
    }
}

static void DrawDebugHUD(Game *game) {
    int x=10, y=SCREEN_HEIGHT-180;
    float d = CalcDifficulty(game);
    char dbg[8][64];
    sprintf(dbg[0],"DEBUG (F1 to toggle)");
    sprintf(dbg[1],"Difficulty: %.1f",d);
    sprintf(dbg[2],"HP Mult: %.2f",game->difficultyMult);
    sprintf(dbg[3],"Spawn Int: %.2fs",game->spawnInterval);
    sprintf(dbg[4],"Active Enemies: %d",CountActiveEnemies(game->enemies,MAX_ENEMIES));
    sprintf(dbg[5],"Boss Count: %d  Active: %s",game->bossCount,game->bossActive?"YES":"no");
    sprintf(dbg[6],"Stage: %d  KillGoal: %d",game->currentStage,game->enemiesNeededThisStage);
    float eliteRate = (game->difficultyMult<5)?0:(game->difficultyMult<12)?5:(game->difficultyMult<20)?10:20;
    sprintf(dbg[7],"Elite Rate: ~%.0f%%",eliteRate);
    for (int i=0;i<8;i++) DrawText(dbg[i], x, y+i*14, 12, (Color){200,200,200,220});
}

/* ========== Boss HP Bar ========== */

static void DrawBossHPBar(Game *game) {
    Enemy *boss = GetActiveBoss(game->enemies, MAX_ENEMIES);
    if (!boss) return;
    int bw=400, bh=14, bx=SCREEN_WIDTH/2-bw/2, by=10;
    DrawRectangle(bx, by, bw, bh, (Color){30,30,30,220});
    float r = boss->hp/boss->maxHp;
    DrawRectangle(bx, by, (int)(bw*r), bh, (r>0.5f)?MAROON:((r>0.25f)?RED:(Color){200,30,30,255}));
    DrawRectangleLines(bx, by, bw, bh, (Color){180,180,180,255});
    char bt[64]; sprintf(bt,"BOSS  HP: %.0f/%.0f",boss->hp,boss->maxHp);
    int tw = MeasureText(bt,14); DrawText(bt, SCREEN_WIDTH/2-tw/2, by+bh+2, 14, WHITE);
}

/* ========== Background ========== */

static void DrawBackground(Game *game) {
    (void)game;
    DrawRectangle(0,0,(int)WORLD_WIDTH,(int)WORLD_HEIGHT,(Color){25,30,25,255});
    Color gc = {35,42,35,255}; int gs=64;
    float vw=SCREEN_WIDTH, vh=SCREEN_HEIGHT;
    int sx=((int)(game->camera.target.x-vw/2)/gs)*gs, sy=((int)(game->camera.target.y-vh/2)/gs)*gs;
    int ex=(int)(game->camera.target.x+vw/2)+gs, ey=(int)(game->camera.target.y+vh/2)+gs;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;
    if (ex > (int)WORLD_WIDTH) ex = (int)WORLD_WIDTH;
    if (ey > (int)WORLD_HEIGHT) ey = (int)WORLD_HEIGHT;
    for(int x=sx;x<=ex;x+=gs) DrawLine(x,sy,x,ey,gc);
    for(int y=sy;y<=ey;y+=gs) DrawLine(sx,y,ex,y,gc);
    DrawRectangleLines(0,0,(int)WORLD_WIDTH,(int)WORLD_HEIGHT,(Color){100,30,30,255});
    DrawRectangleLines(1,1,(int)WORLD_WIDTH-2,(int)WORLD_HEIGHT-2,(Color){60,20,20,255});
}

/* ========== High Score I/O ========== */

void SaveHighScore(int score) {
    FILE *fp = fopen(HIGHSCORE_FILE, "w");
    if(fp) { fprintf(fp,"%d\n",score); fclose(fp); }
}
int LoadHighScore(void) {
    FILE *fp = fopen(HIGHSCORE_FILE, "r");
    if(!fp) return 0;
    int s=0; if(fscanf(fp,"%d",&s)!=1) s=0; fclose(fp); return s;
}
