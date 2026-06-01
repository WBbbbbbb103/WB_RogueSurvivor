/**
 * player.js - Player, weapons, buffs (Web version)
 */
import { clamp, vecNormalize, circlesOverlap } from './utils.js';

export const PLAYER_SIZE = 20;
export const PLAYER_HALF = PLAYER_SIZE / 2;
export const SPRINT_MAX = 100;
export const MAX_BUFFS = 8;
export const MAX_BULLET_COUNT = 32;

/* Weapon presets */
export const WEAPONS = {
    RIFLE:   { name:'Rifle',   damage:20, fireRate:6,  bulletSpeed:600, bulletCount:1, spread:0.15, pierce:0, critChance:0.05, critMult:2.0 },
    SHOTGUN: { name:'Shotgun', damage:14, fireRate:3,  bulletSpeed:400, bulletCount:5, spread:0.35, pierce:0, critChance:0.05, critMult:2.0 },
    SMG:     { name:'SMG',     damage:10, fireRate:14, bulletSpeed:550, bulletCount:1, spread:0.20, pierce:0, critChance:0.03, critMult:1.5 },
    SNIPER:  { name:'Sniper',  damage:80, fireRate:1.5,bulletSpeed:1000,bulletCount:1, spread:0,    pierce:3, critChance:0.20, critMult:3.0 }
};

export function createPlayer() {
    return {
        x: 1600, y: 1600,
        hp: 100, maxHp: 100,
        moveSpeed: 180, sprintSpeed: 280,
        exp: 0, level: 1, expToNext: 100,
        kills: 0, score: 0,
        invTimer: 0, stamina: SPRINT_MAX,
        sprinting: false, shield: false
    };
}

export function createWeapon(type) {
    const w = WEAPONS[type] || WEAPONS.RIFLE;
    return {
        type, ...w,
        fireTimer: 0,
        hasAOE: false, aoeRadius: 80, aoeRatio: 0.4,
        hasSlow: false, slowRatio: 0.4, slowDur: 2,
        hasPoison: false, poisonDps: 0, poisonDur: 4
    };
}

export function createBuffPool() {
    return Array.from({length: MAX_BUFFS}, () => ({ active:false, type:'', time:0, value:0 }));
}

export function addBuff(buffs, type, value, duration) {
    for (const b of buffs) {
        if (b.active && b.type === type) { b.time = duration; b.value = value; return; }
    }
    for (const b of buffs) {
        if (!b.active) { b.active = true; b.type = type; b.time = duration; b.value = value; return; }
    }
}

export function hasBuff(buffs, type) {
    return buffs.some(b => b.active && b.type === type);
}

export function updateBuffs(buffs, player, weapon, dt) {
    for (const b of buffs) {
        if (!b.active) continue;
        if (b.type === 'shield') {
            player.shield = true;
            if (!player.shield) b.active = false;
        } else {
            b.time -= dt;
            if (b.time <= 0) b.active = false;
        }
    }
}

export function updatePlayer(player, weapon, buffs, dt, keys, worldW, worldH) {
    /* Sprint stamina */
    if (player.sprinting && player.stamina > 0) {
        player.stamina -= 50 * dt;
        if (player.stamina <= 0) { player.stamina = 0; player.sprinting = false; }
    } else {
        player.stamina = Math.min(SPRINT_MAX, player.stamina + 30 * dt);
    }

    /* Movement */
    let mx = 0, my = 0;
    if (keys['KeyW'] || keys['ArrowUp']) my -= 1;
    if (keys['KeyS'] || keys['ArrowDown']) my += 1;
    if (keys['KeyA'] || keys['ArrowLeft']) mx -= 1;
    if (keys['KeyD'] || keys['ArrowRight']) mx += 1;

    const dir = vecNormalize({x: mx, y: my});
    player.sprinting = keys['ShiftLeft'] && player.stamina > 20 && (mx !== 0 || my !== 0);

    const speed = player.sprinting ? player.sprintSpeed : player.moveSpeed;
    /* Speed buff */
    let effSpeed = speed;
    for (const b of buffs) {
        if (b.active && b.type === 'speed') effSpeed = speed * (1 + b.value);
    }
    player.x = clamp(player.x + dir.x * effSpeed * dt, PLAYER_HALF, worldW - PLAYER_HALF);
    player.y = clamp(player.y + dir.y * effSpeed * dt, PLAYER_HALF, worldH - PLAYER_HALF);

    if (player.invTimer > 0) player.invTimer -= dt;
    if (weapon.fireTimer > 0) weapon.fireTimer -= dt;

    updateBuffs(buffs, player, weapon, dt);
}

export function takeDamage(player, damage) {
    if (player.invTimer > 0) return;
    if (player.shield) { player.shield = false; player.invTimer = 1; return; }
    player.hp = Math.max(0, player.hp - damage);
    player.invTimer = 1;
}

export function addExp(player, exp) {
    player.exp += exp;
    player.score += exp;
    return player.exp >= player.expToNext;
}

export function levelUp(player) {
    player.level++;
    player.exp -= player.expToNext;
    player.expToNext = 50 + player.level * 50;
}

export function switchWeapon(weapon, newType) {
    const saved = {
        fireTimer: weapon.fireTimer,
        hasAOE: weapon.hasAOE, aoeRadius: weapon.aoeRadius, aoeRatio: weapon.aoeRatio,
        hasSlow: weapon.hasSlow, slowRatio: weapon.slowRatio, slowDur: weapon.slowDur,
        hasPoison: weapon.hasPoison, poisonDps: weapon.poisonDps, poisonDur: weapon.poisonDur
    };
    Object.assign(weapon, createWeapon(newType));
    Object.assign(weapon, saved);
}

export function getBuffName(type) {
    const m = {damage:'DMG Up',firerate:'FR Up',speed:'SPD Up',shield:'Shield',magnet:'Magnet'};
    return m[type] || '';
}
