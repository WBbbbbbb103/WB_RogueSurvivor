/**
 * ui.js - All rendering: HUD, menus, boss bar, game objects (Web version)
 */
import { PLAYER_SIZE } from './player.js';
import { MAX_BULLET_COUNT } from './player.js';

export function drawBackground(ctx, camX, camY, vw, vh, worldW, worldH) {
    ctx.fillStyle = '#191e19';
    ctx.fillRect(0, 0, worldW, worldH);

    const gs = 64;
    const sx = Math.floor((camX - vw/2) / gs) * gs;
    const sy = Math.floor((camY - vh/2) / gs) * gs;
    const ex = camX + vw/2 + gs;
    const ey = camY + vh/2 + gs;

    ctx.strokeStyle = '#232a23';
    ctx.lineWidth = 1;
    for (let x = Math.max(0, sx); x <= Math.min(worldW, ex); x += gs) {
        ctx.beginPath(); ctx.moveTo(x, Math.max(0, sy)); ctx.lineTo(x, Math.min(worldH, ey)); ctx.stroke();
    }
    for (let y = Math.max(0, sy); y <= Math.min(worldH, ey); y += gs) {
        ctx.beginPath(); ctx.moveTo(Math.max(0, sx), y); ctx.lineTo(Math.min(worldW, ex), y); ctx.stroke();
    }
    /* World border */
    ctx.strokeStyle = '#641e1e'; ctx.lineWidth = 2;
    ctx.strokeRect(0, 0, worldW, worldH);
}

export function drawPlayer(ctx, player) {
    const {x, y, invTimer, sprinting, shield} = player;
    if (invTimer > 0 && Math.floor(invTimer * 10) % 2 === 0) return;

    if (shield) {
        ctx.beginPath(); ctx.arc(x, y, PLAYER_SIZE * 1.2, 0, Math.PI*2);
        ctx.fillStyle = 'rgba(100,200,255,0.3)'; ctx.fill();
    }

    /* Body */
    ctx.fillStyle = '#3c78dc';
    ctx.fillRect(x - 8, y - 8, 16, 16);
    /* Head */
    ctx.fillStyle = '#50a0ff';
    ctx.fillRect(x - 5, y - 14, 10, 8);
    /* Eyes */
    ctx.fillStyle = '#fff';
    ctx.fillRect(x - 3, y - 12, 2, 2);
    ctx.fillRect(x + 1, y - 12, 2, 2);
    /* Gun */
    ctx.fillStyle = '#b4b4b4';
    ctx.fillRect(x + 8, y - 3, 8, 4);
    /* Sprint trail */
    if (sprinting) {
        ctx.fillStyle = 'rgba(60,120,220,0.4)';
        ctx.fillRect(x - 12, y - 6, 8, 12);
    }
}

export function drawEnemies(ctx, pool) {
    for (const e of pool) {
        if (!e.active) continue;
        let color = e.color;
        if (e.flashTimer > 0) color = '#ffffff';
        if (e.poisoned) color = '#80ff80';
        if (e.slowTimer > 0) color = '#6060cc';

        ctx.fillStyle = color;
        const bw = 12 * e.scale, bh = 12 * e.scale, hs = 8 * e.scale;
        const x = e.x, y = e.y;

        if (e.isBoss) {
            const bwb = 24 * e.scale, bhb = 24 * e.scale;
            ctx.fillRect(x - bwb/2, y - bhb/2, bwb, bhb);
            ctx.fillStyle = '#ffd700';
            ctx.fillRect(x - bwb/2, y - bhb/2 - 6*e.scale, bwb, 6*e.scale);
            ctx.fillStyle = '#ff0000';
            const es = 4*e.scale;
            ctx.fillRect(x - 6*e.scale, y - bhb/2 + 4*e.scale, es, es);
            ctx.fillRect(x + 2*e.scale, y - bhb/2 + 4*e.scale, es, es);
        } else {
            ctx.fillStyle = color;
            ctx.fillRect(x - bw/2, y - bh/2, bw, bh);
            ctx.fillRect(x - hs/2, y - bh/2 - hs, hs, hs);
            ctx.fillStyle = '#ff0000';
            const es = Math.max(1, 2*e.scale);
            ctx.fillRect(x - 2*e.scale - es/2, y - bh/2 - hs + 2*e.scale, es, es);
            ctx.fillRect(x + 2*e.scale - es/2, y - bh/2 - hs + 2*e.scale, es, es);
        }

        /* HP bar for tank/elite/boss */
        if (e.type === 'tank' || e.type === 'elite' || e.isBoss) {
            const ratio = e.hp / e.maxHp;
            const barW = bw * 1.2, barH = e.isBoss ? 5 : 3;
            const barY = y - bh/2 - hs - (e.isBoss?14:10);
            ctx.fillStyle = '#444';
            ctx.fillRect(x - barW/2, barY, barW, barH);
            ctx.fillStyle = ratio > 0.5 ? '#ff0000' : ratio > 0.25 ? '#ff8800' : '#880000';
            ctx.fillRect(x - barW/2, barY, barW * ratio, barH);
        }
    }
}

