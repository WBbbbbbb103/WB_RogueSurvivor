/**
 * bullet.js - Bullets with AOE, slow, poison (Web version)
 */
import { randomFloat, vecNormalize } from './utils.js';

export const MAX_BULLETS = 600;

export function createBulletPool() {
    return Array.from({length: MAX_BULLETS}, () => ({
        active:false, x:0, y:0, vx:0, vy:0,
        damage:0, pierce:0, radius:2.5, crit:false,
        hasAOE:false, aoeRadius:0, aoeRatio:0,
        hasSlow:false, slowRatio:0, slowDur:0,
        hasPoison:false, poisonDps:0, poisonDur:0
    }));
}

export function fireBullets(pool, px, py, dx, dy, weapon) {
    const dir = vecNormalize({x: dx, y: dy});
    if (dir.x === 0 && dir.y === 0) dir.x = 1;

    let bc = Math.min(weapon.bulletCount, 32);
    let spread = weapon.spread;
    if (bc > 5) spread *= 0.5 + bc * 0.05;

    for (let b = 0; b < bc; b++) {
        let angleOff = 0;
        if (bc > 1) {
            const half = spread * (bc - 1) * 0.5;
            angleOff = -half + spread * b;
        }
        const baseAngle = Math.atan2(dir.y, dir.x);
        const a = baseAngle + angleOff;
        const bdx = Math.cos(a), bdy = Math.sin(a);

        /* Find free slot */
        for (const blt of pool) {
            if (blt.active) continue;
            const crit = Math.random() < weapon.critChance;
            const dmg = crit ? weapon.damage * weapon.critMult : weapon.damage;
            const effDmg = dmg; /* buff modifier applied at fire time */

            blt.active = true;
            blt.x = px; blt.y = py;
            blt.vx = bdx * weapon.bulletSpeed;
            blt.vy = bdy * weapon.bulletSpeed;
            blt.damage = effDmg;
            blt.pierce = weapon.pierce;
            blt.radius = crit ? 3.5 : 2.5;
            blt.crit = crit;
            blt.hasAOE = weapon.hasAOE;
            blt.aoeRadius = weapon.aoeRadius;
            blt.aoeRatio = weapon.aoeRatio;
            blt.hasSlow = weapon.hasSlow;
            blt.slowRatio = weapon.slowRatio;
            blt.slowDur = weapon.slowDur;
            blt.hasPoison = weapon.hasPoison;
            blt.poisonDps = weapon.poisonDps;
            blt.poisonDur = weapon.poisonDur;
            break;
        }
    }
}

export function updateBullets(pool, dt, worldW, worldH) {
    for (const b of pool) {
        if (!b.active) continue;
        b.x += b.vx * dt; b.y += b.vy * dt;
        if (b.x < -50 || b.x > worldW+50 || b.y < -50 || b.y > worldH+50) b.active = false;
    }
}
