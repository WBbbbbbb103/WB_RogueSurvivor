/**
 * enemy.js - Enemy spawning, AI, poison/slow, exp orbs (Web version)
 */
import { randomFloat, randomInt, clamp, circlesOverlap, getRandomEdgePos } from './utils.js';
import { PLAYER_HALF, takeDamage } from './player.js';

export const MAX_ENEMIES = 300;
export const MAX_EXP_ORBS = 400;

const PRESETS = {
    normal: { hp:40,  speed:80,  damage:10, exp:12, size:18, scale:1.0,  color:'#64a03c', name:'Zombie' },
    fast:   { hp:25,  speed:140, damage:8,  exp:8,  size:14, scale:0.8,  color:'#b4d232', name:'Runner' },
    tank:   { hp:120, speed:45,  damage:18, exp:30, size:28, scale:1.35, color:'#a03232', name:'Tank' },
    elite:  { hp:240, speed:95,  damage:28, exp:60, size:34, scale:1.55, color:'#b43cc8', name:'Elite' },
    boss:   { hp:600, speed:50,  damage:45, exp:180,size:60, scale:2.5,  color:'#dc1e1e', name:'BOSS' }
};

export function createEnemyPool() {
    return Array.from({length: MAX_ENEMIES}, () => ({
        active: false,
        x:0, y:0, hp:0, maxHp:0, speed:0, damage:0, expValue:0,
        type:'', size:0, scale:1, color:'', isBoss:false,
        flashTimer:0, slowTimer:0, slowRatio:1,
        poisonTimer:0, poisonDps:0, poisoned:false
    }));
}

export function createExpOrbPool() {
    return Array.from({length: MAX_EXP_ORBS}, () => ({
        active:false, x:0, y:0, expValue:0, tier:'small',
        lifetime:0, bob:0, radius:5, color:'#5090ff'
    }));
}

function rollType(diff) {
    const r = randomInt(1, 100);
    if (diff < 5) {
        if (r <= 70) return 'normal'; else if (r <= 90) return 'fast'; else return 'tank';
    } else if (diff < 12) {
        if (r <= 55) return 'normal'; else if (r <= 80) return 'fast'; else if (r <= 95) return 'tank'; else return 'elite';
    } else if (diff < 20) {
        if (r <= 40) return 'normal'; else if (r <= 65) return 'fast'; else if (r <= 90) return 'tank'; else return 'elite';
    } else {
        if (r <= 30) return 'normal'; else if (r <= 55) return 'fast'; else if (r <= 80) return 'tank'; else return 'elite';
    }
}

function diffMult(diff) {
    if (diff <= 10) return { hp: 1+0.13*diff, dmg: 1+0.08*diff, spd: 1+0.025*diff };
    if (diff <= 20) return { hp: 2.3+0.07*(diff-10), dmg: 1.8+0.05*(diff-10), spd: 1.25+0.018*(diff-10) };
    return { hp: 3.0+0.035*(diff-20), dmg: 2.3+0.035*(diff-20), spd: 1.43+0.012*(diff-20) };
}

export function spawnEnemy(pool, camX, camY, viewW, viewH, diff, worldW, worldH) {
    const type = rollType(diff);
    const p = PRESETS[type];
    const dm = diffMult(diff);
    for (const e of pool) {
        if (e.active) continue;
        e.active = true; e.type = type; e.isBoss = false;
        e.hp = p.hp * dm.hp; e.maxHp = e.hp;
        e.speed = p.speed * dm.spd; e.damage = p.damage * dm.dmg;
        e.expValue = Math.floor(p.exp + e.maxHp * 0.08 + e.damage * 0.5);
        e.size = p.size; e.scale = p.scale; e.color = p.color;
        e.flashTimer = 0; e.slowTimer = 0; e.slowRatio = 1;
        e.poisonTimer = 0; e.poisonDps = 0; e.poisoned = false;
        const pos = getRandomEdgePos(camX, camY, viewW, viewH, 100, worldW, worldH);
        e.x = pos.x; e.y = pos.y;
        return;
    }
}