export function drawBullets(ctx, pool) {
    for (const b of pool) {
        if (!b.active) continue;
        let color = '#ffff00';
        if (b.crit) color = '#ffcc00';
        else if (b.hasPoison) color = '#50ff50';
        else if (b.hasAOE) color = '#ff9600';
        else if (b.hasSlow) color = '#5096ff';

        ctx.beginPath(); ctx.arc(b.x, b.y, b.radius+1, 0, Math.PI*2);
        ctx.fillStyle = color + '66'; ctx.fill();
        ctx.beginPath(); ctx.arc(b.x, b.y, Math.max(1, b.radius-1), 0, Math.PI*2);
        ctx.fillStyle = color; ctx.fill();
    }
}

export function drawExpOrbs(ctx, pool) {
    for (const o of pool) {
        if (!o.active) continue;
        const alpha = o.lifetime > 5 ? 1 : o.lifetime/5;
        const y = o.y + Math.sin(o.bob) * 3;
        ctx.beginPath(); ctx.arc(o.x, y, o.radius+3, 0, Math.PI*2);
        ctx.globalAlpha = 0.3 * alpha; ctx.fillStyle = o.color; ctx.fill();
        ctx.beginPath(); ctx.arc(o.x, y, o.radius, 0, Math.PI*2);
        ctx.globalAlpha = 0.85 * alpha; ctx.fillStyle = o.color; ctx.fill();
        ctx.beginPath(); ctx.arc(o.x, y, Math.min(o.radius/5, 3), 0, Math.PI*2);
        ctx.globalAlpha = alpha; ctx.fillStyle = '#fff'; ctx.fill();
        ctx.globalAlpha = 1;
    }
}

export function drawDrops(ctx, pool) {
    for (const d of pool) {
        if (!d.active) continue;
        const alpha = d.lifetime > 5 ? 1 : d.lifetime/5;
        const y = d.y + Math.sin(d.bob)*4;
        ctx.beginPath(); ctx.arc(d.x, y, d.radius+3, 0, Math.PI*2);
        ctx.globalAlpha = 0.25*alpha; ctx.fillStyle = d.color; ctx.fill();
        ctx.beginPath(); ctx.arc(d.x, y, d.radius, 0, Math.PI*2);
        ctx.globalAlpha = 0.85*alpha; ctx.fillStyle = d.color; ctx.fill();
        ctx.beginPath(); ctx.arc(d.x, y, 3, 0, Math.PI*2);
        ctx.globalAlpha = alpha; ctx.fillStyle = '#fff'; ctx.fill();
        ctx.globalAlpha = 1;
        ctx.fillStyle = '#fff';
        ctx.font = '10px monospace';
        ctx.textAlign = 'center';
        ctx.fillText(d.label, d.x, y - d.radius - 14);
        ctx.textAlign = 'start';
    }
}

