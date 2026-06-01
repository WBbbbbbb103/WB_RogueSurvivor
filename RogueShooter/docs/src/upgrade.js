/**
 * upgrade.js - Level-up upgrade system (Web version)
 */
import { randomInt } from './utils.js';

const UPGRADES = [
    { type:'damage',         name:'Damage Up',       descFn: v=>`Weapon damage +${Math.round(v*100)}%`, value:0.25, rarity:'common' },
    { type:'fireRate',       name:'Fire Rate Up',    descFn: v=>`Fire rate +${Math.round(v*100)}%`, value:0.15, rarity:'uncommon' },
    { type:'bulletCount',    name:'Multi Shot',      descFn: v=>`+${v} bullet(s) per shot`, value:1, rarity:'rare' },
    { type:'bulletSpeed',    name:'Bullet Speed Up', descFn: v=>`Bullet speed +${Math.round(v*100)}%`, value:0.20, rarity:'rare' },
    { type:'pierce',         name:'Piercing Rounds', descFn: v=>`+${v} pierce`, value:1, rarity:'rare' },
    { type:'maxHp',          name:'Vitality Up',     descFn: v=>`Max HP +${Math.round(v)}`, value:25, rarity:'common' },
    { type:'heal',           name:'Med Kit',         descFn: v=>`Heal ${Math.round(v*100)}% HP`, value:0.30, rarity:'common' },
    { type:'moveSpeed',      name:'Speed Up',        descFn: v=>`Move speed +${Math.round(v*100)}%`, value:0.10, rarity:'uncommon' },
    { type:'critChance',     name:'Critical Eye',    descFn: v=>`Crit chance +${Math.round(v*100)}%`, value:0.05, rarity:'uncommon' },
    { type:'critMult',       name:'Deadly Strike',   descFn: v=>`Crit damage +${Math.round(v*100)}%`, value:0.25, rarity:'rare' },
    { type:'aoeRadius',      name:'Blast Radius',    descFn: v=>`AOE radius +${Math.round(v*100)}%`, value:0.20, rarity:'rare' },
    { type:'slowDuration',   name:'Cryo Rounds',     descFn: v=>`Slow duration +${Math.round(v*100)}%`, value:0.25, rarity:'rare' },
    { type:'poisonDuration', name:'Toxic Duration',  descFn: v=>`Poison duration +${Math.round(v*100)}%`, value:0.25, rarity:'rare' },
    { type:'poisonDps',      name:'Virulent Poison', descFn: v=>`Poison DPS +${Math.round(v*100)}%`, value:0.20, rarity:'rare' },
];

export function generateUpgrades(count, weapon) {
    const available = UPGRADES.filter(u => {
        if (u.type === 'aoeRadius' && !weapon.hasAOE) return false;
        if (u.type === 'slowDuration' && !weapon.hasSlow) return false;
        if ((u.type === 'poisonDuration' || u.type === 'poisonDps') && !weapon.hasPoison) return false;
        return true;
    });

    const chosen = [];
    const used = new Set();
    for (let i = 0; i < count && used.size < available.length; i++) {
        let idx, attempts = 0;
        do { idx = randomInt(0, available.length - 1); attempts++; }
        while (used.has(idx) && attempts < 100);
        used.add(idx);
        const u = available[idx];
        chosen.push({ ...u, description: u.descFn(u.value) });
    }
    return chosen;
}

export function applyUpgrade(player, weapon, upgrade) {
    switch (upgrade.type) {
        case 'damage': weapon.damage *= (1+upgrade.value); break;
        case 'fireRate': weapon.fireRate *= (1+upgrade.value); break;
        case 'bulletCount': weapon.bulletCount = Math.min(weapon.bulletCount + upgrade.value, 32); break;
        case 'bulletSpeed': weapon.bulletSpeed *= (1+upgrade.value); break;
        case 'pierce': weapon.pierce += upgrade.value; break;
        case 'maxHp': player.maxHp += upgrade.value; player.hp += upgrade.value;
                      if (player.hp > player.maxHp) player.hp = player.maxHp; break;
        case 'heal': player.hp = Math.min(player.maxHp, player.hp + player.maxHp * upgrade.value); break;
        case 'moveSpeed': player.moveSpeed *= (1+upgrade.value); player.sprintSpeed *= (1+upgrade.value); break;
        case 'critChance': weapon.critChance = Math.min(0.75, weapon.critChance + upgrade.value); break;
        case 'critMult': weapon.critMult *= (1+upgrade.value); break;
        case 'aoeRadius': weapon.aoeRadius *= (1+upgrade.value); break;
        case 'slowDuration': weapon.slowDur *= (1+upgrade.value); break;
        case 'poisonDuration': weapon.poisonDur *= (1+upgrade.value); break;
        case 'poisonDps': weapon.poisonDps *= (1+upgrade.value); break;
    }
}
