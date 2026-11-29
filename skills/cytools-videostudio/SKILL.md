---
name: cytools-videostudio
description: Piloter les traitements vidéo locaux de CyTools VideoStudio via MCP et récupérer leurs fichiers de sortie.
---

# CyTools VideoStudio

Ouvre **Components → Local MCP and SDK** pour obtenir la configuration. La commande stdio utilise le Python installé, le chemin absolu de `app/tool.py` et les arguments `--data-dir <dossier-de-données> mcp`.

1. Liste les outils pour choisir le traitement et vérifie la disponibilité des composants nécessaires.
2. Lance le travail avec les fichiers et paramètres demandés. Conserve son identifiant pour suivre son état.
3. Vérifie le résultat et exporte les fichiers demandés avant de clore la tâche.
