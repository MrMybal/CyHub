---
id: overview
title: CyHub
description: Choisir un point de départ pour les projets, installations, mises à jour et guides MCP.
section: Guide utilisateur
order: 0
previous:
next: quickstart
sourceRevision: 6
---

CyHub rassemble les applications, bibliothèques, SDK et extensions dans un catalogue de bureau. Il aide à trouver un projet, consulter sa publication et choisir comment l’installer ou récupérer ses sources. Les skills MCP expliquent comment connecter les projets compatibles à un client IA.

## Premiers pas {#start}

- [Trouver ton premier projet, pas à pas](doc:quickstart).
- [Installer et ouvrir CyHub](doc:installation#launch).
- [Retrouver un projet et vérifier sa publication GitHub](doc:catalog#search).
- [Installer, mettre à jour et ouvrir un projet géré](doc:updates#install).
- [Connecter un client IA et trouver le skill d’un projet](doc:mcp#connect).
- [Résoudre un problème d’installation, de mise à jour ou de connexion](doc:troubleshooting).

## L’interface {#workspace}

La barre latérale sélectionne une catégorie ou une vue comme **Applications installées**, **Mises à jour** ou **Skills MCP**. La barre d’actions permet de passer de la **Liste** aux **Cartes** et de vérifier les versions. Sélectionne un projet pour ouvrir ses détails, ses actions et son guide MCP.

```image
{"id":"catalog","src":"assets/catalogue.png","alt":"Catalogue CyHub en mode Cartes avec les descriptions des projets et la barre d’actions","controls":"minimal"}
```

CyHub démarre en anglais. Choisis **Settings → Language → Français**. Ton choix est mémorisé pour le prochain démarrage.

Ouvre ce manuel avec **Aide** ou **F1**. Le manuel s’ouvre dans la langue sélectionnée.

## Choisir le bon parcours {#workflows}

| Tu souhaites… | Commence par… | Résultat |
| --- | --- | --- |
| Installer ou actualiser une application de bureau | [CyInstaller](doc:updates#install) | Un paquet vérifié est installé après validation de son assistant. |
| Travailler avec une bibliothèque ou un SDK | [Les sources Git](doc:updates#git-sources) | Une copie des sources est créée ou avancée sur sa branche suivie. |
| Installer un ancien paquet Windows compatible | [Les anciens paquets](doc:updates#legacy) | CyHub met le paquet en file ; le service Windows facultatif peut gérer les installations partagées. |
| Connecter des outils à un client IA | [MCP et skills](doc:mcp) | Le client peut consulter le catalogue et les guides des projets. |

Le catalogue est consultable localement. Les descriptions GitHub, contrôles de version, installations en ligne et opérations Git distantes nécessitent une connexion réseau. La lecture de ce manuel et des skills fournis n’en nécessite pas.

## Lire et parcourir ce manuel {#manual}

Utilise l’arbre des pages pour choisir un sujet et **Précédent / Suivant** pour suivre le parcours guidé. La recherche en haut de page, ou **Ctrl+K**, retrouve une tâche ou un message d’erreur. Changer la langue du manuel conserve la page et la rubrique courantes.

Agrandis les captures ou schémas dans le lecteur, puis appuie sur **Échap** pour revenir. Les schémas proposent aussi une explication textuelle. Le [graphe des parcours](doc:updates#workflow) possède une vue textuelle avec recherche ; active **Explorer le graphe** pour le déplacer ou le zoomer. **Mon espace** conserve les favoris et notes dans ce profil de navigateur.

## Licence {#license}

CyHub est sous licence GNU GPL version 3 (`GPL-3.0-only`) et est fourni sans garantie selon ses termes. Le paquet Windows contient le fichier `LICENSE` à côté de `CyHub.exe`. Les notices des composants intégrés se trouvent dans `licenses/` et `Documentation/DocData/`.
