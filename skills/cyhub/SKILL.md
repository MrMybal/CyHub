---
name: cyhub
description: Explorer le catalogue CyHub, lire les skills MCP et vérifier les versions GitHub avec CyHubMCP.
---

# CyHub

## Connexion

Connecte le serveur MCP natif en stdio avec le chemin absolu de `CyHubMCP.exe` sous Windows ou `CyHubMCP` sous Linux. Pour HTTP, utilise l’adresse affichée dans les paramètres et le jeton du profil si nécessaire. Pour un CLI externe, configure sa connexion MCP native.

Commence par `cy_tools_search({view:"categories"})` : `projects` contient deux fonctions, `skills` en contient quatre. Cherche avec `category` et `query`, puis charge uniquement le schéma nécessaire avec `cy_tools_describe({name:"projects.list"})`. Appelle `cy_tools_call({name:"projects.list",arguments:{query:"CyDoc"}})`. Les identifiants renvoyés servent à `projects.check_update` et `skills.read`. `skills.list`, `skills.search` et `skills.get` donnent accès aux guides.

CyMCPHub reçoit automatiquement un connecteur `--legacy-tools` quand il est ouvert depuis CyHub. Ce mode MCP de compatibilité expose les six anciens noms, dont `search_skills` et `get_skill`, pour conserver sa collecte Markdown.

## Résultats et documentation à la demande

Pour un résultat volumineux, ajoute `grep:{text:"id",limit:10,context_lines:1}` à `cy_tools_call`. Le SDK filtre sans processus externe. Continue avec `cy_resources_grep`, le `resource.uri`, le `nextCursor` et les mêmes options, sans réexécuter la commande. Les ressources privées conservent leur propriétaire et expirent.

L’index est activé par défaut ; `cy_tools_search({view:"documentation"})` renvoie les liens. Lis explicitement `cyhub://documentation/ai` ou `cyhub://documentation/manual` avec `cy_resources_read` et suis les morceaux. Les liens CyDoc ne téléchargent pas le manuel.

Code Mode est activé par défaut dans les binaires distribués ; `cy_tools_execute` exécute un corps JavaScript async dans l’application. Exemple : `const found = await tools.call('skills.search',{query:'CyHub'}); const guide = await tools.call('skills.get',{skill_id:found.items[0].id}); return {id:guide.id,characters:guide.content.length};`. Seul le résultat utile est renvoyé. Sans Code Mode, utilise les cinq outils de découverte/appel/ressources.

## Utilisation

Lis la version installée et la publication avant de conclure qu’une mise à jour est disponible. Une release peut exister sans paquet Windows géré. Les installations s’effectuent depuis l’application de bureau.
