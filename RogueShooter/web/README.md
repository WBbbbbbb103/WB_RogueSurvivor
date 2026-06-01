# Rogue Survivor - Web Version

Play directly in your browser! No installation required.

## Quick Start (Local)

Open `index.html` in any modern browser.

Or serve with any static server:
```bash
# Python
python -m http.server 8000

# Node
npx serve .
```

## Deploy to GitHub Pages

### Method 1: Deploy from `/docs` folder (Recommended)

1. Create a GitHub repository
2. Copy the contents of `web/` into a `docs/` folder at the repo root:
   ```
   your-repo/
   ├── docs/
   │   ├── index.html
   │   ├── style.css
   │   └── src/
   │       ├── main.js
   │       ├── game.js
   │       ├── player.js
   │       ├── enemy.js
   │       ├── bullet.js
   │       ├── drop.js
   │       ├── upgrade.js
   │       └── ui.js
   ```
3. Push to GitHub
4. Go to Settings → Pages
5. Under "Branch", select `main` (or `master`)
6. Under "Folder", select `/docs`
7. Click Save
8. Your game will be live at `https://<username>.github.io/<repo-name>/`

### Method 2: Deploy from root

1. Push the entire `web/` folder contents directly to the repo root
2. Settings → Pages → Branch: `main` → Folder: `/ (root)` → Save

## Controls

| Key | Action |
|-----|--------|
| W A S D / Arrows | Move |
| Left Mouse (hold) | Shoot toward cursor |
| Shift | Sprint |
| ESC | Pause |
| R | Restart after death |
| ENTER | Confirm menu |

## Technical Notes

- Pure HTML5 Canvas + JavaScript (ES6 modules)
- No backend or build step required
- Works offline after first load
- Best played on desktop with a mouse
