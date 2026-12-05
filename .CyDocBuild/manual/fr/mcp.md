---
id: mcp
title: MCP et skills
description: Connecter un client IA à CyHub et lire les guides des projets.
section: Guide utilisateur
parent: overview
order: 5
previous: updates
next: troubleshooting
sourceRevision: 12
---

## Connecter un client MCP {#connect}

MCP permet à un client IA compatible de lire le catalogue et les guides d’intégration fournis par CyHub. Un skill est un guide Markdown ; le lire ne connecte pas le client au serveur propre à l’application décrite.

Choisis une connexion :

| Mode | Configuration du client | Durée de vie |
| --- | --- | --- |
| stdio | Chemin absolu vers `CyHubMCP.exe` sous Windows ou `CyHubMCP` sous Linux, dans le paquet CyHub. | Le client lance son propre processus serveur. |
| HTTP local | Adresse affichée dans **Paramètres → MCP local**. Ajoute un jeton Bearer si le profil choisi le demande. | Garde l’application de bureau CyHub ouverte. |

Enregistre la connexion dans ton client. Demande `cy_tools_search` avec `{"view":"categories"}`, puis cherche `{"category":"projects"}`. Charge le schéma choisi avec `cy_tools_describe` et appelle `cy_tools_call` avec `{"name":"projects.list","arguments":{"query":"CyDoc"}}`. **Résultat attendu :** une liste de projets contenant CyDoc. Utilise l’identifiant renvoyé dans les appels suivants. Si la connexion échoue, consulte le [dépannage MCP](doc:troubleshooting#mcp).

Le serveur utilise [CyMCPSDK 0.8.0](https://github.com/MrMybal/CyMCPSDK/commit/721df76c33e49d7d7b05bb55dc388e2b2207184b). Ses outils de découverte, d’appel, de ressources et de JavaScript embarqué évitent d’inclure les schémas applicatifs dans la liste initiale. La catégorie `projects` contient deux fonctions et `skills` en contient quatre :

- `projects.list` : projets, catégories, installations détectées, versions connues et identifiants des skills.
- `projects.check_update` : informations de mise à jour CyInstaller, comparaison de commits Git ou publication GitHub selon le projet.
- `skills.list` : identifiants des projets ayant un guide.
- `skills.read` : guide Markdown du projet sélectionné.

Utilise les identifiants renvoyés par les outils de liste pour vérifier une version ou lire un skill. Les outils sont en lecture seule. `skills.search` et `skills.get` permettent d’importer des skills. Le connecteur CyMCPHub généré utilise `--legacy-tools` pour conserver les six anciens noms MCP natifs, dont `search_skills` et `get_skill`.

## Filtrer un résultat et poursuivre la lecture {#grep}

Ajoute `"grep":{"text":"id","limit":1,"context_lines":1}` à une requête `cy_tools_call` pour `skills.list`. **Résultat attendu :** une ligne correspondante avec son contexte et l’URI d’un résultat privé conservé. Pour la page suivante, utilise `cy_resources_grep` avec ce `resource.uri`, `cursor:nextCursor` et les mêmes options. Poursuis la lecture du résultat sans rappeler la fonction d’origine. Le SDK filtre sans programme externe ; les résultats privés expirent.

## Documentation et Code Mode embarqué {#optional}

Code Mode et l’index documentaire sont activés par défaut dans CyHub 0.4.3. Les deux exécutables peuvent lire un éventuel `mcp.json` placé à côté de l’application ; définis `"documentation":{"enabled":false}` pour désactiver l’index. Découvre les liens du guide IA et du manuel avec `cy_tools_search({"view":"documentation"})`. Seules les métadonnées sont listées. Lis explicitement le guide enregistré `cyhub://documentation/ai` ou les données complètes du manuel `cyhub://documentation/manual` avec `cy_resources_read`. Suis les liens des morceaux pour les grands documents. Les liens CyDoc ouvrent le lecteur hors ligne et n’impliquent aucun téléchargement MCP. Les entrées personnalisées peuvent décrire Markdown, HTML, PDF, OpenAPI ou d’autres formats.

Les binaires distribués incluent l’interpréteur et activent `cy_tools_execute` par défaut. Définis `"code_mode":false` dans `mcp.json` pour utiliser les cinq outils du gateway. `cy_tools_execute` enchaîne les appels dans CyHub et ne renvoie que la valeur finale sélectionnée. Exemple : `const items = await tools.call('skills.search',{query:'CyHub'}); const guide = await tools.call('skills.get',{skill_id:items.items[0].id}); return {id:guide.id,characters:guide.content.length};`. Aucun Node.js ni processus auxiliaire n’est nécessaire. Un binaire sans interpréteur refuse explicitement l’activation ; les cinq outils par défaut restent disponibles. Les clients CLI externes utilisent leur configuration MCP native. Le mode d’outils anciens et Code Mode ne peuvent pas être activés ensemble.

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
{"type":"sequence","title":"Lire le guide d’un projet via CyHub","description":"Le client lit le catalogue et un guide fourni par CyHub. La connexion aux outils du projet constitue une étape séparée, décrite dans ce guide.","actors":[{"id":"client","label":"Client MCP"},{"id":"hub","label":"Serveur CyHub"},{"id":"project","label":"Serveur du projet"}],"messages":[{"from":"client","to":"hub","label":"cy_tools_call: skills.list"},{"from":"hub","to":"client","label":"Identifiants des projets","reply":true},{"from":"client","to":"hub","label":"cy_tools_call: skills.read(id)"},{"from":"hub","to":"client","label":"Guide Markdown","reply":true},{"from":"client","to":"project","label":"Connexion selon le guide"}]}
```

## Partager les modèles IA avec CyModelHub {#modelhub}

[CyModelHub](https://github.com/MrMybal/CyModelHub) tient un catalogue local partagé de modèles IA. Les applications compatibles réutilisent les mêmes fichiers une fois le modèle référencé ou installé.

Choisis **CyModelHub** dans la barre d’actions pour l’ouvrir ou retrouver sa fiche. **Lire le skill** explique comment connecter son serveur MCP et retrouver les modèles disponibles. Utilise CyInstaller pour l’installer ou le mettre à jour quand son paquet vérifié est disponible.