export function drawHUD(ctx, game, w, h) {
    const {player, weapon} = game;
    const m = 10, pw = 240;
    ctx.font = 'bold 13px monospace'; ctx.textAlign = 'start';

    /* HP */
    const hpR = player.hp/player.maxHp;
    ctx.fillStyle = '#3c3c3c'; ctx.fillRect(m, m, pw, 18);
    ctx.fillStyle = hpR > 0.5 ? '#00aa00' : hpR > 0.25 ? '#cccc00' : '#cc0000';
    ctx.fillRect(m, m, pw*hpR, 18);
    ctx.strokeStyle = '#969696'; ctx.strokeRect(m, m, pw, 18);
    ctx.fillStyle = '#fff'; ctx.fillText(`HP: ${Math.floor(player.hp)} / ${Math.floor(player.maxHp)}`, m+4, m+13);

    /* EXP */
    const ey = m+22;
    const eR = player.exp/player.expToNext;
    ctx.fillStyle = '#282850'; ctx.fillRect(m, ey, pw, 12);
    ctx.fillStyle = '#64b4ff'; ctx.fillRect(m, ey, pw*eR, 12);
    ctx.strokeStyle = '#7878b4'; ctx.strokeRect(m, ey, pw, 12);
    ctx.fillStyle = '#fff'; ctx.font = '10px monospace';
    ctx.fillText(`EXP: ${player.exp} / ${player.expToNext}`, m+4, ey+9);
    ctx.fillStyle = '#ffd700'; ctx.font = 'bold 16px monospace';
    ctx.fillText(`Lv.${player.level}`, m, ey+28);
    if (player.shield) { ctx.fillStyle = '#64c8ff'; ctx.font='11px monospace'; ctx.fillText('SHIELD', m, ey+44); }

    /* Right panel */
    const rx = w - m - pw;
    ctx.fillStyle = '#323232'; ctx.fillRect(rx, m, pw, 10);
    const sR = player.stamina/100;
    ctx.fillStyle = sR>0.3 ? '#64c8ff' : '#c86464';
    ctx.fillRect(rx, m, pw*sR, 10);
    ctx.strokeStyle = '#787878'; ctx.strokeRect(rx, m, pw, 10);
    ctx.fillStyle = '#fff'; ctx.font = '8px monospace'; ctx.fillText('Stamina', rx+2, m+8);

    ctx.font = '14px monospace';
    ctx.fillStyle = '#fff';
    ctx.fillText(`Score: ${player.score}`, rx, m+24);
    ctx.fillText(`Kills: ${player.kills}`, rx, m+42);
    const min = Math.floor(game.time/60), sec = Math.floor(game.time%60);
    ctx.fillText(`Time: ${String(min).padStart(2,'0')}:${String(sec).padStart(2,'0')}`, rx, m+60);
    ctx.fillStyle = '#ffd700';
    ctx.fillText(`Mode: ${game.mode==='endless'?'Endless':'Stage'}`, rx, m+78);
    if (game.mode === 'stage') {
        ctx.fillStyle = '#ffc864';
        if (game.bossStage) ctx.fillText(`Stage ${game.stage} - BOSS`, rx, m+96);
        else ctx.fillText(`Stage ${game.stage}: ${game.stageKills}/${game.stageGoal}`, rx, m+96);
    }
    ctx.fillStyle = '#ffd700'; ctx.font = '13px monospace';
    ctx.fillText(`Best: ${game.highScore}`, rx, m+114);

    /* Weapon info */
    const wy = h - 120;
    ctx.fillStyle = '#14141e'; ctx.fillRect(m-2, wy-2, pw+4, 110);
    ctx.strokeStyle = '#646464'; ctx.strokeRect(m-2, wy-2, pw+4, 110);
    ctx.fillStyle = '#c8c8c8'; ctx.font = '13px monospace';
    ctx.fillText(`Weapon: ${weapon.name || 'Rifle'}`, m+4, wy+14);
    ctx.font = '11px monospace'; ctx.fillStyle = '#b4b4b4';
    ctx.fillText(`DMG:${weapon.damage.toFixed(0)}  Rate:${weapon.fireRate.toFixed(1)}/s`, m+4, wy+30);
    ctx.fillText(`Bullets:${weapon.bulletCount}  Pierce:${weapon.pierce}`, m+4, wy+44);
    ctx.fillText(`Crit:${(weapon.critChance*100).toFixed(0)}%  x${weapon.critMult.toFixed(1)}`, m+4, wy+58);
    ctx.fillText(`AOE:${weapon.hasAOE?'ON':'--'}  Slow:${weapon.hasSlow?'ON':'--'}  PSN:${weapon.hasPoison?'ON':'--'}`, m+4, wy+72);
    ctx.fillText(`Cap:${MAX_BULLET_COUNT}`, m+4, wy+86);

    /* Active buffs */
    let bi = 0;
    ctx.font = '13px monospace';
    for (const b of game.buffs) {
        if (!b.active || b.type === 'shield') continue;
        ctx.fillStyle = '#ffc864';
        ctx.fillText(`${b.type.toUpperCase()} ${b.time.toFixed(1)}s`, w/2-80, h-40+bi*14);
        bi++;
    }
}

