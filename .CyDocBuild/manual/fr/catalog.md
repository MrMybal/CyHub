---
id: catalog
title: Catalogue
description: Rechercher par nom, description ou catégorie et ajouter des projets.
section: Guide utilisateur
parent: overview
order: 3
previous: installation
next: updates#detect
sourceRevision: 5
---

## Trouver un projet {#search}

Sélectionne **Projets** ou une catégorie et passe de la **Liste** aux **Cartes** dans la barre d’actions. Recherche un nom, une description ou un dépôt. La recherche parcourt les descriptions anglaises et françaises, même si tu saisis les mots sans accents.

Ouvre une fiche pour lire la description GitHub complète, le README, voir le lien de vitrine et les captures disponibles, puis consulter les notes de version. **Applications VR** regroupe les outils de bureau. **Plugins Unreal** et **Plugins VR** proposent les téléchargements des publications ou les archives des sources.

Choisis **Skills MCP** pour afficher les projets qui proposent un guide d’intégration. La fiche du projet permet de lire et de copier son guide. Voir [MCP et skills](doc:mcp).

## Choisir une vue {#views}

| Vue | Utilité |
| --- | --- |
| Projets ou une catégorie | Découvrir les projets, y compris ceux qui ne sont pas installés. |
| Applications installées | Consulter les installations détectées et **Relancer la détection** après un changement. |
| Mises à jour | Rechercher de nouvelles versions des projets installés. |
| Skills MCP | Retrouver les guides d’intégration fournis. |

L’action d’une fiche dépend du mode de distribution et de l’installation détectée. Une application avec manifeste vérifié utilise CyInstaller ; une bibliothèque ou un SDK utilise Git. Un lien vers un dépôt ne garantit pas la présence d’un paquet installable. Voir les [parcours d’installation](doc:updates#workflow).

## Ajouter un projet {#customize}

Ferme l’application et modifie `catalog.json` dans le paquet. Renseigne un `id` stable en minuscules, un `name`, une `category` et une `description`. Ajoute `descriptionEn` pour fournir la traduction anglaise. Pour GitHub, le champ `repo` prend la forme `propriétaire/dépôt`. Pour associer une icône, place un PNG nommé d’après l’identifiant du projet dans `assets/icons`. Pour associer un guide, renseigne `skill` avec son nom de dossier sous `skills`.

Pour un paquet Windows x64 géré, `windowsX64.asset` donne le nom du fichier publié. `windowsX64.entry` désigne le chemin de l’exécutable dans le ZIP ou le nom local de l’EXE portable ou du wheel. `{version}` est remplacé par la version tirée du tag. Active `includePrerelease` pour suivre les préversions.

Pour actualiser le catalogue utilisé par le service Windows, relance le script d’installation depuis le paquet contenant le catalogue modifié.
