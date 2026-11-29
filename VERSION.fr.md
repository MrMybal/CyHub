# CyHub 0.4.2

[English](VERSION.md) · [README](README.fr.md)

**Statut :** En développement. Préversion Windows x64 et Linux x64.

[Téléchargements](https://github.com/MrMybal/CyHub/releases/tag/v0.4.2)

## Changements

- CyInstaller 0.1.0 en mode GitHub explicite : dépôt public, HTTPS et empreintes SHA-256, sans signature ni clé d’éditeur.
- Setup Windows hors ligne et archive portable complète ; `.run`, `.deb` local et archive portable complète Linux. Les payloads portables et moteurs correspondants accompagnent la release.
- Les réglages, téléchargements et copies de sources portables restent sous `UserData` dans chaque copie. Son updater local fonctionne après déplacement du dossier complet et préserve les données pendant les mises à jour et retours arrière.
- Instances portables Windows et réglages installés séparés ; les copies portables n’enregistrent pas de lancement à l’ouverture de session.
- Catalogue de 62 projets, dont 31 déclarations d’applications CyInstaller publiées et les applications CyTools ; manifeste CyMCPHub 0.3.5 et paquets Windows/Linux actualisés.
- Le paquetage 0.4.2 corrigé propose le dossier CyHub et conserve le choix de l’emplacement, avec les mêmes binaires natifs validés. Les installations existantes gardent leur chemin enregistré.
- Manuel bilingue CyDoc 0.2.0, tutoriel du premier projet, dépannage, schéma MCP et graphe des parcours d’installation.
- MCP local HTTP/stdio, zone de notification Windows et ancien service de paquets conservés.

## Migration et limites

Une ancienne installation Ed25519/racine refuse un retour ordinaire au mode GitHub. Sauvegarde les données, désinstalle l’ancienne installation en conservant configuration/données, puis utilise le nouveau setup hors ligne. Voir le [guide complet](Documentation/Documentation.html#/fr/installation/github-mode). Les anciens ZIP portables non gérés nécessitent une nouvelle extraction portable et le transfert explicite des réglages/données souhaités.

Les contrôles en ligne exigent des assets publics et respectent les limites GitHub. La détection des installations Windows et l’ancien service restent propres à Windows. Le `.deb` utilise APT sur un paquet local vérifié ; aucun dépôt APT éditeur n’est configuré. Les builds ciblent Windows x64 et Linux x64 compatible Ubuntu 24.04 ; macOS et ARM ne sont pas distribués.