export function drawBossBar(ctx, boss, w) {
    if (!boss) return;
    const bw = 400, bh = 14, bx = w/2 - bw/2, by = 5;
    ctx.fillStyle = '#1e1e1e'; ctx.fillRect(bx, by, bw, bh);
    const r = boss.hp/boss.maxHp;
    ctx.fillStyle = r > 0.5 ? '#880000' : r > 0.25 ? '#cc0000' : '#ff1e1e';
    ctx.fillRect(bx, by, bw*r, bh);
    ctx.strokeStyle = '#b4b4b4'; ctx.strokeRect(bx, by, bw, bh);
    ctx.fillStyle = '#fff'; ctx.font = 'bold 14px monospace'; ctx.textAlign = 'center';
    ctx.fillText(`BOSS  HP: ${Math.floor(boss.hp)} / ${Math.floor(boss.maxHp)}`, w/2, by+bh+14);
    ctx.textAlign = 'start';
}

export function drawMenu(ctx, w, h, highScore) {
    ctx.fillStyle = '#000'; ctx.fillRect(0, 0, w, h);
    ctx.textAlign = 'center';
    ctx.fillStyle = '#dc3232'; ctx.font = 'bold 60px monospace';
    ctx.fillText('ROGUE SURVIVOR', w/2, h/3-40);
    ctx.fillStyle = '#c8b464'; ctx.font = '28px monospace';
    ctx.fillText('A Roguelike Shooter', w/2, h/3+30);
    ctx.font = '18px monospace'; ctx.fillStyle = '#b4b4b4';
    const ctrls = ['WASD - Move  |  Mouse - Shoot  |  Shift - Sprint','ESC - Pause  |  R - Restart','','Press ENTER or Click to Start'];
    ctrls.forEach((t,i) => ctx.fillText(t, w/2, h/2+20+i*28));
    if (highScore > 0) { ctx.fillStyle = '#ffd700'; ctx.font = '20px monospace'; ctx.fillText(`High Score: ${highScore}`, w/2, h-60); }
    ctx.textAlign = 'start';
}

export function drawModeSelect(ctx, w, h, sel) {
    ctx.fillStyle = '#000'; ctx.fillRect(0,0,w,h);
    ctx.textAlign = 'center';
    ctx.fillStyle = '#ffd700'; ctx.font = 'bold 44px monospace';
    ctx.fillText('SELECT MODE', w/2, h/4);
    const labels = ['Endless Mode','Stage Mode'];
    const descs = ['ENDLESS - Survive as long as possible!','STAGE - Clear 20 stages to win!'];
    const by = h/2-20;
    for (let i=0;i<2;i++) {
        const y = by+i*70;
        ctx.fillStyle = i===sel ? '#3c64b4' : '#28283c';
        ctx.fillRect(w/2-150, y, 300, 50);
        ctx.strokeStyle = i===sel ? '#64b4ff' : '#505064';
        ctx.strokeRect(w/2-150, y, 300, 50);
        ctx.fillStyle = '#fff'; ctx.font = 'bold 24px monospace';
        ctx.fillText(labels[i], w/2, y+30);
        ctx.fillStyle = '#c8c8c8'; ctx.font = '14px monospace';
        ctx.fillText(descs[i], w/2, y+46);
    }
    ctx.fillStyle = '#b4b4b4'; ctx.font = '16px monospace';
    ctx.fillText('W/S or Arrows to select  |  ENTER or Click to confirm', w/2, h-60);
    ctx.textAlign = 'start';
}

