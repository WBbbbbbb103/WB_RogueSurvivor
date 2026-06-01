/**
 * utils.js - Utility functions for the web version
 * Vector math, random, collision detection, clamp
 */

export function randomFloat(min, max) {
    return min + Math.random() * (max - min);
}

export function randomInt(min, max) {
    return Math.floor(randomFloat(min, max + 1));
}

export function clamp(value, min, max) {
    return Math.max(min, Math.min(max, value));
}

export function lerp(a, b, t) {
    return a + (b - a) * t;
}

/* Vector operations (using plain objects {x, y}) */
export function vecLength(v) {
    return Math.sqrt(v.x * v.x + v.y * v.y);
}

export function vecDistance(a, b) {
    return Math.sqrt((a.x - b.x) ** 2 + (a.y - b.y) ** 2);
}

export function vecNormalize(v) {
    const len = vecLength(v);
    if (len < 0.0001) return { x: 0, y: 0 };
    return { x: v.x / len, y: v.y / len };
}

export function vecFromAngle(angle) {
    return { x: Math.cos(angle), y: Math.sin(angle) };
}

/* Check if two circles overlap */
export function circlesOverlap(x1, y1, r1, x2, y2, r2) {
    const dx = x1 - x2, dy = y1 - y2;
    return (dx * dx + dy * dy) < (r1 + r2) * (r1 + r2);
}

/* Point in rectangle */
export function pointInRect(px, py, rx, ry, rw, rh) {
    return px >= rx && px <= rx + rw && py >= ry && py <= ry + rh;
}

/* Get a random edge position around a camera view */
export function getRandomEdgePos(camX, camY, viewW, viewH, margin, worldW, worldH) {
    const edge = randomInt(0, 3);
    let x, y;
    const vl = camX - viewW / 2, vr = camX + viewW / 2;
    const vt = camY - viewH / 2, vb = camY + viewH / 2;
    switch (edge) {
        case 0: x = randomFloat(vl - margin, vr + margin); y = vt - margin; break;
        case 1: x = randomFloat(vl - margin, vr + margin); y = vb + margin; break;
        case 2: x = vl - margin; y = randomFloat(vt - margin, vb + margin); break;
        default: x = vr + margin; y = randomFloat(vt - margin, vb + margin); break;
    }
    return { x: clamp(x, 0, worldW), y: clamp(y, 0, worldH) };
}
