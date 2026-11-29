---
id: updates
title: Installations et mises à jour
description: Mettre à jour les applications via CyInstaller et les copies de bibliothèques via Git.
section: Guide utilisateur
parent: overview
order: 4
previous: catalog
next: mcp
sourceRevision: 8
---

Utilise le mode de distribution prévu par chaque projet. CyInstaller installe les applications vérifiées ; Git gère les sources des bibliothèques et SDK. Les anciens paquets Windows compatibles passent par la file propre à CyHub.

## Choisir un parcours d’installation {#workflow}

Le graphe relie chaque type de projet aux instructions adaptées. Sélectionne un nœud pour lire son rôle ou ouvre **Vue textuelle : nœuds et connexions** pour consulter les mêmes informations sans déplacer le graphe.

```graph
{"id":"project-workflow","title":"Du projet à son installation","nodes":[{"id":"project","title":"Projet du catalogue","description":"Ouvre la fiche d’un projet et identifie l’action proposée.","x":0,"y":160,"outputs":[{"id":"app","label":"Application vérifiée","type":"exec"},{"id":"source","label":"Bibliothèque / SDK","type":"exec"},{"id":"legacy","label":"Ancien paquet Windows","type":"exec"}],"link":"doc:catalog#search"},{"id":"installer","title":"CyInstaller","description":"Installe ou actualise une application dotée d’une publication vérifiée pour ta plateforme.","x":340,"y":0,"inputs":[{"id":"in","label":"Application","type":"exec"}],"link":"doc:updates#install"},{"id":"git","title":"Sources Git","description":"Clone une bibliothèque ou avance une copie propre en fast-forward.","x":340,"y":180,"inputs":[{"id":"in","label":"Projet source","type":"exec"}],"link":"doc:updates#git-sources"},{"id":"legacy","title":"File CyHub","description":"Met en file les anciens paquets Windows compatibles ; le service facultatif gère les installations partagées.","x":340,"y":360,"inputs":[{"id":"in","label":"Ancien paquet","type":"exec"}],"link":"doc:updates#legacy"}],"links":[{"from":["project","app"],"to":["installer","in"]},{"from":["project","source"],"to":["git","in"]},{"from":["project","legacy"],"to":["legacy","in"]}]}
```

## Trouver les applications installées {#detect}

CyHub lit les enregistrements CyInstaller sous Windows et Linux, y compris ceux créés par un setup hors ligne. Sous Windows, il consulte aussi les applications enregistrées, les raccourcis et les dossiers d’installation courants. La vue **Applications installées** affiche les projets retrouvés et leur source.

Utilise **Relancer la détection** après avoir installé ou supprimé une application. Pour une application portable rangée dans un autre dossier, crée un raccourci vers son exécutable dans le menu Démarrer ou sur le Bureau. L’application peut apparaître avec la mention **Version inconnue** si Windows ne fournit aucune version exploitable.

## Vérifier les versions {#check}

CyInstaller recherche les mises à jour vérifiées des applications qu’il gère. Règle le contrôle au démarrage dans **Paramètres**, clique sur **Vérifier les mises à jour** pour les projets installés ou sur **Vérifier avec CyInstaller** dans une fiche. Les autres applications compatibles peuvent toujours afficher leur publication GitHub.

Les vérifications respectent les limites de l’API GitHub. Le catalogue fourni contient des dépôts GitHub publics.

## Installer ou mettre à jour {#install}

Pour une application dotée d’un manifeste, choisis **Installer avec CyInstaller** ou **Mettre à jour avec CyInstaller**. L’installation en ligne nécessite une publication vérifiée adaptée à ta plateforme. Tu peux aussi lancer le setup hors ligne de l’éditeur puis cliquer sur **Relancer la détection**.

### Première application gérée {#signed-app}

Prépare une installation de CyHub gérée par CyInstaller et une connexion réseau. L’application choisie doit proposer une publication vérifiée pour ta plateforme.

```steps
{"items":[{"title":"Ouvrir l’assistant","body":"Choisis **Installer avec CyInstaller** sur la fiche de l’application et examine l’installation dans son assistant.","result":"CyInstaller affiche l’application choisie et les options d’installation.","troubleshooting":"Si le manifeste ou le paquet vérifié est absent, consulte [l’installation indisponible](doc:troubleshooting#install)."},{"title":"Installer et détecter","body":"Valide l’installation dans CyInstaller. Reviens dans **Applications installées** de CyHub et utilise **Relancer la détection**.","result":"L’application apparaît avec son installation CyInstaller et sa version."},{"title":"Vérifier et ouvrir","body":"Utilise **Vérifier avec CyInstaller**. Si une mise à jour est proposée, choisis **Mettre à jour avec CyInstaller** et termine l’assistant. Utilise **Ouvrir l’application** pour lancer l’installation.","result":"Après une détection, la fiche indique la version installée et ouvre cette installation."}]}
```

## Anciens paquets Windows {#legacy}

**Installer la sélection** reste disponible pour les anciens paquets Windows compatibles. Coche-les et utilise l’action de la barre pour les mettre en file. [CyHub Updater](doc:installation#service) peut gérer leurs installations partagées. Cette file est distincte de l’assistant CyInstaller.

## Récupérer les sources des bibliothèques {#git-sources}

Choisis **Ouvrir le dépôt** pour visiter GitHub. Si Git est installé, **Cloner avec Git** crée une copie sous le dossier de données utilisateur de CyHub. **Vérifier le dépôt Git distant** compare les commits. **Mettre à jour la copie Git** avance uniquement en fast-forward sur une copie propre.

Après le clonage, utilise **Ouvrir le dossier** pour consulter la copie dans `Sources/<identifiant-projet>`. Les contrôles Git comparent des commits, pas des numéros de version d’application. Enregistre tes modifications dans un commit ou un stash avant une mise à jour ; si la branche a divergé ou ne suit plus `origin`, résous la situation avec tes outils Git. Voir le [dépannage Git](doc:troubleshooting#git).

## Configurer Vidz Extracteur {#browser-extension}

Ouvre la fiche **Vidz Extracteur** et choisis ton navigateur. CyHub télécharge le paquet GitHub adapté, vérifie son SHA-256 et ouvre le gestionnaire d’extensions du navigateur installé. Le bouton de copie permet de coller le chemin préparé dans la boîte de dialogue du navigateur.

- **Chrome et Edge.** Active le **Mode développeur**, clique sur **Charger l’extension non empaquetée** et sélectionne le dossier préparé par CyHub.
- **Firefox.** Dans **Ce Firefox**, clique sur **Charger un module complémentaire temporaire** et sélectionne le XPI préparé. Le XPI actuel est non vérifié et reste chargé jusqu’au redémarrage de Firefox.

Sur les autres plateformes, télécharge le paquet depuis la [publication Vidz Extracteur](https://github.com/MrMybal/VidzExtractor/releases/latest).
