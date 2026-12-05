---
id: installation
title: Installation
description: Installer CyHub, régler ses préférences et gérer ses mises à jour sous Windows ou Linux.
section: Guide utilisateur
parent: overview
order: 2
previous: quickstart
next: catalog
sourceRevision: 13
---

## Ouvrir CyHub {#launch}

Télécharge le setup de ton système depuis les [publications CyHub](https://github.com/MrMybal/CyHub/releases). Choisis le setup Windows x64 hors ligne ou le paquet Linux x64 `.run` lorsqu’il est proposé pour cette version.

```steps
{"items":[{"title":"Installer sous Windows","body":"Lance `*-win-x64-setup.exe` et choisis une installation pour ton compte ou pour tous les utilisateurs. Ouvre **CyHub** depuis le menu Démarrer.","result":"Le catalogue s’ouvre. CyInstaller a enregistré cette installation pour les mises à jour vérifiées.","troubleshooting":"Si l’application ne s’ouvre pas, vérifie le runtime ci-dessous et le [guide de démarrage](doc:troubleshooting#startup)."},{"title":"Choisir tes préférences","body":"Ouvre **Settings → Language → Français**. Les **Paramètres** permettent aussi de choisir le dossier de téléchargement et le contrôle des versions au démarrage.","result":"L’interface utilise la langue choisie et conserve ce réglage après un redémarrage."}]}
```

Le dossier d’installation proposé s’appelle **CyHub**. Les setups Windows et Linux `.run` permettent de choisir un autre dossier ou parent, avec les permissions nécessaires au périmètre choisi ; Program Files n’est pas obligatoire. Le `.deb` natif garde son emplacement contrôlé par le paquet sous `/opt/mrmybal.cyhub`.

L’application utilise le [runtime Microsoft Visual C++ x64](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist). Pour travailler en mode portable, choisis le **ZIP portable complet** décrit ci-dessous. La distribution Windows inclut les fichiers du runtime Microsoft C++. Le setup hors ligne installe le moteur CyInstaller et enregistre CyHub pour les mises à jour vérifiées.

## Linux x64 {#linux}

Rends le setup téléchargé exécutable, puis lance-le depuis un terminal :

```sh
chmod +x CyHub-0.4.3-linux-x64-setup.run
./CyHub-0.4.3-linux-x64-setup.run
```

CyInstaller utilise ton compte par défaut et ajoute CyHub au menu des applications. Ouvre-le depuis ce menu. Adapte le nom du fichier à ton téléchargement s’il diffère. La zone de notification et le service CyHub Updater décrits ci-dessous concernent Windows.

## Zone de notification et ouverture de session {#tray}

CyHub démarre dans la zone de notification à l’ouverture de ta session Windows. Le menu de l’icône propose **Ouvrir CyHub**, **Masquer CyHub** et **Quitter CyHub**. Dans **Paramètres**, tu peux désactiver l’icône ou le lancement automatique, et choisir si fermer la fenêtre laisse CyHub actif.

Quand le contrôle automatique est activé, CyHub demande à CyInstaller de vérifier sa propre version et consulte GitHub pour les applications du catalogue. Il envoie une notification la première fois qu’il trouve une version plus récente. Clique sur la notification Windows pour ouvrir CyHub. Désactive le lancement automatique avant de déplacer ou de supprimer une copie portable.

## Service Windows facultatif pour les anciens paquets {#service}

CyHub Updater est le service Windows facultatif pour les anciens paquets partagés du catalogue. Il n’est pas nécessaire aux mises à jour de CyHub ou d’autres applications gérées par CyInstaller. Pour installer ce service depuis un paquet contenant les scripts, exécute `Install-CyHub.ps1` dans une fenêtre PowerShell x64 ouverte en administrateur.

La barre latérale affiche **Service actif** quand CyHub Updater tourne. Le service utilise le compte Windows LocalService et poursuit une mise à jour demandée après la fermeture de la fenêtre.

Lance `Uninstall-CyHubService.ps1` en administrateur pour retirer le service. L’application, le catalogue et les versions gérées restent dans leurs dossiers existants.

## Mettre à jour CyHub lui-même {#upgrade}

Une installation CyHub 0.4.2 en mode GitHub peut passer normalement en 0.4.3 via CyInstaller, en conservant son dossier enregistré et les données utilisateur.

1. Clique sur **Vérifier CyHub** sous la version dans la barre latérale. CyInstaller vérifie les métadonnées vérifiées de la publication.
2. Clique sur **Mettre à jour CyHub** pour ouvrir CyInstaller. Il vérifie, installe et relance l’application après ton accord.
3. CyHub confirme le démarrage après son initialisation. CyInstaller peut proposer un retour arrière après des démarrages en échec.

**Résultat attendu :** CyHub se rouvre et affiche la nouvelle version dans sa barre latérale. Si **Obtenir l’installateur CyInstaller** remplace le bouton de vérification, suis les instructions de migration ci-dessous.

## Migrer depuis Inno Setup ou une copie portable {#migration}

Quitte l’ancien CyHub, y compris son instance dans la zone de notification. Sauvegarde ses réglages et fichiers utilisateur hors du dossier du programme. Si la destination normale **CyHub** est occupée par une installation Inno Setup, lance d’abord son désinstalleur vérifié en conservant configuration et données. Vérifie que la destination est disponible avant de lancer le setup CyInstaller hors ligne avec le même périmètre Windows. Préserve les fichiers utilisateur sans rapport ; ajouter un suffixe d’installateur ne résout pas une destination occupée.

CyHub continue d’utiliser ses dossiers Windows de préférences et de données. Sauvegarde tes entrées de catalogue personnalisées et tes données avant la migration. Les anciens fichiers du programme restent à leur emplacement. Garde le service CyHub Updater s’il gère des paquets partagés du catalogue.

Une installation CyInstaller existante garde son dossier enregistré, y compris un ancien emplacement `CyHub-CyInstaller`. Changer le dossier proposé ne la déplace pas. Pour changer son emplacement, sauvegarde les fichiers utilisateur, quitte CyHub, désinstalle **en conservant configuration et données**, attends la fin de la désinstallation, puis installe dans un dossier **CyHub** disponible avec le même périmètre et la même politique de confiance. Vérifie les réglages restaurés avant de retirer la sauvegarde. Ne renomme pas un dossier installé et ne modifie ni son reçu ni ses chemins de registre. Les copies portables complètes conservent le déplacement distinct décrit ci-dessous.

Les paquets 0.4.2 corrigés réutilisent les mêmes binaires et la même version applicative. Une recherche de mise à jour normale ne propose donc pas de version supérieure et ne déplace pas une installation existante. Pour adopter immédiatement le paquet corrigé, utilise la réinstallation contrôlée ci-dessus.

## Copies portables {#portable}

Extrais l’archive complète `CyHub-0.4.3-win-x64-portable.zip` ou `CyHub-0.4.3-linux-x64-portable.zip` dans son propre dossier. Lance `CyHub.exe` sous Windows ou `CyHub` sous Linux. Garde `_cyinstall/` et `CyInstallerUpdate` avec l’application. L’archive fournit ces fichiers et le reçu portable.

Les réglages se trouvent dans `UserData/config` ; les téléchargements, sources Git et données des projets gérés dans `UserData/data`. La copie utilise son propre updater et conserve ces dossiers pendant les mises à jour et retours arrière. Tu peux déplacer le dossier complet avant ou après une mise à jour. Une autre copie portable et une installation de CyHub gardent leurs propres réglages. Le lancement à l’ouverture de session Windows est réservé aux copies installées.

Utilise **Vérifier CyHub** et **Mettre à jour CyHub**, ou **CyInstallerUpdate** fourni, pour actualiser directement cette copie. Ferme normalement quand l’updater le demande ; choisir **Plus tard** dans sa fenêtre laisse CyHub actif. Après la relance, CyHub affiche la version précédente et confirme son initialisation réussie.

## Paquet Debian Linux {#debian}

Sous Ubuntu 24.04 x64 ou un système compatible, installe le paquet local téléchargé :

```sh
sudo apt install ./CyHub-0.4.3-linux-x64.deb
```

Aucun dépôt APT éditeur n’est ajouté. CyHub recherche et télécharge les mises à jour par son propre moteur CyInstaller ; l’application d’une mise à jour de paquet fait installer le `.deb` local vérifié par APT et demande les droits administrateur. Une installation `.run` garde son format d’installation CyInstaller existant.

## Mode GitHub et anciennes politiques de confiance {#github-mode}

CyHub 0.4.3 utilise le **mode GitHub** de CyInstaller : le dépôt public configuré, HTTPS et les empreintes SHA-256 assurent les contrôles de distribution. Cette release n’a ni signature d’éditeur ni clé de signature. Les applications du catalogue conservent la politique de confiance de leur éditeur.

Cette préversion suit le canal **beta**. Les réglages installés restent dans les dossiers AppData Windows ou le dossier de données XDG Linux existants. Une mise à jour ne les déplace pas dans un profil portable.

Une installation ayant adopté Ed25519 ou une autorité racine refuse une mise à jour ordinaire vers le mode GitHub. Cela concerne notamment les builds CyHub 0.4.1 Ed25519 distribués localement. Sauvegarde les réglages et données CyHub hors du dossier du programme, quitte CyHub et son instance dans la zone de notification, puis désinstalle cette ancienne installation **en conservant la configuration et les données**. Lance le nouveau setup hors ligne avec le même périmètre, dans un dossier vide. Vérifie les réglages avant de retirer la sauvegarde. Ne supprime ou modifie pas les enregistrements de confiance pour contourner le refus. Les anciennes copies Inno Setup suivent la migration vers un dossier distinct décrite plus haut.

Pour un ancien ZIP portable non géré, extrais la nouvelle archive portable dans un dossier distinct et copie seulement les réglages CyHub souhaités vers `UserData/config/settings.json`, et les fichiers de projets ou sources souhaités vers `UserData/data`. Garde l’ancienne copie jusqu’à vérification du résultat.
