/**
 * game.js - Game state machine & coordination (Web version)
 */
import { createPlayer, createWeapon, createBuffPool, addBuff, hasBuff,
         updatePlayer, takeDamage, addExp, levelUp, switchWeapon,
         getBuffName, MAX_BUFFS, MAX_BULLET_COUNT } from './player.js';
import { createEnemyPool, spawnEnemy, spawnBoss, updateEnemies, damageEnemy,
         slowEnemy, poisonEnemy, getActiveBoss, countActive,
         createExpOrbPool, spawnExpOrb, updateExpOrbs } from './enemy.js';
import { createBulletPool, fireBullets, updateBullets } from './bullet.js';
import { createDropPool, spawnDrop, updateDrops } from './drop.js';
import { generateUpgrades, applyUpgrade } from './upgrade.js';
import { circlesOverlap, randomFloat, randomInt } from './utils.js';
import * as UI from './ui.js';

const WORLD_W = 3200, WORLD_H = 3200;
const HIGHSCORE_KEY = 'rogue_survivor_highscore';

export function createGame() {
    const g = {
        state: 'menu', mode: 'endless',
        player: createPlayer(),
        weapon: createWeapon('RIFLE'),
        enemies: createEnemyPool(),
        bullets: createBulletPool(),
        expOrbs: createExpOrbPool(),
        drops: createDropPool(),
        buffs: createBuffPool(),
        upgrades: [],
        camX: 1600, camY: 1600,
        time: 0, difficulty: 1,
        spawnTimer: 0, spawnInterval: 1.5,
        bossActive: false, bossCount: 0, bossTimer: 0,
        stage: 0, stageKills: 0, stageGoal: 0, bossStage: false,
        announcement: '', announceTimer: 0,
        highScore: parseInt(localStorage.getItem(HIGHSCORE_KEY)||'0'),
        menuSel: 0, keys: {}, mouseX: 0, mouseY: 0, mouseDown: false
    };
    return g;
}

export function resetGame(g) {
    const mode = g.mode, hs = g.highScore;
    g.player = createPlayer();
    g.weapon = createWeapon('RIFLE');
    g.enemies = createEnemyPool();
    g.bullets = createBulletPool();
    g.expOrbs = createExpOrbPool();
    g.drops = createDropPool();
    g.buffs = createBuffPool();
    g.time = 0; g.difficulty = 1; g.spawnTimer = 0; g.spawnInterval = 1.5;
    g.bossActive = false; g.bossCount = 0; g.bossTimer = 0;
    g.upgrades = []; g.announcement = ''; g.announceTimer = 0;
    g.mode = mode; g.highScore = hs;
    g.camX = g.player.x; g.camY = g.player.y;
    if (g.mode === 'stage') { g.stage = 0; advanceStage(g); }
    g.state = 'playing';
}

function calcDifficulty(g) {
    if (g.mode === 'stage') return g.stage;
    return g.time / 60;
}

function startStage(g, num) {
    g.stage = num; g.stageKills = 0;
    g.bossStage = (num % 5 === 0);
    if (g.bossStage) {
        g.stageGoal = 0;
        g.announcement = `STAGE ${num} - BOSS FIGHT!`; g.announceTimer = 3;
    } else {
        g.stageGoal = Math.min(80, 12 + num * 3);
        g.announcement = `STAGE ${num}`; g.announceTimer = 3;
    }
}

function advanceStage(g) {
    g.stage++;
    g.enemies = createEnemyPool();
    g.player.hp = Math.min(g.player.maxHp, g.player.hp + g.player.maxHp*0.1);
    if (g.stage > 20) {
        g.state = 'victory';
        saveHighScore(g);
        return;
    }
    startStage(g, g.stage);
}

function saveHighScore(g) {
    if (g.player.score > g.highScore) {
        g.highScore = g.player.score;
        localStorage.setItem(HIGHSCORE_KEY, String(g.highScore));
    }
}