export function spawnBoss(pool, camX, camY, viewW, viewH, bossLvl, worldW, worldH) {
    const p = PRESETS.boss;
    const scale = 1 + (bossLvl - 1) * 0.5;
    for (const e of pool) {
        if (e.active) continue;
        e.active = true; e.type = 'boss'; e.isBoss = true;
        e.hp = p.hp * scale; e.maxHp = e.hp;
        e.speed = p.speed * (1 + (bossLvl-1)*0.08);
        e.damage = p.damage * (1 + (bossLvl-1)*0.3);
        e.expValue = p.exp + bossLvl * 60;
        e.size = p.size + (bossLvl-1)*4; e.scale = p.scale + (bossLvl-1)*0.15;
        e.color = '#dc1e1e'; e.flashTimer = 0; e.slowTimer = 0; e.slowRatio = 1;
        e.poisonTimer = 0; e.poisonDps = 0; e.poisoned = false;
        const pos = getRandomEdgePos(camX, camY, viewW, viewH, 150, worldW, worldH);
        e.x = pos.x; e.y = pos.y;
        return;
    }
}

export function updateEnemies(pool, player, dt) {
    for (const e of pool) {
        if (!e.active) continue;

        /* Poison DOT */
        if (e.poisoned && e.poisonTimer > 0) {
            e.hp -= e.poisonDps * dt;
            e.poisonTimer -= dt;
            if (e.poisonTimer <= 0) { e.poisoned = false; e.poisonDps = 0; }
        }

        if (e.slowTimer > 0) e.slowTimer -= dt;
        if (e.flashTimer > 0) e.flashTimer -= dt;

        /* Move toward player */
        const dx = player.x - e.x, dy = player.y - e.y;
        const dist = Math.sqrt(dx*dx+dy*dy);
        let speed = e.speed;
        if (e.slowTimer > 0) speed *= e.slowRatio;
        if (dist > 0.5) {
            const nx = dx/dist, ny = dy/dist;
            e.x += nx * speed * dt;
            e.y += ny * speed * dt;
        }

        /* Player collision */
        if (circlesOverlap(e.x, e.y, e.size, player.x, player.y, PLAYER_HALF)) {
            takeDamage(player, e.damage);
            const cd = e.size + PLAYER_HALF;
            if (dist < cd && dist > 0.1) {
                const nx = dx/dist, ny = dy/dist;
                e.x -= nx * (cd - dist); e.y -= ny * (cd - dist);
            }
        }
    }
}

export function damageEnemy(e, dmg) {
    if (!e.active) return false;
    e.hp -= dmg;
    e.flashTimer = 0.1;
    if (e.hp <= 0) { e.active = false; return true; }
    return false;
}

export function slowEnemy(e, ratio, dur) {
    if (!e.active) return;
    e.slowTimer = dur; e.slowRatio = ratio;
}

export function poisonEnemy(e, dps, dur) {
    if (!e.active) return;
    if (e.isBoss) { dps *= 0.4; dur *= 0.4; }
    if (e.poisoned) {
        if (dps > e.poisonDps) e.poisonDps = dps;
        if (dur > e.poisonTimer) e.poisonTimer = dur;
    } else {
        e.poisoned = true; e.poisonDps = dps; e.poisonTimer = dur;
    }
}

export function getActiveBoss(pool) {
    return pool.find(e => e.active && e.isBoss) || null;
}

export function countActive(pool) {
    return pool.filter(e => e.active).length;
}

/* Exp orbs */
function orbTier(exp) {
    if (exp < 15) return 'small';
    if (exp < 35) return 'medium';
    if (exp < 80) return 'large';
    return 'huge';
}

export function spawnExpOrb(pool, x, y, expValue) {
    const tier = orbTier(expValue);
    for (const o of pool) {
        if (o.active) continue;
        o.active = true; o.x = x; o.y = y; o.expValue = expValue;
        o.tier = tier; o.lifetime = 35; o.bob = 0;
        switch (tier) {
            case 'small':  o.radius = 5+Math.random()*2; o.color = '#5090ff'; break;
            case 'medium': o.radius = 8+Math.random()*2; o.color = '#3cdcb4'; break;
            case 'large':  o.radius = 12+Math.random()*3; o.color = '#b450ff'; break;
            case 'huge':   o.radius = 18+Math.random()*6; o.color = '#ffc828'; break;
        }
        return;
    }
}

export function updateExpOrbs(pool, px, py, dt) {
    for (const o of pool) {
        if (!o.active) continue;
        o.lifetime -= dt;
        if (o.lifetime <= 0) { o.active = false; continue; }
        o.bob += dt * 3;
        const dx = px - o.x, dy = py - o.y;
        const dist = Math.sqrt(dx*dx+dy*dy);
        const range = 80 + o.radius * 3;
        if (dist < range && dist > 0.5) {
            const spd = 350 * (1 - dist/range) + 70;
            o.x += dx/dist * spd * dt;
            o.y += dy/dist * spd * dt;
        }
    }
}
