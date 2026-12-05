# CyHub 0.4.3

[English](VERSION.md) · [README](README.fr.md)

**Statut :** En développement. Préversion Windows x64 et Linux x64.

[Téléchargements](https://github.com/MrMybal/CyHub/releases/tag/v0.4.3)

## Changements

- CyMCPSDK 0.8.0 avec découverte à la demande, nombres de fonctions par catégorie et grep natif paginé des résultats.
- Code Mode embarqué activé par défaut : enchaîner les API en lecture seule dans l’application et renvoyer les résultats choisis, sans Node.js ni runtime auxiliaire.
- Index documentaire activé par défaut, avec lecture MCP explicite et différée du guide IA et du manuel CyDoc bilingue complet.
- Configuration d’exécution et compilation sans interpréteur conservées. La collecte de skills CyMCPHub utilise le MCP natif de compatibilité.
- Traces CyInsight partagées optionnelles, noms statiques et absence de contenu applicatif dans les captures.
- Binaires Windows/Linux recompilés localement, documentation actualisée, installateurs complets, archives portables et paquet Debian Linux.

Les installations 0.4.2 en mode GitHub passent normalement à la nouvelle version par CyInstaller en conservant les chemins d’installation et de données. Le moteur CyInstaller 0.1.1 vérifié conserve le mode GitHub.

## Migration et limites

Une ancienne installation Ed25519/racine refuse un retour ordinaire au mode GitHub. Sauvegarde les données, désinstalle l’ancienne installation en conservant configuration/données, puis utilise le nouveau setup hors ligne. Voir le [guide complet](Documentation/Documentation.html#/fr/installation/github-mode). Les anciens ZIP portables non gérés nécessitent une nouvelle extraction portable et le transfert explicite des réglages/données souhaités.

Les contrôles en ligne exigent des assets publics et respectent les limites GitHub. La détection des installations Windows et l’ancien service restent propres à Windows. Le `.deb` utilise APT sur un paquet local vérifié ; aucun dépôt APT éditeur n’est configuré. Les builds ciblent Windows x64 et Linux x64 compatible Ubuntu 24.04 ; macOS et ARM ne sont pas distribués.
