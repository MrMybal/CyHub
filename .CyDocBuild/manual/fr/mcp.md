---
id: mcp
title: MCP et skills
description: Connecter un client IA à CyHub et lire les guides des projets.
section: Guide utilisateur
parent: overview
order: 5
previous: updates
next: troubleshooting
sourceRevision: 10
---

## Connecter un client MCP {#connect}

MCP permet à un client IA compatible de lire le catalogue et les guides d’intégration fournis par CyHub. Un skill est un guide Markdown ; le lire ne connecte pas le client au serveur propre à l’application décrite.

Choisis une connexion :

| Mode | Configuration du client | Durée de vie |
| --- | --- | --- |
| stdio | Chemin absolu vers `CyHubMCP.exe` sous Windows ou `CyHubMCP` sous Linux, dans le paquet CyHub. | Le client lance son propre processus serveur. |
| HTTP local | Adresse affichée dans **Paramètres → MCP local**. Ajoute un jeton Bearer si le profil choisi le demande. | Garde l’application de bureau CyHub ouverte. |

Enregistre la connexion dans ton client et demande `list_projects` avec `{ "query": "CyDoc" }`. **Résultat attendu :** une liste de projets contenant CyDoc. Utilise l’identifiant renvoyé dans les appels suivants. Si la connexion échoue, consulte le [dépannage MCP](doc:troubleshooting#mcp).

Le serveur utilise [CyMCPSDK 0.7.5](https://github.com/MrMybal/CyMCPSDK/commit/35d2d4fd85982d3d0ba278594e85fa37f325b4f2).

- `list_projects` : projets, catégories, installations détectées, versions connues et identifiants des skills.
- `check_project_update` : informations de mise à jour CyInstaller, comparaison de commits Git ou publication GitHub selon le projet.
- `list_project_skills` : identifiants des projets ayant un guide.
- `get_project_skill` : guide Markdown du projet sélectionné.

Utilise les identifiants renvoyés par les outils de liste pour vérifier une version ou lire un skill. Les outils sont en lecture seule. CyHub expose aussi `search_skills` et `get_skill` aux clients qui importent des skills.

## HTTP local et profils d’accès {#local}

Le serveur MCP local écoute sur `127.0.0.1`. Le port est attribué à chaque démarrage. CyMCPHub peut le retrouver avec son scan TCP local. L’annonce publique `/.well-known/cymcp` indique le nom, la version, le chemin MCP et l’exigence d’un jeton. Elle ne contient ni catalogue d’outils ni identifiants.

| Profil | Accès MCP local |
| --- | --- |
| Free (par défaut) | Sans jeton et sans restriction supplémentaire sur les opérations. |
| Local contrôlé | Sans jeton. Opérations en lecture seule. |
| Jeton uniquement | Jeton Bearer. Aucune restriction supplémentaire sur les opérations. |
| Protégé | Jeton Bearer. Opérations en lecture seule. |

CyHub mémorise le profil choisi et l’applique immédiatement. Pour un profil avec jeton, utilise **Copier le jeton MCP** dans les paramètres et fournis-le au client comme jeton Bearer. Il est généré au démarrage et conservé en mémoire. La connexion stdio reste disponible pour les clients qui lancent `CyHubMCP.exe`.

## Utiliser le skill d’un projet {#skills}

Choisis **Skills MCP**, sélectionne un projet et clique sur **Lire le skill**. Copie le Markdown ou ouvre le fichier `skills/<nom>/SKILL.md` correspondant dans le paquet. Chaque guide indique comment trouver les outils propres au projet et s’y connecter.

## Installer et connecter CyMCPHub {#companion}

[CyMCPHub](https://github.com/MrMybal/CyMCPHub) est l’application recommandée pour retrouver tes skills, serveurs MCP, outils CLI et SDK au même endroit.

1. Clique sur **Installer CyMCPHub** dans la barre d’actions pour ouvrir l’assistant CyInstaller. Il lui faut le paquet vérifié de ta plateforme.
2. Clique sur **Ouvrir CyMCPHub** dans CyHub. CyMCPHub démarre avec le connecteur **CyHub** en lecture seule.
3. Dans CyMCPHub, sélectionne le connecteur **CyHub** dans **Serveurs MCP**, puis choisis **Skills → Collecter les skills du connecteur** pour ajouter les guides à la bibliothèque.

**Résultat attendu :** la bibliothèque CyMCPHub contient les guides renvoyés par CyHub. Pour utiliser les outils d’un autre projet, suis son guide collecté afin de connecter son serveur.

Clique sur **Vérifier avec CyInstaller** dans la fiche CyMCPHub pour rechercher une mise à jour vérifiée.

Si CyMCPHub est déjà ouvert, quitte-le depuis la zone de notification et rouvre-le depuis CyHub pour charger le connecteur ou utiliser la nouvelle version. La bibliothèque et les paramètres restent dans le profil utilisateur de CyMCPHub.

## Comprendre les connexions {#connections}

```diagram
{"type":"sequence","title":"Lire le guide d’un projet via CyHub","description":"Le client lit le catalogue et un guide fourni par CyHub. La connexion aux outils du projet constitue une étape séparée, décrite dans ce guide.","actors":[{"id":"client","label":"Client MCP"},{"id":"hub","label":"Serveur CyHub"},{"id":"project","label":"Serveur du projet"}],"messages":[{"from":"client","to":"hub","label":"list_project_skills"},{"from":"hub","to":"client","label":"Identifiants des projets","reply":true},{"from":"client","to":"hub","label":"get_project_skill(id)"},{"from":"hub","to":"client","label":"Guide Markdown","reply":true},{"from":"client","to":"project","label":"Connexion selon le guide"}]}
```

## Partager les modèles IA avec CyModelHub {#modelhub}

[CyModelHub](https://github.com/MrMybal/CyModelHub) tient un catalogue local partagé de modèles IA. Les applications compatibles réutilisent les mêmes fichiers une fois le modèle référencé ou installé.

Choisis **CyModelHub** dans la barre d’actions pour l’ouvrir ou retrouver sa fiche. **Lire le skill** explique comment connecter son serveur MCP et retrouver les modèles disponibles. Utilise CyInstaller pour l’installer ou le mettre à jour quand son paquet vérifié est disponible.