export function drawPauseOverlay(ctx, w, h) {
    ctx.fillStyle = 'rgba(0,0,0,0.6)'; ctx.fillRect(0,0,w,h);
    ctx.textAlign = 'center';
    ctx.fillStyle = '#fff'; ctx.font = 'bold 48px monospace';
    ctx.fillText('GAME PAUSED', w/2, h/2-20);
    ctx.fillStyle = '#c8c8c8'; ctx.font = '20px monospace';
    ctx.fillText('Press ESC to Resume', w/2, h/2+30);
    ctx.textAlign = 'start';
}

export function drawGameOver(ctx, w, h, game) {
    ctx.fillStyle = 'rgba(40,0,0,0.8)'; ctx.fillRect(0,0,w,h);
    ctx.textAlign = 'center';
    ctx.fillStyle = '#ff0000'; ctx.font = 'bold 56px monospace';
    ctx.fillText('G A M E   O V E R', w/2, h/3-20);
    ctx.font = '20px monospace'; ctx.fillStyle = '#dcdcdc';
    const stats = [
        `Survival: ${game.time.toFixed(1)} sec`,
        `Kills: ${game.player.kills}`, `Level: ${game.player.level}`,
        `Score: ${game.player.score}`, `Best: ${game.highScore}`
    ];
    stats.forEach((s,i) => ctx.fillText(s, w/2, h/2+i*30));
    ctx.fillStyle = '#ffff96'; ctx.font = '22px monospace';
    ctx.fillText('Press R to Retry  |  ESC to Menu', w/2, h-80);
    ctx.textAlign = 'start';
}

export function drawVictory(ctx, w, h, game) {
    ctx.fillStyle = 'rgba(20,20,50,0.9)'; ctx.fillRect(0,0,w,h);
    ctx.textAlign = 'center';
    ctx.fillStyle = '#ffd700'; ctx.font = 'bold 56px monospace';
    ctx.fillText('VICTORY!', w/2, h/3-20);
    ctx.fillStyle = '#fff'; ctx.font = '24px monospace';
    ctx.fillText('You cleared all 20 stages!', w/2, h/2);
    ctx.font = '18px monospace';
    ctx.fillText(`Final Score: ${game.player.score}  Level: ${game.player.level}  Kills: ${game.player.kills}`, w/2, h/2+40);
    ctx.fillStyle = '#ffff96'; ctx.font = '20px monospace';
    ctx.fillText('Press R to Return to Menu', w/2, h-80);
    ctx.textAlign = 'start';
}

export function drawUpgradeUI(ctx, w, h, upgrades) {
    ctx.fillStyle = 'rgba(0,0,0,0.7)'; ctx.fillRect(0,0,w,h);
    ctx.textAlign = 'center';
    ctx.fillStyle = '#ffd700'; ctx.font = 'bold 30px monospace';
    ctx.fillText('LEVEL UP! Choose One', w/2, h/2-140);

    const cw = 200, ch = 150, gap = 30;
    const total = upgrades.length * cw + (upgrades.length-1)*gap;
    const sx = w/2 - total/2, cy = h/2 - ch/2;
    const rarityColors = { common:'#b4b4b4', uncommon:'#5096ff', rare:'#c864ff' };

    upgrades.forEach((u,i) => {
        const cx = sx + i*(cw+gap);
        ctx.fillStyle = '#1e1e32'; ctx.fillRect(cx, cy, cw, ch);
        const rc = rarityColors[u.rarity] || '#b4b4b4';
        ctx.strokeStyle = rc; ctx.lineWidth=2; ctx.strokeRect(cx, cy, cw, ch);

        ctx.fillStyle = rc; ctx.font = '12px monospace';
        ctx.fillText(u.rarity.toUpperCase(), cx+cw/2, cy+16);
        ctx.fillStyle = '#fff'; ctx.font = 'bold 18px monospace';
        ctx.fillText(u.name, cx+cw/2, cy+44);
        ctx.strokeStyle = '#646464'; ctx.lineWidth=1;
        ctx.beginPath(); ctx.moveTo(cx+15, cy+54); ctx.lineTo(cx+cw-15, cy+54); ctx.stroke();
        ctx.fillStyle = '#c8c8c8'; ctx.font = '14px monospace';
        ctx.fillText(u.description, cx+cw/2, cy+74);
        ctx.fillStyle = '#969696'; ctx.font = '11px monospace';
        ctx.fillText('Click to select', cx+cw/2, cy+ch-10);
    });
    ctx.textAlign = 'start';
}