function handleShooting(g, dt) {
    if (!g.mouseDown) return;
    const w = g.weapon;
    if (w.fireTimer > 0) return;

    let effRate = w.fireRate;
    for (const b of g.buffs) if (b.active && b.type === 'firerate') effRate *= (1+b.value);
    w.fireTimer = 1 / effRate;

    let effDmg = w.damage;
    for (const b of g.buffs) if (b.active && b.type === 'damage') effDmg *= (1+b.value);

    const mwx = g.mouseX + g.camX - g.canvasW/2;
    const mwy = g.mouseY + g.camY - g.canvasH/2;
    const dx = mwx - g.player.x, dy = mwy - g.player.y;

    /* Temporary override for damage buffs */
    const savedDmg = w.damage;
    w.damage = effDmg;
    fireBullets(g.bullets, g.player.x, g.player.y, dx, dy, w);
    w.damage = savedDmg;
}

function handleBulletCollisions(g) {
    for (const blt of g.bullets) {
        if (!blt.active) continue;
        for (const en of g.enemies) {
            if (!en.active) continue;
            if (circlesOverlap(blt.x, blt.y, blt.radius, en.x, en.y, en.size)) {
                /* AOE splash */
                if (blt.hasAOE) {
                    for (const o of g.enemies) {
                        if (!o.active || o === en) continue;
                        if (circlesOverlap(en.x, en.y, blt.aoeRadius, o.x, o.y, o.size)) {
                            if (damageEnemy(o, blt.damage * blt.aoeRatio)) {
                                g.player.kills++; g.stageKills++;
                                spawnExpOrb(g.expOrbs, o.x, o.y, o.expValue);
                            }
                        }
                    }
                }
                if (blt.hasSlow) slowEnemy(en, blt.slowRatio, blt.slowDur);
                if (blt.hasPoison) poisonEnemy(en, blt.poisonDps, blt.poisonDur);

                if (damageEnemy(en, blt.damage)) {
                    g.player.kills++; g.stageKills++;
                    spawnExpOrb(g.expOrbs, en.x, en.y, en.expValue);
                    onEnemyKilled(g, en);
                }
                if (blt.pierce > 0) blt.pierce--;
                else { blt.active = false; break; }
            }
        }
    }
}

function handlePoisonDeaths(g) {
    for (const e of g.enemies) {
        if (e.active && e.poisoned && e.hp <= 0) {
            e.active = false;
            g.player.kills++; g.stageKills++;
            spawnExpOrb(g.expOrbs, e.x, e.y, e.expValue);
            onEnemyKilled(g, e);
        }
    }
}

function onEnemyKilled(g, en) {
    if (en.isBoss) {
        g.bossActive = false;
        spawnDrop(g.drops, en.x, en.y, 'health', 30);
        const rr = randomInt(1,100);
        if (rr <= 30) spawnDrop(g.drops, en.x, en.y, 'aoe', 0);
        else if (rr <= 55) spawnDrop(g.drops, en.x, en.y, 'slow', 0);
        else if (rr <= 75) spawnDrop(g.drops, en.x, en.y, 'poison', 0);
        else if (rr <= 88) spawnDrop(g.drops, en.x, en.y, 'weapon', 0);
        else if (rr <= 95) spawnDrop(g.drops, en.x, en.y, 'shield', 0);
        else spawnDrop(g.drops, en.x, en.y, 'multishot', 2);
        for (let i=0;i<5;i++) {
            spawnDrop(g.drops, en.x+randomFloat(-40,40), en.y+randomFloat(-40,40), 'exp', en.expValue/3);
        }
    } else if (en.type === 'elite' && randomInt(1,100) <= 20) {
        const types = ['damage','firerate','speed'];
        spawnDrop(g.drops, en.x, en.y, types[randomInt(0,2)], 20);
    }
}

