/**
 * drop.js - Drop / loot items (Web version)
 */
export const MAX_DROPS = 350;

const APPEARANCE = {
    exp:        { color:'#64ff96', label:'EXP' },
    health:     { color:'#ff3c3c', label:'+HP' },
    damage:     { color:'#ff961e', label:'DMG+' },
    firerate:   { color:'#ffdc1e', label:'FR+' },
    speed:      { color:'#50c8ff', label:'SPD+' },
    shield:     { color:'#78b4ff', label:'SHIELD' },
    aoe:        { color:'#ff781e', label:'AOE' },
    slow:       { color:'#3c8cff', label:'SLOW' },
    poison:     { color:'#50ff50', label:'PSN' },
    multishot:  { color:'#ffb432', label:'MULTI' },
    weapon:     { color:'#ff32ff', label:'WPN' },
    magnet:     { color:'#c8c8ff', label:'MAGNET' }
};

export function createDropPool() {
    return Array.from({length: MAX_DROPS}, () => ({
        active:false, type:'exp', x:0, y:0, radius:10, value:0,
        lifetime:0, bob:0, color:'#fff', label:'?'
    }));
}

export function spawnDrop(pool, x, y, type, value) {
    const app = APPEARANCE[type] || APPEARANCE.exp;
    for (const d of pool) {
        if (d.active) continue;
        d.active = true; d.type = type; d.x = x; d.y = y; d.value = value;
        d.lifetime = 20; d.bob = 0; d.radius = 10;
        d.color = app.color; d.label = app.label;
        return;
    }
}

export function updateDrops(pool, px, py, dt) {
    for (const d of pool) {
        if (!d.active) continue;
        d.lifetime -= dt;
        if (d.lifetime <= 0) { d.active = false; continue; }
        d.bob += dt * 2.5;
        const dx = px - d.x, dy = py - d.y;
        const dist = Math.sqrt(dx*dx+dy*dy);
        if (dist < 80 && dist > 0.5) {
            const spd = 300 * (1 - dist/80) + 60;
            d.x += dx/dist * spd * dt;
            d.y += dy/dist * spd * dt;
        }
    }
}
