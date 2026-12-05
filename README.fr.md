<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="Documentation/Documentation.html#/fr/overview">Manuel hors ligne</a><br>
      <a href="https://github.com/MrMybal/CyHub">Dépôt GitHub</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle"><img src="assets/icons/cyhub.png" width="112" alt="CyHub"></td>
    <td width="300" align="right" valign="top">
      <p><a href="LICENSE"><strong>GNU GPL v3</strong></a></p>
      <p><sub>Version</sub><br><a href="VERSION.fr.md"><strong>0.4.3</strong></a><br><strong>EN DÉVELOPPEMENT</strong></p>
      <p><a href="https://github.com/MrMybal/CyHub/releases/tag/v0.4.3"><strong>Préversion Windows / Linux x64</strong></a></p>
    </td>
  </tr>
</table>

<h1 align="center">CyHub</h1>

CyHub rassemble les applications, bibliothèques, SDK et extensions de l’écosystème Cy dans un catalogue de bureau. Recherche un projet, consulte sa dernière publication GitHub et ouvre son guide MCP depuis la même fiche.

> **EN DÉVELOPPEMENT · 0.4.3**
>
> Les préversions Windows et Linux x64 incluent le bureau, le serveur MCP et le manuel hors ligne. Windows inclut aussi le service des anciens paquets. Voir les [notes de version et limites](VERSION.fr.md).

[![Catalogue CyHub en mode Cartes, avec les descriptions des projets et la barre d’actions](Documentation/DocData/assets/catalogue.png)](Documentation/DocData/assets/catalogue.png)

## Le catalogue CyHub

