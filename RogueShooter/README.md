# Rogue Survivor - 2D Roguelike Shooter

> C Language Final Project | raylib Graphics Library

---

## Project Overview

A 2D pixel-art roguelike shooter built in pure C with raylib. The player controls a survivor, fights waves of zombies, collects experience, levels up, and chooses random upgrades. Features two game modes, boss fights, a drop/loot system, multiple weapons, and temporary buffs.

**All UI text is in English** to ensure correct rendering on any system.

---

## File Structure

```
RogueShooter/
├── main.c          (43 lines)  Game entry point
├── game.h          (123 lines) Game state machine, mode enums, master struct
├── game.c          (650 lines) State logic, spawning, collision, HUD, boss bar
├── player.h        (107 lines) Player, WeaponStats, Buff structs
├── player.c        (247 lines) Movement, weapons, buff system
├── enemy.h         (93 lines)  Enemy types (incl. Boss), exp orb struct
├── enemy.c         (290 lines) Spawning, AI, slow effect, boss spawn
├── bullet.h        (53 lines)  Bullet struct with AOE/slow flags
├── bullet.c        (121 lines) Firing, AOE/slow visual effects
├── drop.h          (55 lines)  Drop item types and struct
├── drop.c          (108 lines) Drop spawning, attraction, rendering
├── upgrade.h       (48 lines)  Upgrade types, selection UI
├── upgrade.c       (248 lines) Random generation, card UI, application
├── utils.h         (44 lines)  Math/random utility functions
├── utils.c         (47 lines)  Utility implementations
├── README.md                  This file
├── Makefile                   Build configuration
├── raylib.dll                 raylib runtime DLL
└── RogueSurvivor.exe          Compiled executable
```

---

## How to Build & Run

### Prerequisites

- MinGW-w64 (gcc)
- raylib 6.0 extracted to `C:/raylib/raylib-6.0_win64_mingw-w64/`

### Compile

```bash
cd RogueShooter

gcc -o RogueSurvivor.exe main.c player.c enemy.c bullet.c upgrade.c drop.c game.c utils.c \
    -IC:/raylib/raylib-6.0_win64_mingw-w64/include \
    -LC:/raylib/raylib-6.0_win64_mingw-w64/lib \
    -lraylibdll -lopengl32 -lgdi32 -lwinmm -lm \
    -Wall -O2 -std=c99
```

Or use make:
```bash
make
```

### Run

Double-click `RogueSurvivor.exe` or run:
```bash
./RogueSurvivor.exe
```

`raylib.dll` must be in the same directory as the executable.

---

## Controls

| Key | Action |
|-----|--------|
| W A S D | Move |
| Left Mouse (hold) | Shoot toward cursor |
| Shift (hold) | Sprint (uses stamina) |
| ESC | Pause / Resume |
| R | Restart after death |
| ENTER | Confirm menu selection |

---

## Game Modes

### Endless Mode
- Survive as long as possible
- Enemies get stronger over time
- Boss spawns every 90 seconds
- No win condition - aim for the highest score

### Stage Mode
- Clear enemies to advance through 20 stages
- Stage 5, 10, 15, 20 are boss stages
- Small heal after each stage
- Clear stage 20 to win!

---

## Enemy Types

| Type | Color | HP | Speed | Traits |
|------|-------|-----|-------|--------|
| Zombie | Green | 40 | 80 | Common |
| Runner | Yellow-green | 25 | 140 | Fast, low HP |
| Tank | Dark red | 120 | 45 | Slow, high HP |
| Elite | Purple | 200 | 95 | Rare, high stats |
| Boss | Red | 500+ | 50 | Huge, drops rare loot |

---

## Weapons

| Weapon | Damage | Fire Rate | Bullets | Special |
|--------|--------|-----------|---------|---------|
| Rifle | 20 | 6.0/s | 1 | Balanced starter |
| Shotgun | 14 | 3.0/s | 5 | Wide spread |
| SMG | 10 | 14.0/s | 1 | Extreme fire rate |
| Sniper | 80 | 1.5/s | 1 | Pierce 3, high crit |

New weapons are obtained from Boss drops (DROP_NEW_WEAPON).

---

## Drop System

Killing bosses and elites drops loot items:

| Drop | Effect |
|------|--------|
| EXP Gem | Experience points |
| Health Pack | Restore HP |
| Damage Boost | +30% damage for 20s |
| Fire Rate Boost | +30% fire rate for 20s |
| Shield | Blocks one hit |
| AOE Bullet | Bullets deal splash damage |
| Slow Bullet | Bullets slow enemies |
| New Weapon | Random weapon (Shotgun/SMG/Sniper) |

---

## Buff System

Temporary buffs from drops:
- **DMG Up** - Increased weapon damage
- **FireRate Up** - Increased fire rate
- **Speed Up** - Faster movement
- **Shield** - Absorbs one hit

Buffs display remaining time in the HUD. Same-type buffs refresh duration instead of stacking.

---

## Upgrade System (Level Up)

12 upgrade types, 3 offered randomly per level:

| Upgrade | Effect |
|---------|--------|
| Damage Up | +25% damage |
| Fire Rate Up | +15% fire rate |
| Multi Shot | +1 bullet per shot |
| Bullet Speed Up | +20% bullet speed |
| Piercing Rounds | +1 pierce |
| Vitality Up | +25 max HP |
| Med Kit | Heal 30% HP |
| Speed Up | +10% move speed |
| Critical Eye | +5% crit chance |
| Deadly Strike | +25% crit damage |
| Blast Radius | +20% AOE radius (if AOE enabled) |
| Cryo Rounds | +25% slow duration (if slow enabled) |

---

## C Language Knowledge Demonstrated

| Concept | Where |
|---------|-------|
| **struct** | Player, Enemy, Bullet, WeaponStats, DropItem, Buff, Game |
| **enum** | GameState, GameMode, EnemyType, WeaponType, BuffType, DropType, UpgradeType |
| **Array pools** | enemies[300], bullets[600], drops[300], expOrbs[350] with active flags |
| **Pointer params** | All functions pass structs by pointer |
| **Function encapsulation** | 7 .c modules with clear responsibilities |
| **Random numbers** | Spawn positions, enemy types, crit rolls, upgrade generation |
| **Collision detection** | CheckCollisionCircles for bullet-enemy, player-drop, player-exp |
| **Math operations** | Vector normalization, distance, sin/cos for angles |
| **State machine** | 7 states: MENU, MODE_SELECT, PLAYING, PAUSED, LEVEL_UP, STAGE_CLEAR, GAME_OVER |
| **File I/O** | fopen/fprintf/fscanf for high score persistence |
| **Multi-file build** | 7 .c files, 7 .h files, Makefile |

---

## Future Extensions

- Sound effects (raylib audio support)
- More weapons and enemy types
- Obstacles and terrain
- Particle effects
- Achievement system
- Full save/load system
- Online leaderboard

---

## References

- raylib: https://www.raylib.com/
- Game design inspired by Vampire Survivors
