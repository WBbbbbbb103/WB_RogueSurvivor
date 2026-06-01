/**
 * game.h - Game Manager Module
 *
 * Manages game state machine, coordinates all subsystems
 * (player, enemies, bullets, drops, upgrades, weapons, buffs).
 *
 * C knowledge demonstrated:
 *   - enum for state machine and game mode
 *   - struct for aggregating all game data
 *   - pointer parameters throughout
 */

#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "player.h"
#include "enemy.h"
#include "bullet.h"
#include "upgrade.h"
#include "drop.h"

/* ========== World Constants ========== */
#define WORLD_WIDTH         3200.0f
#define WORLD_HEIGHT        3200.0f
#define SCREEN_WIDTH        1280
#define SCREEN_HEIGHT       720
#define GAME_TITLE          "Rogue Survivor"

/* ========== Game State Enum ========== */
typedef enum {
    STATE_MENU = 0,         /* Main menu */
    STATE_MODE_SELECT,      /* Mode selection (Endless / Stage) */
    STATE_PLAYING,          /* In-game */
    STATE_PAUSED,           /* Paused */
    STATE_LEVEL_UP,         /* Upgrade selection */
    STATE_STAGE_CLEAR,      /* Stage cleared screen */
    STATE_GAME_OVER         /* Game over screen */
} GameState;

/* ========== Game Mode Enum ========== */
typedef enum {
    MODE_ENDLESS = 0,       /* Survive as long as possible */
    MODE_STAGE              /* Clear waves of enemies */
} GameMode;

/* ========== Game Master Struct ========== */
typedef struct {
    /* Game state */
    GameState state;
    GameMode  mode;

    /* Subsystems */
    Player       player;
    WeaponStats  weapon;         /* Current weapon stats (replaces Rifle) */
    Enemy        enemies[MAX_ENEMIES];
    Bullet       bullets[MAX_BULLETS];
    ExpOrb       expOrbs[MAX_EXP_ORBS];
    DropItem     drops[MAX_DROPS];
    UpgradeOption currentUpgrades[UPGRADE_OPTIONS_COUNT];
    Buff         buffs[MAX_BUFFS];

    /* Boss tracking */
    bool bossActive;
    int  bossCount;              /* How many bosses have been spawned */
    float bossSpawnTimer;        /* Timer for endless mode boss spawns */

    /* Camera */
    Camera2D camera;

    /* Game data */
    float gameTime;
    float difficultyMult;
    float spawnTimer;
    float spawnInterval;

    /* Stage mode data */
    int currentStage;
    int enemiesKilledThisStage;
    int enemiesNeededThisStage;
    bool isBossStage;

    /* Announcement */
    char announcement[64];
    float announcementTimer;

    /* High score */
    int  highScore;
    bool highScoreLoaded;

    /* Menu selection index */
    int menuSelection;
} Game;

/* ========== Function Declarations ========== */

void InitGame(Game *game);
void UpdateGame(Game *game);
void DrawGame(Game *game);
void ResetGame(Game *game);

/* Stage mode helpers */
void StartStage(Game *game, int stageNum);
void AdvanceStage(Game *game);

void SaveHighScore(int score);
int  LoadHighScore(void);

#endif /* GAME_H */
