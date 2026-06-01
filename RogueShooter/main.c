/**
 * main.c - Game Entry Point
 *
 * Rogue Survivor - 2D Pixel-Art Roguelike Shooter
 * C Language Final Project using raylib graphics library.
 *
 * Game features:
 *   - Endless mode: survive as long as possible
 *   - Stage mode: clear 20 stages to win
 *   - 5 enemy types including Boss
 *   - Drop/loot system with buffs
 *   - 4 weapons (Rifle, Shotgun, SMG, Sniper)
 *   - AOE and slow bullet special effects
 *   - Upgrade system with 12 upgrade types
 *
 * C knowledge demonstrated:
 *   - Multi-file modular structure
 *   - Game state machine (enum)
 *   - Structs for game data management
 *   - Pointer parameters
 *   - Array object pools
 *   - Collision detection
 *   - Random number generation
 *   - File I/O
 */

#include "game.h"

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, GAME_TITLE);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);  /* We handle ESC manually */

    Game game;
    InitGame(&game);

    while (!WindowShouldClose()) {
        UpdateGame(&game);
        DrawGame(&game);
    }

    CloseWindow();
    return 0;
}
