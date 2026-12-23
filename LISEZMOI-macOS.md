# GD AI Bridge v0.3.0 sur macOS (portage non officiel)

Geometry Dash 2.2091 + Geode 6.0.0 ou plus.

## 1. Compiler le mod (GitHub Actions)
    cd ~/Downloads/GD-AI-bridge-macOS
    git init -b main && git add -A && git commit -m "Portage macOS"
    git remote add origin https://github.com/VOTRE_PSEUDO/VOTRE_DEPOT.git
    git push -u origin main
Créez d'abord le dépôt (vide) sur github.com. Puis onglet Actions > Build macOS >
téléchargez l'artefact en bas de la page et décompressez-le.

## 2. Installer
Fermez le jeu, retirez l'ancien ribomdev.gd-ai-bridge.geode, copiez le nouveau dans
~/Library/Application Support/Steam/steamapps/common/Geometry Dash/Geometry Dash.app/Contents/geode/mods

## 3. Brancher l'IA
    cd mcp && npm install
    which node
Claude Desktop, fichier ~/Library/Application Support/Claude/claude_desktop_config.json :

    {"mcpServers": {"geometry-dash": {
      "command": "/CHEMIN/DONNÉ/PAR/which/node",
      "args": ["/Users/VOUS/Downloads/GD-AI-bridge-macOS/mcp/index.js"]
    }}}

Utilisez ce dossier local, pas `npx gd-ai-bridge-mcp` (version sans le mode hors ligne Mac).

## 4. À tester
Sur un niveau d'essai : ajout/annulation d'objets, bouton AI, capture d'écran, test
automatique, jeu minimisé. Mode hors ligne : sauvegardez d'abord CCLocalLevels.dat.
