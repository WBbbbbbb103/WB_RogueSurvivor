/**
 * drop.h - Drop / Loot System
 *
 * Drop types for boss/elite kills.
 */

#ifndef DROP_H
#define DROP_H

#include "raylib.h"
#include <stdbool.h>

#define MAX_DROPS 350

typedef enum {
    DROP_EXP = 0,
    DROP_HEALTH,
    DROP_DAMAGE_BOOST,
    DROP_FIRE_RATE_BOOST,
    DROP_SPEED_BOOST,
    DROP_SHIELD,
    DROP_AOE_BULLET,
    DROP_SLOW_BULLET,
    DROP_POISON_BULLET,
    DROP_MULTI_SHOT,
    DROP_NEW_WEAPON,
    DROP_MAGNET,
    DROP_TYPE_COUNT
} DropType;

typedef struct {
    bool active;
    DropType type;
    Vector2 position;
    float radius;
    float value;
    float lifetime;
    float bobOffset;
    Color color;
    const char *label;
} DropItem;

void InitDropPool(DropItem drops[], int maxDrops);
void SpawnDrop(DropItem drops[], int maxDrops, Vector2 position, DropType type, float value);
void UpdateDrops(DropItem drops[], int maxDrops, Vector2 playerPos, float delta);
void DrawDrops(DropItem drops[], int maxDrops);

#endif /* DROP_H */
