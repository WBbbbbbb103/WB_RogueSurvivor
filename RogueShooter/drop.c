/**
 * drop.c - Drop System Implementation
 *
 * Expanded drops including poison bullet, multi shot, magnet.
 */

#include "drop.h"
#include <stdlib.h>
#include <math.h>

static void GetDropAppearance(DropType type, Color *color, const char **label) {
    switch (type) {
        case DROP_EXP:             *color = (Color){100, 255, 150, 255}; *label = "EXP"; break;
        case DROP_HEALTH:          *color = (Color){255, 60, 60, 255};   *label = "+HP"; break;
        case DROP_DAMAGE_BOOST:    *color = (Color){255, 150, 30, 255};  *label = "DMG+"; break;
        case DROP_FIRE_RATE_BOOST: *color = (Color){255, 220, 30, 255};  *label = "FR+"; break;
        case DROP_SPEED_BOOST:     *color = (Color){80, 200, 255, 255};  *label = "SPD+"; break;
        case DROP_SHIELD:          *color = (Color){120, 180, 255, 255}; *label = "SHIELD"; break;
        case DROP_AOE_BULLET:      *color = (Color){255, 120, 30, 255};  *label = "AOE"; break;
        case DROP_SLOW_BULLET:     *color = (Color){60, 140, 255, 255};  *label = "SLOW"; break;
        case DROP_POISON_BULLET:   *color = (Color){80, 255, 80, 255};   *label = "PSN"; break;
        case DROP_MULTI_SHOT:      *color = (Color){255, 180, 50, 255};  *label = "MULTI"; break;
        case DROP_NEW_WEAPON:      *color = (Color){255, 50, 255, 255};  *label = "WPN"; break;
        case DROP_MAGNET:          *color = (Color){200, 200, 255, 255}; *label = "MAGNET"; break;
        default:                   *color = WHITE; *label = "?"; break;
    }
}

void InitDropPool(DropItem drops[], int maxDrops) {
    for (int i = 0; i < maxDrops; i++) drops[i].active = false;
}

void SpawnDrop(DropItem drops[], int maxDrops, Vector2 position, DropType type, float value) {
    for (int i = 0; i < maxDrops; i++) {
        if (!drops[i].active) {
            drops[i].active = true;
            drops[i].type = type;
            drops[i].position = position;
            drops[i].value = value;
            drops[i].lifetime = 20.0f;
            drops[i].bobOffset = 0.0f;
            drops[i].radius = 10.0f;
            GetDropAppearance(type, &drops[i].color, &drops[i].label);
            return;
        }
    }
}

void UpdateDrops(DropItem drops[], int maxDrops, Vector2 playerPos, float delta) {
    for (int i = 0; i < maxDrops; i++) {
        if (!drops[i].active) continue;
        DropItem *d = &drops[i];
        d->lifetime -= delta;
        if (d->lifetime <= 0.0f) { d->active = false; continue; }

        d->bobOffset += delta * 2.5f;
        float dx = playerPos.x - d->position.x;
        float dy = playerPos.y - d->position.y;
        float dist = sqrtf(dx * dx + dy * dy);
        float attractRange = 80.0f;
        if (dist < attractRange && dist > 0.5f) {
            float speed = 300.0f * (1.0f - dist / attractRange) + 60.0f;
            float nx = dx / dist, ny = dy / dist;
            d->position.x += nx * speed * delta;
            d->position.y += ny * speed * delta;
        }
    }
}

void DrawDrops(DropItem drops[], int maxDrops) {
    for (int i = 0; i < maxDrops; i++) {
        if (!drops[i].active) continue;
        DropItem *d = &drops[i];
        float alpha = (d->lifetime > 5.0f) ? 1.0f : (d->lifetime / 5.0f);
        int px = (int)d->position.x;
        int py = (int)(d->position.y + sinf(d->bobOffset) * 4.0f);
        int r = (int)d->radius;

        DrawCircle(px, py, r + 3, (Color){d->color.r, d->color.g, d->color.b, (unsigned char)(60 * alpha)});
        DrawCircle(px, py, r, (Color){d->color.r, d->color.g, d->color.b, (unsigned char)(220 * alpha)});
        DrawCircle(px, py, 3, WHITE);
        int lw = MeasureText(d->label, 10);
        DrawText(d->label, px - lw / 2, py - r - 14, 10, (Color){255, 255, 255, (unsigned char)(200 * alpha)});
    }
}
