---
id: troubleshooting
title: Résoudre un problème
description: Diagnostiquer les problèmes de démarrage, détection, installation, Git, MCP et aide locale.
section: Guide utilisateur
parent: overview
order: 6
previous: mcp
next:
sourceRevision: 3
---

Pars du symptôme ci-dessous. Lis le message de la fiche avant de réessayer : un contrôle réseau en échec, un paquet absent et une version installée inconnue demandent des solutions différentes.

## CyHub ne s’ouvre pas ou semble rester actif {#startup}

**Vérification :** sous Windows, cherche CyHub dans la zone de notification. Selon les paramètres, fermer sa fenêtre peut le laisser actif. S’il ne démarre jamais, vérifie que le paquet complet est installé et que le runtime Microsoft Visual C++ x64 est présent.

**Solution :** choisis **Ouvrir CyHub** dans le menu de son icône. Utilise **Quitter CyHub** avant de remplacer une copie portable ou de migrer. Pour un runtime absent, utilise le lien dans [l’installation](doc:installation#launch).

**Résultat attendu :** la fenêtre du catalogue s’ouvre. Règle le comportement de fermeture et d’ouverture de session dans les [paramètres](doc:installation#tray).

## Une application installée est absente ou sa version est inconnue {#detection}

**Vérification :** efface la recherche du catalogue et ouvre **Applications installées**. Les enregistrements CyInstaller sont lus sous Windows et Linux. La recherche supplémentaire dans les inscriptions, raccourcis et dossiers concerne Windows.

**Solution :** utilise **Relancer la détection** après l’installation. Pour une application Windows portable hors des emplacements parcourus, ajoute un raccourci vers son exécutable au menu Démarrer ou au Bureau, puis relance la détection. Une correspondance avec le catalogue reste nécessaire.

**Résultat attendu :** le projet apparaît avec sa source de détection. **Version inconnue** signifie que l’application a été trouvée sans version exploitable ; cela ne prouve pas qu’une mise à jour est nécessaire. Voir la [détection](doc:updates#detect).

## Le contrôle d’une publication échoue ou ne trouve aucun paquet {#releases}

**Vérification :** lis l’erreur de la fiche et ouvre le dépôt pour vérifier l’accès réseau. Les limites de l’API GitHub peuvent interrompre les contrôles. Un projet peut fournir des sources sans publication ou sans paquet pour ta plateforme.

**Solution :** relance le contrôle une fois la limite ou le problème de connexion résolu. Pour une application vérifiée, utilise **Vérifier avec CyInstaller** ; pour une bibliothèque, **Vérifier le dépôt Git distant**. Consulte les fichiers de la publication si le paquet attendu est absent.

**Résultat attendu :** le contrôle affiche les informations de publication ou de commit disponibles, ou confirme l’absence de paquet compatible. Un tag du dépôt ne constitue pas à lui seul une application installable.

## L’installation ou la mise à jour est indisponible {#install}

**Vérification :** identifie l’action dans le [graphe des parcours](doc:updates#workflow). **Aucun manifeste CyInstaller pour cette plateforme** et **L’installation nécessite une publication CyInstaller** indiquent des exigences de distribution. **Installe CyHub avec CyInstaller pour gérer cette application** signifie que le moteur est indisponible dans cette copie de CyHub.

**Solution :** utilise le setup vérifié adapté, ou [migre CyHub](doc:installation#migration) s’il s’agit d’une ancienne installation ou d’une copie portable. Après le setup hors ligne d’une application, relance la détection. CyHub Updater est seulement le [service facultatif des anciens paquets Windows](doc:installation#service).

**Résultat attendu :** CyInstaller s’ouvre pour un paquet vérifié compatible. Si ce paquet n’est pas publié, suis les instructions de l’éditeur depuis le dépôt ou la publication.

## Un clonage ou une mise à jour Git s’arrête {#git}

**Vérification :** confirme que Git est installé et accessible à CyHub. Utilise **Ouvrir le dossier** sur une copie existante et consulte `git status`. Les mises à jour exigent une copie propre, le dépôt attendu et une branche qui suit `origin`.

**Solution :** enregistre les modifications locales dans un commit ou un stash avec tes outils Git. Résous une branche divergente ou un suivi incorrect avant de réessayer. Un clonage exige un dossier de destination inexistant ; examine tout dossier déjà présent avant de décider de son traitement.

**Résultat attendu :** **Vérifier le dépôt Git distant** compare les commits locaux et distants. **Mettre à jour la copie Git** avance uniquement en fast-forward, sans abandonner les modifications locales. Voir les [sources Git](doc:updates#git-sources).

## Le client MCP ne se connecte pas ou n’importe pas les guides {#mcp}

**Vérification :** en stdio, confirme le chemin absolu de l’exécutable. En HTTP, garde CyHub ouvert et copie l’adresse courante depuis **Paramètres → MCP local**. Le port et le jeton changent après un redémarrage ; les profils avec jeton exigent le Bearer courant.

**Solution :** actualise la connexion du client, reconnecte-le et demande `cy_tools_search` avec `{"view":"categories"}`, puis décris et appelle `projects.list` via le gateway. Si CyMCPHub n’affiche pas le connecteur CyHub, quitte-le depuis sa zone de notification et rouvre-le depuis CyHub, puis collecte les skills du connecteur. Son connecteur généré choisit `--legacy-tools` pour l’importeur existant. Un skill collecté décrit un autre serveur ; connecte ce serveur séparément pour utiliser ses outils.

**Résultat attendu :** le client liste les projets ou guides CyHub. Voir les [modes de connexion](doc:mcp#connect) et les [profils d’accès](doc:mcp#local).

## L’aide manque ou une page ou image reste vide {#help}

**Vérification :** le dossier de l’application doit contenir `Documentation/Documentation.html` et le dossier `Documentation/DocData/` complet. Ouvre directement ce HTML dans un navigateur avec JavaScript activé.

**Solution :** restaure le dossier Documentation complet depuis le même paquet en gardant sa structure. Utilise de nouveau **Aide / F1** ou ouvre le HTML manuellement. Efface les filtres de recherche si un sujet semble absent. Le stockage du profil de navigateur détermine la conservation des favoris et notes.

**Résultat attendu :** le manuel s’ouvre localement, les deux langues sont proposées, et captures et graphes fonctionnent sans serveur ni connexion Internet.