- **62 projets GitHub publics** regroupés par type, avec descriptions, icônes disponibles et liens vers les dépôts.
- Passe de la **Liste** aux **Cartes**. Les fiches affichent la description GitHub, le README, les images de vitrine disponibles et les notes de version.
- **Applications installées** lit les enregistrements CyInstaller sous Windows et Linux, et détecte aussi les installations Windows classiques. **Mises à jour** passe par CyInstaller pour les applications gérées et par Git pour les copies des bibliothèques.
- Coche plusieurs paquets compatibles et clique sur **Installer la sélection** pour les ajouter à la file. Les plugins Unreal et VR ont leurs propres rubriques de téléchargement.
- **33 skills MCP** à lire ou copier dans CyHub. CyMCPSDK 0.8.0 expose le catalogue, les vérifications de version et les guides par découverte à la demande en stdio et HTTP local, avec grep natif des résultats et Code Mode embarqué activé par défaut. **Free** est le profil HTTP par défaut. [Profils MCP locaux](Documentation/Documentation.html#/fr/mcp/local)
- **Vidz Extracteur** se configure depuis sa fiche pour Chrome, Edge et Firefox. [Guide de l’extension](Documentation/Documentation.html#/fr/updates/browser-extension)

### Applications recommandées

[CyMCPHub](https://github.com/MrMybal/CyMCPHub) regroupe les skills, serveurs MCP, outils CLI et SDK dans un même espace. Clique sur **Installer CyMCPHub** pour ouvrir CyInstaller lorsque le paquet vérifié de ta plateforme est publié.

Ouvre CyMCPHub depuis la barre d’actions de CyHub pour charger la source MCP **CyHub**. Dans CyMCPHub, sélectionne ce connecteur et choisis **Skills → Collecter les skills du connecteur** pour ajouter les guides à sa bibliothèque. [Guide CyMCPHub](Documentation/Documentation.html#/fr/mcp/companion)

**CyModelHub** gère une bibliothèque locale de modèles IA. Les applications compatibles retrouvent et réutilisent les mêmes fichiers. Installe-le ou mets-le à jour via CyInstaller lorsque sa publication vérifiée est disponible. [Guide CyModelHub](Documentation/Documentation.html#/fr/mcp/modelhub)

---

## Installation

CyHub 0.4.3 utilise le **mode GitHub** : HTTPS et empreintes SHA-256, sans signature cryptographique d’éditeur. Voir les [copies portables, paquets Debian et migration de confiance](Documentation/Documentation.html#/fr/installation/github-mode).

Commence par le [tutoriel du premier projet](Documentation/Documentation.html#/fr/quickstart). Le [guide de dépannage](Documentation/Documentation.html#/fr/troubleshooting) couvre le démarrage, la détection, les paquets, Git et les connexions MCP.

Lance le `*-win-x64-setup.exe` de la publication CyHub pour une installation Windows gérée par CyInstaller. Le setup permet une installation par compte ou pour tous les utilisateurs. Pour une copie portable, extrais le `*-portable.zip` complet avec son updater et son profil `UserData`. La distribution Windows inclut les fichiers du [runtime Microsoft Visual C++ x64](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist).

Les setups Windows et Linux `.run` proposent un dossier nommé **CyHub** et permettent de choisir un autre emplacement avec les permissions nécessaires. Program Files est facultatif. Les installations existantes gardent leur emplacement enregistré ; voir le [changement d’emplacement et la migration pris en charge](Documentation/Documentation.html#/fr/installation/migration). Le `.deb` natif conserve `/opt/mrmybal.cyhub`.

Sous Linux x64, exécute `chmod +x CyHub-0.4.3-linux-x64-setup.run`, puis `./CyHub-0.4.3-linux-x64-setup.run`. CyInstaller ajoute CyHub au menu des applications et installe par défaut pour ton compte.

CyHub démarre en anglais. **Settings → Language → Français** permet de changer de langue. Les **Paramètres** mémorisent aussi le dossier de téléchargement et le contrôle GitHub au démarrage. **Aide** et **F1** ouvrent le manuel local.

Sous Windows, CyHub démarre par défaut dans la zone de notification à l’ouverture de session. Les deux options se règlent dans **Paramètres**. CyHub envoie une notification quand il trouve une version plus récente de lui-même ou d’une application installée. [Démarrage et zone de notification](Documentation/Documentation.html#/fr/installation/tray)

Dans une installation gérée ou une copie portable complète, **Vérifier CyHub** demande au moteur une mise à jour GitHub vérifiée. **Mettre à jour CyHub** ouvre CyInstaller. CyHub continue de tourner jusqu’à l’acceptation de la mise à jour. Pour migrer une installation Inno Setup ou une ancienne archive non gérée, quitte l’application et suis les [instructions de mise à jour et migration](Documentation/Documentation.html#/fr/installation/upgrade).

Pour une application dont le catalogue contient le manifeste, utilise **Installer avec CyInstaller** ou **Mettre à jour avec CyInstaller**. Une première installation en ligne nécessite une publication vérifiée adaptée à la plateforme. CyHub reconnaît aussi les applications déjà installées par CyInstaller, y compris depuis un setup hors ligne.

Les fiches des bibliothèques et SDK renvoient à leur dépôt GitHub. Si Git est installé, **Cloner avec Git** crée une copie dans `Sources`, sous le dossier de données utilisateur de CyHub. **Vérifier le dépôt Git distant** compare les commits de la branche suivie. **Mettre à jour la copie Git** avance uniquement en fast-forward sur une copie propre.

## Sources et compilation

Prépare Git, CMake 3.24+, Visual Studio 2022 avec les outils C++ x64 et les fichiers de développement libcurl. Indique `CURL_ROOT` à la configuration si CMake ne trouve pas libcurl. Exécute ces commandes depuis la racine du dépôt.

```powershell
cmake -S . -B build/windows -G "Visual Studio 17 2022" -A x64
cmake --build build/windows --config Release --parallel
ctest --test-dir build/windows -C Release --output-on-failure
cmake --install build/windows --config Release --prefix dist/CyHub --component CyHub
Compress-Archive -Path dist/CyHub -DestinationPath dist/CyHub-windows-x64.zip -Force
```

Le même projet peut être compilé avec Ninja depuis **x64 Native Tools for VS 2022**. Utilise `-G Ninja -DCMAKE_BUILD_TYPE=Release` pour la configuration. CMake préfère le dépôt CyMCPSDK 0.8.0 voisin à la révision `721df76` (avec correction des délais HTTP sous charge parallèle) et récupère cette révision sur GitHub si nécessaire. Les variables `FETCHCONTENT_SOURCE_DIR_CYUI`, `FETCHCONTENT_SOURCE_DIR_CYMCPSDK`, `FETCHCONTENT_SOURCE_DIR_SDL3` et `FETCHCONTENT_SOURCE_DIR_MINIZ` permettent de choisir des sources locales.

Code Mode est compilé et activé par défaut, avec l’index documentaire à la demande. Les documents ne sont chargés que sur demande. Un éventuel `mcp.json` à côté de l’exécutable permet de définir `code_mode:false` ou `documentation:{"enabled":false}`. Compile avec `-DCYMCP_BUILD_CODE_MODE=OFF` pour omettre l’interpréteur. `-DCYMCP_ENABLE_INSIGHT=ON` active le runtime de traces partagé optionnel ; définis `CYHUB_TRACE_FILE` pour capturer. Consulte [la configuration, les exemples et les vérifications](Docs/MCPIntegration.md). Les clients CLI externes utilisent leur connexion MCP native ; le connecteur CyMCPHub généré utilise `--legacy-tools` pour conserver sa collecte de skills.

Utilise le moteur CyInstaller officiel de la plateforme ciblée. Vérifie l’empreinte de son archive avec `.cyinstaller/engine.lock.json` avant extraction ; les scripts contrôlent aussi celles de la CLI et de l’interface. Cette distribution déclare `signing.mode: github`, sans clé ni commande de signature.

```powershell
./scripts/Build-CyHubInstaller.ps1 -BuildDirectory build/windows -CyInstall build/tools/cyinstall-win-x64/cyinstall.exe -OutputDirectory dist/cyinstaller/0.4.3/windows
```

Les utilisateurs portables doivent recevoir les archives portables complètes. Ne fabrique pas de dossier `_cyinstall/` dans un payload. Voir la [préparation des releases](.cyinstaller/README.md) pour fusionner les plateformes et migrer les anciens builds Ed25519.

### Linux x64

Prépare un compilateur C++20, CMake 3.24+, Ninja, Git et les fichiers de développement libcurl. Installe les bibliothèques d’affichage de ta distribution. [Dépendances Linux de SDL3](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)

```sh
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux --parallel
ctest --test-dir build/linux --output-on-failure
bash scripts/Build-CyHubInstaller.sh build/linux build/tools/cyinstall-linux-x64/cyinstall \
  dist/cyinstaller/0.4.3/linux
```

Utilise ensemble le moteur Linux vérifié et son interface. Définis `CYINSTALLER_SOURCES` si ses sources de licences sont ailleurs. Ne fournis un précédent `update.json` que pour une release compatible en mode GitHub.

---

## Licences

CyHub est sous [licence publique générale GNU version 3](LICENSE) (`GPL-3.0-only`).

Les composants intégrés conservent leurs licences. Le paquet distribue les notices dans `licenses/`, et le lecteur CyDoc fournit la sienne dans `Documentation/DocData/`.

| Composant | Licence | Utilisation |
| --- | --- | --- |
| [CyUI](https://github.com/MrMybal/CyUI) et [Dear ImGui](https://github.com/ocornut/imgui) | MIT | Interface et rendu des widgets. |
| [SDL3](https://github.com/libsdl-org/SDL) | zlib | Fenêtre, entrées et moteur de rendu. |
| [CyMCPSDK](https://github.com/MrMybal/CyMCPSDK), [nlohmann/json](https://github.com/nlohmann/json) et [cpp-httplib](https://github.com/yhirose/cpp-httplib) | MIT | Catalogue JSON, transport HTTPS et serveur MCP. |
| [libcurl](https://curl.se/libcurl/) | curl | Client HTTPS utilisé par CyMCPSDK. |
| [QuickJS-NG](https://github.com/quickjs-ng/quickjs) / [CyInsightLib](https://github.com/MrMybal/CyInsightLib) | MIT | Code Mode embarqué / runtime de profilage partagé, optionnels. |
| [CyInstaller](https://github.com/MrMybal/CyInstaller) | MIT | Installation de CyHub, mises à jour vérifiées et retour arrière. |
| [miniz](https://github.com/richgel999/miniz) et [PicoSHA2](https://github.com/okdshin/PicoSHA2) | MIT | Extraction ZIP et vérification SHA-256 sous Windows. |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc/tree/9837f81) | MIT | Manuel HTML bilingue hors ligne, schémas et graphe des parcours. |
| [CyMCPHub](https://github.com/MrMybal/CyMCPHub) | GPL-3.0-only | Application complémentaire installée séparément via CyInstaller. |

## Références

- [Manuel CyHub en français](Documentation/Documentation.html#/fr/overview)
- [Premier projet](Documentation/Documentation.html#/fr/quickstart)
- [Installations et mises à jour](Documentation/Documentation.html#/fr/updates/workflow)
- [Dépannage](Documentation/Documentation.html#/fr/troubleshooting)
- [Notes de version](VERSION.fr.md)
- [Dépôt CyHub](https://github.com/MrMybal/CyHub)

<details>
<summary>AI Usage</summary>

[Guide pour agents](Documentation/DocAI.md) · [Skills des projets](skills/)

</details>