function collectExp(g) {
    for (const o of g.expOrbs) {
        if (!o.active) continue;
        if (circlesOverlap(o.x, o.y, o.radius, g.player.x, g.player.y, 10)) {
            if (addExp(g.player, o.expValue)) {
                levelUp(g.player);
                g.upgrades = generateUpgrades(3, g.weapon);
                g.state = 'levelup';
            }
            o.active = false;
            if (g.state === 'levelup') return;
        }
    }
}

function collectDrops(g) {
    for (const d of g.drops) {
        if (!d.active) continue;
        if (circlesOverlap(d.x, d.y, d.radius, g.player.x, g.player.y, 10)) {
            switch (d.type) {
                case 'exp': addExp(g.player, Math.floor(d.value)); break;
                case 'health': g.player.hp = Math.min(g.player.maxHp, g.player.hp + d.value); break;
                case 'damage': addBuff(g.buffs, 'damage', 0.3, 20); break;
                case 'firerate': addBuff(g.buffs, 'firerate', 0.3, 20); break;
                case 'speed': addBuff(g.buffs, 'speed', 0.2, 20); break;
                case 'shield': addBuff(g.buffs, 'shield', 0, 999); break;
                case 'aoe': g.weapon.hasAOE=true; g.weapon.aoeRadius=80; g.weapon.aoeRatio=0.4; g.announcement='AOE Bullets Enabled!'; g.announceTimer=3; break;
                case 'slow': g.weapon.hasSlow=true; g.weapon.slowRatio=0.4; g.weapon.slowDur=2; g.announcement='Slow Bullets Enabled!'; g.announceTimer=3; break;
                case 'poison': g.weapon.hasPoison=true; g.weapon.poisonDps=g.weapon.damage*0.25; g.weapon.poisonDur=4; g.announcement='Poison Bullets Enabled!'; g.announceTimer=3; break;
                case 'multishot': g.weapon.bulletCount=Math.min(MAX_BULLET_COUNT,g.weapon.bulletCount+d.value); break;
                case 'weapon': { const types=['SHOTGUN','SMG','SNIPER']; const nt=types[randomInt(0,2)]; switchWeapon(g.weapon, nt); g.announcement=`New Weapon: ${g.weapon.name}!`; g.announceTimer=3; break; }
                case 'magnet': addBuff(g.buffs, 'magnet', 0, 15); g.announcement='Magnet Active!'; g.announceTimer=3; break;
            }
            d.active = false;
        }
    }
}

function spawnEnemies(g, dt) {
    if (g.mode === 'endless') {
        g.spawnTimer += dt;
        while (g.spawnTimer >= g.spawnInterval) {
            g.spawnTimer -= g.spawnInterval;
            const cnt = countActive(g.enemies);
            const maxA = Math.min(300, 50 + Math.floor(calcDifficulty(g)*3));
            if (cnt >= maxA) break;
            const sc = g.difficulty>2.5?3:g.difficulty>1.5?2:1;
            for (let s=0;s<sc&&cnt+s<maxA;s++)
                spawnEnemy(g.enemies, g.camX, g.camY, g.canvasW, g.canvasH, g.difficulty, WORLD_W, WORLD_H);
        }
        /* Boss spawning */
        g.bossTimer += dt;
        if (g.bossTimer >= 90 && !g.bossActive) {
            g.bossTimer -= 90; g.bossCount++;
            if (countActive(g.enemies) < 299) {
                spawnBoss(g.enemies, g.camX, g.camY, g.canvasW, g.canvasH, g.bossCount, WORLD_W, WORLD_H);
                g.bossActive = true; g.announcement = 'BOSS INCOMING!'; g.announceTimer = 3;
            }
        }
        g.bossActive = (getActiveBoss(g.enemies) !== null);
    } else {
        /* Stage mode */
        if (g.bossStage) {
            if (!g.bossActive && !getActiveBoss(g.enemies)) {
                spawnBoss(g.enemies, g.camX, g.camY, g.canvasW, g.canvasH, Math.floor(g.stage/5), WORLD_W, WORLD_H);
                g.bossActive = true;
            } else if (g.bossActive && !getActiveBoss(g.enemies)) {
                g.bossActive = false; advanceStage(g);
            }
        } else {
            g.spawnTimer += dt;
            while (g.spawnTimer >= g.spawnInterval) {
                g.spawnTimer -= g.spawnInterval;
                if (g.stageKills >= g.stageGoal) { advanceStage(g); return; }
                const cnt = countActive(g.enemies);
                const maxA = Math.min(150, 30+g.stage*3);
                if (cnt < maxA)
                    spawnEnemy(g.enemies, g.camX, g.camY, g.canvasW, g.canvasH, g.difficulty, WORLD_W, WORLD_H);
            }
        }
    }
}

