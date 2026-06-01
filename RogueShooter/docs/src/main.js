/**
 * main.js - Entry point for Rogue Survivor Web
 * Handles canvas setup, input, game loop
 */
import { createGame, updateGame, drawGame } from './game.js';

const canvas = document.getElementById('gameCanvas');
const ctx = canvas.getContext('2d');

function resize() {
    canvas.width = window.innerWidth;
    canvas.height = window.innerHeight;
}
window.addEventListener('resize', resize);
resize();

const game = createGame();

/* Input tracking */
const keys = {};
window.addEventListener('keydown', e => {
    keys[e.code] = true;
    /* Prevent scrolling with arrow keys / space */
    if (['ArrowUp','ArrowDown','ArrowLeft','ArrowRight','Space'].includes(e.code)) e.preventDefault();
});
window.addEventListener('keyup', e => { keys[e.code] = false; });

canvas.addEventListener('mousemove', e => {
    game.mouseX = e.clientX;
    game.mouseY = e.clientY;
});
canvas.addEventListener('mousedown', e => {
    game.mouseX = e.clientX;
    game.mouseY = e.clientY;
    game.mouseDown = true;
});

/* Disable right-click menu on canvas */
canvas.addEventListener('contextmenu', e => e.preventDefault());

/* CRITICAL FIX: track mouseDown state properly */
window.addEventListener('mouseup', () => { game.mouseDown = false; });

/* Game loop */
let lastTime = performance.now();
function loop(now) {
    const dt = Math.min(0.1, (now - lastTime) / 1000);
    lastTime = now;

    game.keys = keys;

    updateGame(game, dt, canvas.width, canvas.height);

    ctx.clearRect(0, 0, canvas.width, canvas.height);
    drawGame(game, ctx, canvas.width, canvas.height);

    /* FPS display */
    ctx.fillStyle = '#ffffff44';
    ctx.font = '10px monospace';
    ctx.fillText(`FPS: ${Math.round(1/dt)}`, canvas.width - 70, canvas.height - 5);

    requestAnimationFrame(loop);
}
requestAnimationFrame(loop);

/* Handle visibility change to prevent dt spikes */
document.addEventListener('visibilitychange', () => {
    if (!document.hidden) lastTime = performance.now();
});