export function updateGame(g, dt, canvasW, canvasH) {
    g.canvasW = canvasW; g.canvasH = canvasH;

    /* Apply speed buff before player update */
    if (hasBuff(g.buffs, 'speed')) {
        for (const b of g.buffs) {
            if (b.active && b.type === 'speed') {
                g.player.moveSpeed = 180 * (1+b.value);
                g.player.sprintSpeed = 280 * (1+b.value);
            }
        }
    } else {
        g.player.moveSpeed = 180; g.player.sprintSpeed = 280;
    }

    switch (g.state) {
        case 'menu':
            if (g.keys['Enter'] || g.mouseDown) { g.state = 'modeselect'; g.menuSel = 0; }
            break;

        case 'modeselect': {
            const justPressed = {};
            /* track press */
            if (g.keys['KeyW'] || g.keys['ArrowUp']) { if (!g._upPressed) { g.menuSel=(g.menuSel-1+2)%2; g._upPressed=true; } }
            else g._upPressed = false;
            if (g.keys['KeyS'] || g.keys['ArrowDown']) { if (!g._downPressed) { g.menuSel=(g.menuSel+1)%2; g._downPressed=true; } }
            else g._downPressed = false;
            if (g.keys['Enter'] || g.mouseDown) {
                if (g.mouseDown) {
                    const by = canvasH/2-20;
                    for (let i=0;i<2;i++) {
                        if (g.mouseX>=canvasW/2-150 && g.mouseX<=canvasW/2+150 &&
                            g.mouseY>=by+i*70 && g.mouseY<=by+i*70+50) { g.menuSel=i; }
                    }
                }
                g.mode = g.menuSel===0 ? 'endless':'stage';
                resetGame(g);
            }
            break;
        }

        case 'playing':
            g.time += dt;
            if (g.announceTimer > 0) g.announceTimer -= dt;
            const diff = calcDifficulty(g);
            if (diff <= 10) g.difficulty = 1+0.13*diff;
            else if (diff <= 20) g.difficulty = 2.3+0.07*(diff-10);
            else g.difficulty = 3.0+0.035*(diff-20);
            g.spawnInterval = g.mode==='endless' ? Math.max(0.2, 1.5-diff*0.03) : Math.max(0.3, 1.2-(g.stage-1)*0.04);

            updatePlayer(g.player, g.weapon, g.buffs, dt, g.keys, WORLD_W, WORLD_H);
            g.camX = g.player.x; g.camY = g.player.y;
            handleShooting(g, dt);
            updateBullets(g.bullets, dt, WORLD_W, WORLD_H);
            updateEnemies(g.enemies, g.player, dt);
            handlePoisonDeaths(g);
            spawnEnemies(g, dt);
            handleBulletCollisions(g);
            updateExpOrbs(g.expOrbs, g.player.x, g.player.y, dt);
            collectExp(g);
            updateDrops(g.drops, g.player.x, g.player.y, dt);
            collectDrops(g);

            if (g.keys['Escape'] && !g._escWasDown) { g.state = 'paused'; }
            g._escWasDown = g.keys['Escape'];

            if (g.player.hp <= 0) {
                saveHighScore(g); g.state = 'gameover';
            }
            break;

        case 'paused':
            if (g.keys['Escape'] && !g._escWasDown) { g.state = 'playing'; }
            g._escWasDown = g.keys['Escape'];
            break;

        case 'levelup':
            if (g.mouseDown && !g._clickHandled) {
                const cw = 200, ch = 150, gap = 30;
                const total = g.upgrades.length*cw+(g.upgrades.length-1)*gap;
                const sx = canvasW/2 - total/2, cy = canvasH/2 - ch/2;
                for (let i=0;i<g.upgrades.length;i++) {
                    const cx = sx+i*(cw+gap);
                    if (g.mouseX>=cx && g.mouseX<=cx+cw && g.mouseY>=cy && g.mouseY<=cy+ch) {
                        applyUpgrade(g.player, g.weapon, g.upgrades[i]);
                        if (g.player.exp >= g.player.expToNext) {
                            levelUp(g.player); g.upgrades = generateUpgrades(3, g.weapon);
                        } else {
                            g.state = 'playing';
                        }
                        g._clickHandled = true;
                        break;
                    }
                }
            }
            if (!g.mouseDown) g._clickHandled = false;
            break;

        case 'victory':
        case 'gameover':
            if (g.keys['KeyR']) { resetGame(g); if (g.mode==='stage') advanceStage(g); }
            if (g.keys['Escape']) g.state = 'menu';
            break;
    }

    /* Clear one-shot key states */
    g.mouseDown = false;
}

export function drawGame(g, ctx, canvasW, canvasH) {
    switch (g.state) {
        case 'menu':
            UI.drawMenu(ctx, canvasW, canvasH, g.highScore); break;
        case 'modeselect':
            UI.drawModeSelect(ctx, canvasW, canvasH, g.menuSel); break;
        case 'playing':
        case 'paused':
        case 'levelup': {
            /* All these states show the game world behind */
            ctx.save();
            ctx.translate(canvasW/2 - g.camX, canvasH/2 - g.camY);
            UI.drawBackground(ctx, g.camX, g.camY, canvasW, canvasH, WORLD_W, WORLD_H);
            UI.drawDrops(ctx, g.drops);
            UI.drawExpOrbs(ctx, g.expOrbs);
            UI.drawBullets(ctx, g.bullets);
            UI.drawEnemies(ctx, g.enemies);
            UI.drawPlayer(ctx, g.player);
            ctx.restore();

            /* Announcement */
            if (g.announceTimer > 0) {
                const a = g.announceTimer > 2.5 ? 1 : g.announceTimer/2.5;
                ctx.fillStyle = `rgba(255,220,50,${a})`; ctx.font='bold 36px monospace'; ctx.textAlign='center';
                ctx.fillText(g.announcement, canvasW/2, canvasH/2-100);
                ctx.textAlign='start';
            }

            const boss = getActiveBoss(g.enemies);
            UI.drawBossBar(ctx, boss, canvasW);
            UI.drawHUD(ctx, g, canvasW, canvasH);

            if (g.state === 'paused') UI.drawPauseOverlay(ctx, canvasW, canvasH);
            if (g.state === 'levelup') UI.drawUpgradeUI(ctx, canvasW, canvasH, g.upgrades);
            break;
        }
        case 'victory':
            UI.drawVictory(ctx, canvasW, canvasH, g); break;
        case 'gameover': {
            ctx.save();
            ctx.translate(canvasW/2 - g.camX, canvasH/2 - g.camY);
            UI.drawBackground(ctx, g.camX, g.camY, canvasW, canvasH, WORLD_W, WORLD_H);
            UI.drawEnemies(ctx, g.enemies);
            UI.drawPlayer(ctx, g.player);
            ctx.restore();
            UI.drawGameOver(ctx, canvasW, canvasH, g);
            break;
        }
    }
}
