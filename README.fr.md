<div align="center">

<img src="assets/branding/openofficetab.png" alt="Icône d’openOfficeTab" width="128" height="128">

# openOfficeTab

**Des onglets de documents façon navigateur pour Word, Excel et PowerPoint.**

Gratuit · Open source · C++ natif · Office de bureau pour Windows

[![Licence : MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Windows x64](https://img.shields.io/badge/platform-Windows%20x64-0078D4.svg)](#compatibilité)
[![Build](https://github.com/xlennart/openOfficeTab/actions/workflows/build.yml/badge.svg)](https://github.com/xlennart/openOfficeTab/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/xlennart/openOfficetab)](https://github.com/xlennart/openOfficeTab/releases/latest)

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · **Français** · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md)

**Version stable [0.4.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.4.0)** · Groupes d’onglets repliables à épingler et à rouvrir, et centre de gestion remanié. [Notes de version](docs/release-notes-v0.4.0.md)

[Télécharger](https://github.com/xlennart/openOfficeTab/releases/latest) · [Guide utilisateur](#guide-utilisateur) · [Historique des versions](#historique-des-versions) · [Signaler un problème](https://github.com/xlennart/openOfficeTab/issues) · [Développement](docs/development.md)

</div>

Les captures d’écran et la vidéo montrent l’interface anglaise. Les documents techniques sont principalement en chinois ou en anglais.

---

openOfficeTab ajoute une barre d’onglets de documents sous le ruban d’Office. Passez d’un document à l’autre d’un clic, faites glisser les onglets pour les réorganiser, gérez vos fichiers depuis le menu contextuel ou déplacez un document dans une fenêtre indépendante. Les documents et les invites d’enregistrement d’Office restent inchangés, sans aucune conversion de fichier.

Le complément, le programme d’installation, le centre de gestion et la fenêtre de mise à jour partagent la langue choisie. Vous pouvez aussi suivre la langue d’affichage de Windows. [Instructions d’installation en anglais](docs/installation.en.md)

[GitHub Releases](https://github.com/xlennart/openOfficeTab/releases/latest) · [Miroir CNB](https://cnb.cool/xlennart/openofficetab/-/releases)

Le programme d’installation et le centre de gestion restent en x64 ; les DLL pour Office 32 bits et 64 bits sont toutes deux incluses. Consultez les [notes d’architecture et de test](docs/office-x86.en.md) (en anglais).

Office 32 bits a été testé sous VMware avec Windows 11 Enterprise Evaluation LTSC build 26100 (64 bits) et Microsoft 365 Apps 16.0.20625.20254 (32 bits). Ce test ne couvre pas toutes les versions d’Office. Merci d’utiliser le [modèle de rapport de bogue](https://github.com/xlennart/openOfficeTab/issues/new?template=bug_report.yml), en indiquant les étapes de reproduction, la version et l’architecture (32/64 bits) d’Office ainsi que les diagnostics nettoyés exportés ; ajoutez une vidéo si c’est utile.

## Captures d’écran

Office et openOfficeTab en anglais, avec des fichiers d’exemple vierges. Les deux apparences d’onglets sont présentées : **Onglets intégrés** et **Onglets séparés**. Dépliez chaque comparaison pour voir l’autre apparence.

### Word · Accent bleu

Onglets intégrés, ruban du complément et menu de paramètres en anglais :

![Word avec onglets intégrés et menu de paramètres en anglais (interface en anglais)](docs/images/en/word-settings.png)

<details>
<summary>Comparaison : onglets séparés dans Word</summary>

![Word avec onglets séparés et un onglet sélectionné (interface en anglais)](docs/images/en/word-panel.png)

</details>

### Excel · Accent vert

Onglets intégrés avec un accent vert :

![Excel avec onglets de classeurs intégrés et accent vert (interface en anglais)](docs/images/en/excel-blended.png)

<details>
<summary>Comparaison : onglets séparés dans Excel</summary>

![Excel avec onglets séparés et un onglet sélectionné (interface en anglais)](docs/images/en/excel-panel.png)

</details>

### PowerPoint · Accent orange

Onglets intégrés avec un accent orange :

![PowerPoint avec onglets de présentations intégrés et accent orange (interface en anglais)](docs/images/en/powerpoint-blended.png)

<details>
<summary>Comparaison : onglets séparés dans PowerPoint</summary>

![PowerPoint avec onglets séparés et un onglet sélectionné (interface en anglais)](docs/images/en/powerpoint-panel.png)

</details>

Ces captures d’écran fournies par des utilisateurs montrent la version 0.1.7. Choisissez l’une ou l’autre apparence via **… → Apparence des onglets** ; l’arrière-plan clair par défaut pour les onglets intégrés est `#F0F0F0`. Le [README chinois](README.zh-CN.md#看看效果) propose des captures équivalentes de l’interface en chinois.

## Fonctionnalités

La version 0.2.3 intègre les modifications de la bêta de diagnostic. Le problème intermittent #5 n’a toujours pas de cause unique confirmée. Dans **À propos et mises à jour → Canal de mise à jour**, choisissez **Stable / Bêta** ; Stable est le canal par défaut et un changement de canal ne rétrograde jamais la version. [Journalisation](docs/diagnostic-logging.en.md) (en anglais).

| Fonctionnalité | Description |
| :--- | :--- |
| Onglets de documents | Cliquez pour changer de document, faites glisser pour réorganiser ; un `*` signale les documents non enregistrés. |
| Nouveaux documents et liste des documents | `+` crée un document, la flèche vers le bas affiche la liste des documents et `…` ouvre les paramètres. |
| Fermeture rapide | Fermez avec `×` ou avec le bouton central de la souris ; fermeture par double-clic en option. Fermer le dernier document quitte l’application s’il ne reste aucun autre document. Une annulation laisse le document ouvert. |
| Menu contextuel | Enregistrer, Enregistrer sous, renommer le fichier, fermer les autres onglets / ceux de gauche / ceux de droite / tous les onglets, et ouvrir le dossier contenant. |
| Fenêtres indépendantes | Sortez un document de son groupe d’onglets en conservant sa fenêtre d’origine, son fichier et ses modifications non enregistrées. |
| Plusieurs groupes d’onglets | Faites glisser un onglet à l’extérieur pour créer un groupe, déposez-le sur une autre barre d’onglets pour fusionner, ou choisissez un groupe cible dans le menu. |
| Groupes Office mixtes | Ajoutez manuellement des documents Word, Excel et PowerPoint au même groupe pour la session en cours. |
| Onglets redimensionnables | Faites glisser le bord droit d’un onglet pour le redimensionner entre 80 et 360 DIP. Choisissez une largeur par défaut fixe, adaptée au titre ou compressée. |
| Fermés récemment | Réouvrez jusqu’à 20 fichiers enregistrés par application ; un fichier déjà ouvert est activé au lieu d’être dupliqué. La liste peut être effacée à tout moment. |
| Préférences par fichier | Mémorise, d’un redémarrage à l’autre, la largeur d’onglet manuelle et la préférence de fenêtre indépendante de chaque fichier enregistré, avec des options de réinitialisation. |
| Langue de l’interface | Dix langues disponibles, avec un choix automatique selon la langue d’affichage de Windows. |
| Barre d’onglets latérale | Ancrez-la à gauche ou à droite et redimensionnez-la en faisant glisser son bord. La flèche ou un raccourci permet de la replier. Une option permet de l’afficher temporairement au survol du bord de la fenêtre. |
| Transfert des paramètres | Le centre de gestion permet d’exporter et d’importer les préférences de langue, d’apparence et de raccourcis dans un fichier JSON. |
| Synchronisation des paramètres | Synchronise la langue, le mode barre des tâches unique, le thème, la préférence de fermeture de fenêtre, l’apparence, la couleur et la largeur par défaut entre les instances d’Office en cours d’exécution. |
| Diagnostics et récupération | Inspectez le chargement, exportez des diagnostics nettoyés et récupérez onglets et fenêtres. Le programme d’installation peut inspecter et réparer l’enregistrement. |
| Verrouillage d’onglet | Empêche la fermeture accidentelle depuis la barre d’onglets. |
| Coordination des fenêtres | Conserve la taille et la position actuelles lors d’un changement de document au sein d’un groupe, y compris dans les dispositions en écran partagé. Le mode barre des tâches unique coordonne aussi le déplacement, le redimensionnement, l’agrandissement, la réduction et la restauration. Les fenêtres indépendantes et les autres groupes sont exclus. |
| Apparence | Onglets intégrés ou onglets séparés ; ligne d’accent en haut, en bas ou absente ; accents propres à chaque application et suivi du thème d’Office / de Windows. |

La commande Tout enregistrer et les fermetures en lot ne concernent que le groupe d’onglets actuel. Elles excluent les fenêtres indépendantes et les autres groupes. La fermeture du dernier onglet visible ne quitte pas Office s’il reste d’autres documents, des classeurs masqués ou des fenêtres en mode protégé.

## Installation

**WinGet (gestionnaire de packages Windows) :** l’identifiant du package openOfficeTab est `xlennart.openOfficeTab`. Enregistrez vos documents et quittez Word, Excel et PowerPoint avant l’installation ou la mise à jour. Exécutez la commande appropriée ci-dessous dès que le package est disponible dans votre source WinGet. Les versions WinGet peuvent être publiées après celles de GitHub Releases ; si le package ou la dernière version n’est pas encore disponible, utilisez l’installation manuelle ci-dessous.

```powershell
winget install --id xlennart.openOfficeTab -e
winget upgrade --id xlennart.openOfficeTab -e
```

**Installation manuelle :**

1. Téléchargez `openOfficetab-0.4.0-setup-x64.exe` depuis les [Releases](https://github.com/xlennart/openOfficeTab/releases/latest).
2. Enregistrez votre travail et quittez complètement Word, Excel et PowerPoint, y compris d’éventuelles anciennes instances en arrière-plan.
3. Lancez le programme d’installation, sélectionnez les composants, puis cliquez sur **Installer**.
4. Réouvrez un document Office. La barre d’onglets apparaît sous le ruban.

L’installation s’effectue par utilisateur Windows et ne nécessite pas de droits d’administrateur. Le programme d’installation ne ferme pas les fenêtres Office à votre place.

Vous pouvez aussi télécharger `openOfficetab-0.4.0-win-x64.zip`, extraire l’intégralité du package et exécuter `Install.cmd`. Le ZIP et l’EXE installent le même complément.

Les versions publiées incluent `SHA256SUMS.txt`. Le programme d’installation n’est pas signé numériquement ; vous pouvez vérifier sa somme de contrôle ou compiler depuis les sources.

```powershell
Get-FileHash .\openOfficetab-0.4.0-setup-x64.exe -Algorithm SHA256
```

### Désinstallation

Enregistrez votre travail et quittez les trois applications Office. Ouvrez le centre de gestion et sélectionnez **Diagnostics et réparation → Désinstaller**, ou exécutez `Uninstall.cmd` depuis le ZIP extrait. Les paramètres et les journaux sont conservés par défaut.

Pour supprimer aussi les paramètres, exécutez la commande suivante depuis le dossier du package extrait :

```powershell
powershell -NoProfile -File .\scripts\uninstall.ps1 -RemoveSettings
```

## Centre de gestion et diagnostics

Ouvrez **openOfficeTab → Paramètres et récupération → Centre de gestion** depuis le ruban, ou utilisez le raccourci du menu Démarrer. Le centre fournit l’état des composants, l’apparence, les diagnostics et la réparation, ainsi que les mises à jour. Le centre inclut l’intégralité de l’interface en anglais et en chinois.

Une recherche manuelle de mises à jour teste automatiquement les sources disponibles. Les métadonnées signées et le SHA-256 du programme d’installation sont vérifiés ; en cas d’échec de téléchargement, une autre source disponible peut être essayée. Le téléchargement et l’installation automatiques sont facultatifs, et l’installation attend la fermeture d’Office.

Dans la version 0.2.2, **Rechercher des mises à jour** ouvre une fenêtre distincte indiquant la nouvelle version et ses notes de version, ou **Vous êtes à jour**. Choisissez **Mettre à jour maintenant** pour télécharger, vérifier et installer. L’avertissement sur l’enregistrement du travail et la conservation des paramètres s’affiche directement ; si Office est en cours d’exécution, laissez la fenêtre de mise à jour ouverte et quittez Office pour poursuivre.

Si un problème se reproduit, choisissez **Diagnostics et réparation → Exporter les diagnostics et les journaux** pour exporter un rapport JSON, puis joignez-le à l’issue d’origine avec les étapes et l’heure approximative. La chronologie bornée consigne les opérations, les événements Office, les identités de fenêtres et d’onglets propres au processus, ainsi que les codes d’erreur. Les noms de documents, les chemins, le contenu, les valeurs de cellules, les comptes et les jetons sont exclus par défaut ; rien n’est envoyé automatiquement. Consultez la [journalisation des diagnostics](docs/diagnostic-logging.md) (en chinois). Les issues #4 et #5 ont été fermées après la version 0.2.3 faute de nouveaux retours ; leurs causes profondes restent non confirmées. Répondez avec de nouveaux éléments de reproduction pour demander leur réouverture.

## Guide utilisateur

Les instructions ci-dessous utilisent les libellés français de la version bêta.

### Choisir la langue de l’interface

Ouvrez **… → Paramètres des onglets → Langue** et choisissez **Français** ou **Suivre Windows (par défaut)**. Le mode automatique sélectionne la langue d’affichage de Windows parmi les dix langues disponibles. Les autres langues de Windows utilisent l’anglais. Le choix est enregistré et se synchronise entre les applications Office ouvertes. Les noms de fichiers, les chemins, le contenu des documents et les dialogues natifs d’Office et de Windows restent dans leur langue d’origine.

Dans les interfaces autres que le chinois simplifié, l’anglais et le français, certains textes peuvent être tronqués, mal coupés ou mal traduits. Indiquez la langue et la page ou le menu concernés. Une capture d’écran est bienvenue. [Signaler un problème](https://github.com/xlennart/openOfficeTab/issues/new/choose)

### Renommer un fichier

Faites un clic droit sur un onglet → **Renommer le fichier …**, ou utilisez le ruban openOfficeTab → **Renommer le fichier …** et saisissez un nom sans extension puis cliquez sur **Renommer**. Fermer la boîte de dialogue ou annuler n'enregistre ni ne modifie le fichier. Les onglets distants d'un groupe mixte doivent d'abord être activés dans l'application correspondante.

Les fichiers PowerPoint `.pptx` standards et stricts restent ouverts grâce à `Enregistrer sous` respectant le format. Le complément réserve la destination de manière atomique et empêche son remplacement, vérifie le chemin, l'identité et le format enregistrés, puis tente de supprimer le fichier d'origine. Si le fichier d'origine a été modifié ou est occupé, il est conservé avec un avertissement. Word, Excel et les autres formats PowerPoint enregistrent le document, le ferment, le renomment de manière atomique dans le même dossier sans écraser une cible existante, puis le réouvrent ; la réouverture réinitialise l'historique d'annulation. Les références externes vers l'ancien chemin doivent être mises à jour séparément.

### Utiliser une fenêtre indépendante

Faites un clic droit sur un onglet et sélectionnez **Afficher dans une fenêtre indépendante**. La fenêtre masque sa barre d’onglets, cesse de suivre le groupe et retrouve son propre bouton dans la barre des tâches. Le document n’est ni fermé ni réouvert.

Pour le réintégrer, sélectionnez **Rejoindre / déplacer vers un groupe** dans le ruban **openOfficeTab** et choisissez un groupe. Le ruban et le menu des onglets proposent également **Nouveau document indépendant**.

Les fichiers locaux enregistrés mémorisent ce choix d’un redémarrage à l’autre. Les documents non enregistrés le conservent en mémoire jusqu’à leur premier enregistrement. Si un fichier possède plusieurs vues d’édition, la vue sélectionnée est détachée ; le dernier choix explicite devient la valeur par défaut à la réouverture du fichier. L’appartenance à un groupe, elle, ne dure que pour la session en cours.

### Scinder et fusionner des groupes d’onglets

Faites glisser un onglet hors de la barre d’onglets pour créer une nouvelle fenêtre de groupe avec sa propre barre d’onglets. Déposez-le sur la barre d’onglets d’une autre fenêtre pour rejoindre ce groupe. Le menu contextuel propose aussi **Déplacer vers une nouvelle fenêtre de groupe d’onglets** et **Déplacer vers un groupe d’onglets …**.

Les groupes fonctionnent au sein d’une seule instance d’une seule application Office. Les déplacements entre processus et l’appartenance persistante à un groupe ne sont pas pris en charge. Une fenêtre indépendante n’a pas de barre d’onglets et doit rejoindre un groupe via le ruban.

### Redimensionner des onglets individuellement

Placez le pointeur sur le bord droit d’un onglet et faites glisser lorsque le curseur de redimensionnement horizontal apparaît. Seule la largeur de cet onglet change, sans le sélectionner, le fermer ni le déplacer. Appuyez sur Échap pour annuler.

Les largeurs manuelles sont enregistrées localement pour les fichiers enregistrés et restaurées à la réouverture. Un document non enregistré hérite de sa largeur actuelle lors du premier enregistrement, et Enregistrer sous reporte les préférences vers le nouveau chemin. **Largeur d’onglet par défaut …** s’applique aux onglets sans largeur manuelle.

Utilisez **Réinitialiser les paramètres d’onglet de ce fichier** pour effacer sa largeur et sa préférence de fenêtre indépendante. **Effacer les paramètres de fichiers mémorisés pour cette application** efface toutes les préférences de fichiers de l’application actuelle et réinitialise les largeurs d’onglets actuelles. Les fenêtres indépendantes existantes restent en place ; une réouverture applique le comportement de regroupement par défaut.

### Réouvrir des fichiers récemment fermés

Ouvrez **Fichiers récemment fermés …** depuis le ruban, le menu contextuel d’un onglet ou `…`. Chaque application mémorise jusqu’à 20 fichiers locaux enregistrés, y compris les chemins UNC accessibles. Un fichier déjà ouvert est activé ; les fichiers déplacés ou supprimés restent dans la liste avec une erreur si l’ouverture échoue.

Les fermetures annulées, les documents masqués qui restent ouverts et les autres vues d’un fichier ouvert ne sont pas considérés comme des fichiers fermés. Les documents non enregistrés relèvent de la récupération de documents d’Office. **Effacer les fichiers récemment fermés** vide la liste. Cet historique conserve des chemins, pas le contenu des documents ni les modifications non enregistrées, et ne constitue pas une sauvegarde.

### Changer d’onglet en écran partagé

Lorsque vous placez une fenêtre Office d’un côté de l’écran, le changement de document depuis sa barre d’onglets transfère la taille et la position actuelles de cette fenêtre au document cible. En mode barre des tâches unique, le déplacement, le redimensionnement, l’agrandissement, la réduction et la restauration sont également répercutés au sein du groupe. Les fenêtres indépendantes et les autres groupes conservent leur propre disposition.

Office conserve ses fenêtres de documents natives. Pendant le déplacement et le redimensionnement, le complément masque temporairement les fenêtres d’arrière-plan du même groupe, puis les aligne avant de restaurer leur apparence. Les mises à jour sont regroupées en dehors des rappels de mise en page d’Office. **Restaurer la disposition des fenêtres** rétablit les dispositions modifiées par le complément tout en préservant les changements manuels ultérieurs.

Le mode barre des tâches unique est activé par défaut pour les nouvelles configurations, persiste d’un redémarrage à l’autre et se synchronise entre les instances en cours d’exécution ; un choix explicite de le désactiver est conservé. Chaque groupe conserve le bouton de la barre des tâches du document actif, tandis que les fenêtres indépendantes gardent le leur. Masquer la barre d’onglets rétablit les autres boutons. La récupération ne désactive pas ce paramètre. La coordination est limitée au processus actuel ; elle ne fusionne pas les processus Office et ne modifie pas la liste Alt+Tab de Windows.

### Fermer depuis la barre de titre de la fenêtre

Lorsque le mode barre des tâches unique est activé et que plusieurs onglets sont ouverts, le `×` de la fenêtre ou Alt+F4 demande s’il faut **Fermer le document**, **Fermer le groupe** ou **Annuler**. Vous pouvez cocher **Mémoriser mon choix** et revenir à une demande systématique sous **Paramètres des onglets → Lors d’un clic sur le bouton de fermeture de la fenêtre**.

La fermeture d’un groupe exclut les fenêtres indépendantes et les autres groupes. Les invites d’enregistrement d’Office restent actives ; annuler une invite d’enregistrement interrompt les fermetures restantes. La fermeture du dernier document ne quitte l’application que s’il ne reste aucun autre document ni fenêtre en mode protégé. Le `×` d’un onglet ne ferme que cet onglet.

### Personnaliser l’apparence

Ouvrez **… → Apparence des onglets** :

- **Onglets intégrés** : fond clair #F0F0F0, sans panneau blanc distinct ni ombre. Le cadre extérieur conserve ses coins arrondis et ses marges latérales de 8 DIP, alignées sur le ruban. L’onglet sélectionné se prolonge visuellement vers la zone du document, y compris lorsque la barre est positionnée en bas. Un fond superposé assure une transition visuelle plus douce avec le ruban natif, uniquement dans les dispositions reconnues.
- **Onglets séparés** : les onglets sont affichés dans un panneau blanc distinct. L’onglet sélectionné se distingue des autres par un fond gris.
- **Ligne d’accentuation** : peut être affichée en haut ou en bas de la barre d’onglets, ou être désactivée. Sa couleur est propre à chaque application : bleu pour Word, vert pour Excel et orange pour PowerPoint. 

Par défaut, les onglets sont intégrés à l’application et la ligne d’accentuation est placée en haut. Le thème suit celui d’Office, sauf lorsque ce dernier est configuré pour utiliser les paramètres de Windows : dans ce cas, le thème suit également celui du système. Le paramètre **Thème** permet aussi de choisir explicitement entre **clair**, **sombre** et **suivre Windows**. Avec le thème Office Noir, le fond de la barre d’onglets intégrés et la jonction supérieure adoptent la couleur #262626. Le thème Gris foncé utilise une palette de couleurs plus sombres, assortie à l'interface. Les variantes sombres des onglets intégrés sont conçues pour s'harmoniser avec le ruban sombre. Le séparateur inférieur est conservé afin de maintenir une délimitation visuelle entre la barre d'onglets et la zone du document.

Pour personnaliser le fond de la barre, sélectionnez **Couleur de la barre d’onglets …**, puis saisissez un code couleur au format #RRGGBB ou choisissez une couleur dans la palette. Cette personnalisation est également disponible avec les onglets séparés. L'option **Rétablir la couleur par défaut** permet de retrouver la couleur initiale correspondant au style choisi : #F0F0F0 pour les onglets intégrés et le blanc pour les onglets séparés. Le mode sombre et le contraste élevé de Windows restent prioritaires et peuvent donc remplacer les couleurs personnalisées. Si vous annulez la modification, les paramètres précédents sont conservés.

Les changements d’apparence sont appliqués directement aux éléments visuels du complément, sans nécessiter la reconstruction des volets d’Office. Les autres instances en cours d’exécution reçoivent normalement les changements en moins d’une seconde, ou plus tard si Office est occupé ou affiche une boîte de dialogue modale.

### Définir une largeur par défaut

Utilisez **… → Largeur d’onglet par défaut …** ou **Largeur des onglets** dans le ruban pour définir une valeur de 80 à 360 DIP. Les largeurs s’adaptent à l’affichage ; les modes « adapté au titre » et « compressé » utilisent la valeur comme limite supérieure. Annuler laisse les paramètres inchangés.

**Onglets multilignes :** lorsque les onglets sont nombreux, ils se compressent jusqu’à 32 DIP et passent automatiquement à la ligne, jusqu’à quatre lignes par défaut (configurable de deux à six). Choisissez **Trop d’onglets → Passer automatiquement à la ligne** ou **Défilement sur une seule ligne** dans le centre de gestion ou l’assistant de configuration. Les contrôles suivent la dernière ligne ; les autres lignes utilisent toute la largeur. Le redimensionnement manuel par le bord droit reste prioritaire, et le défilement ainsi que la liste des documents restent disponibles au-delà de la capacité. Les onglets étroits masquent leur bouton de fermeture ; le survol affiche le nom complet, et la fermeture par clic central ou par menu contextuel reste possible.

### Diagnostiquer et récupérer

Le ruban propose **Diagnostics de chargement**, **Exporter les diagnostics nettoyés** et **Récupérer les onglets et les fenêtres**. La récupération reconstruit la barre propre au complément, affiche les onglets et désactive le masquage automatique d’un onglet unique, tout en préservant les documents, les modifications, l’appartenance aux groupes, l’ordre et la préférence de barre des tâches unique.

Si le complément ne se charge pas du tout, ouvrez **Diagnostics et réparation** dans le centre de gestion. Enregistrez votre travail et quittez Office avant de sélectionner **Réparer**. Les diagnostics nettoyés excluent les noms de fichiers, les chemins, le contenu des documents, les comptes et les journaux bruts. La réparation ne modifie pas la stratégie de sécurité d’Office.

Les paramètres sont accessibles depuis `…` ou **Paramètres des onglets** dans le ruban. Le verrouillage d’un onglet protège uniquement contre la fermeture depuis la barre d’onglets ; une fermeture de groupe explicite depuis la barre de titre passe toujours par le processus d’enregistrement normal d’Office.

## Compatibilité

### Environnement de développement

La machine de développement actuelle utilise l’environnement suivant (vérifié le 30 octobre 2026) :

| Composant | Version |
| :--- | :--- |
| Système d’exploitation | Windows 11 Enterprise 26H2, 64 bits ; build du système **26300.9711**. |
| Office | Microsoft Office de bureau, Click-to-Run, **64 bits** ; version **16.0.20527.20088**. |
| Applications hôtes | Word, Excel et PowerPoint de l’installation Office ci-dessus. |

Ces versions décrivent l’environnement de développement ; elles ne constituent ni une configuration minimale requise ni une garantie de compatibilité avec toutes les versions d’Office. L’enregistrement de test d’exécution précédent, ci-dessous, utilisait Office **16.0.20430.20146** ; l’installation de développement a été mise à jour depuis.

### Périmètre de compatibilité et de validation

| Élément | État actuel |
| :--- | :--- |
| Environnement testé précédemment à l’exécution | Windows 11 ; Office Famille 2024 x64 ; Word / Excel / PowerPoint 16.0.20430.20146. |
| Échelle d’affichage testée | 200 %. Cette installation d’Office impose une hauteur minimale de volet horizontal de 80 pixels physiques, soit environ 40 DIP. |
| Architecture de la version | 0.3.0 : sélection automatique d’Office x86/x64 sous Windows 64 bits, les deux charges natives étant incluses dans le même programme d’installation. |
| x86 / autres versions d’Office | 0.3.0 : Office hôte 16.0.20625.20142 x64 ; Office VMware 16.0.20625.20142 x86. Les autres builds ne sont pas tous couverts ; consultez la [validation](docs/validation-v0.3.0.md) (en chinois). |
| Office pour le web / macOS | Non pris en charge. Il s’agit d’un complément COM natif pour Windows. |

Il s’agit d’une version précoce mais utilisable, sans prétention à la parité fonctionnelle avec les compléments d’onglets commerciaux établis. Les raccourcis globaux configurables et une prise en charge complète de l’accessibilité ne sont pas encore disponibles. Consultez le [rapport de validation](docs/validation.md) (en chinois) pour les méthodes et les limites.

## Foire aux questions

**Pourquoi n’y a-t-il pas de barre d’onglets après un double-clic sur un fichier ?**

Enregistrez votre travail et quittez Office, réinstallez, puis réouvrez le document. Vérifiez si `openOfficetab` figure bien dans la liste des compléments COM d’Office, puis vérifiez la visibilité des onglets et le masquage automatique d’un onglet unique. Le mode sans échec, le mode protégé ou une stratégie d’organisation peuvent restreindre les compléments ; vérifiez dans une fenêtre d’édition normale, sans modifier les paramètres de sécurité d’Office.

Lorsque l’installation s’exécute depuis l’environnement de développement Codex, le script délègue l’enregistrement à un processus de bureau distinct afin d’éviter des vues isolées du registre et d’AppData.

**Où sont stockés les paramètres et les journaux ?**

Dans `%LOCALAPPDATA%\openOfficetab`. `settings.ini` contient les paramètres globaux ; `documents.ini` contient les préférences de fichiers par application et les chemins des fichiers récemment fermés. Les chemins sont encodés, non chiffrés. Ces fichiers restent en local et ne sont pas envoyés ; les diagnostics nettoyés excluent l’historique des chemins. Évitez de publier des noms de fichiers et des chemins privés dans vos rapports de problème.

**Pourquoi une autre fenêtre n’a-t-elle pas pris en compte mes paramètres ?**

La langue, l’apparence, la couleur, la largeur par défaut, le mode barre des tâches unique, le thème et les préférences de fermeture depuis la barre de titre se synchronisent normalement en moins d’une seconde. Depuis la version 0.3.2, la position d’ancrage et la visibilité se synchronisent aussi entre les compléments compatibles en cours d’exécution. Les applications occupées et les boîtes de dialogue natives peuvent retarder les mises à jour. Les largeurs propres à un fichier priment sur la valeur par défaut. Enregistrez vos documents et redémarrez Office pour charger une nouvelle DLL.

## Historique des versions

| Version | Date | Points marquants |
| :--- | :--- | :--- |
| [0.4.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.4.0) | 2026-12-28 | Groupes d’onglets repliables à épingler et à rouvrir, et centre de gestion remanié. |
| [0.3.3](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.3) | 2026-12-26 | Recherche par nom de fichier, onglets latéraux plus hauts, zone d’activation élargie et menus arrondis. |
| [0.3.2](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.2) | 2026-12-22 | Barres latérales redimensionnables et repliables, affichage au bord de la fenêtre, réglages centralisés, transfert JSON et meilleure harmonisation des couleurs dans Word. |
| [0.3.1](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.1) | 2026-12-13 | Dix langues, tri par nom de fichier, raccourcis et palettes de la barre d’onglets. |
| [0.3.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.0) | 2026-12-03 | Onglets denses multilignes, assistant de configuration, groupes mixtes dans une même fenêtre (expérimental), menus simplifiés et mises à jour de compatibilité du ruban. |
| [0.2.3](https://github.com/xlennart/openOfficeTab/releases/tag/v0.2.3) | 2026-11-12 | Menus et boîtes de dialogue natifs thématisés, renommage sûr des fichiers locaux, diagnostics bêta intégrés, soutien via Afdian et solution de secours OSS finale. |
| [0.2.2](https://github.com/xlennart/openOfficeTab/releases/tag/v0.2.2) | 2026-10-30 | Programme d’installation unifié pour Office x86/x64, fenêtre de mise à jour distincte, diagnostics de chargement et correctifs de sélection d’onglets. |
| [0.2.1](https://github.com/xlennart/openOfficeTab/releases/tag/v0.2.1) | 2026-10-29 | Installation et centre de gestion en anglais et en chinois, paramètres de langue partagés, correctifs de mise en page adaptative et libellés de documentation en anglais. |
| [0.2.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.2.0) | 2026-10-28 | Centre de gestion, chronologies d’opérations nettoyées, sélection automatique de la source de mise à jour et premières améliorations de l’alignement onglets/documents. |
| [0.1.9](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.9) | 2026-10-23 | Préserve la saisie de formules dans Excel lors du changement d’onglet pour sélectionner des cellules d’autres classeurs ; reporte la coordination des fenêtres jusqu’à la fin de l’édition. |
| [0.1.8](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.8) | 2026-10-19 | Mise en file d’attente des commandes natives de nouveau document ; création des volets et coordination des fenêtres différées jusqu’à ce que le contenu du ruban soit prêt ; contrôles de non-régression renforcés sur le contenu réel du ruban. |
| [0.1.7](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.7) | 2026-10-18 | Interface en anglais et en chinois ; sélection de langue enregistrée avec détection de la langue d’affichage de Windows ; traduction du ruban en direct ; programme d’installation et instructions du package bilingues. |
| [0.1.6](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.6) | 2026-10-17 | Mode barre des tâches unique persistant et activé par défaut pour les nouvelles configurations ; suivi du thème Office / Windows ; opérations de fenêtres coordonnées et choix de fermeture ; correctifs du redimensionnement et de l’activation dans PowerPoint. |
| [0.1.5](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.5) | 2026-10-15 | Fichiers récemment fermés, mémorisation des largeurs par fichier et des fenêtres indépendantes, synchronisation de l’apparence en direct et amélioration de la jonction avec le ruban. |
| [0.1.4](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.4) | 2026-10-13 | Changement d’onglet en écran partagé dans les trois applications, correctifs de la gestion du ruban et couleurs de barre d’onglets personnalisées avec `#F0F0F0` par défaut. |
| [0.1.3](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.3) | 2026-10-11 | Onglets intégrés, trois positions de ligne d’accent et redimensionnement des onglets par leur bord. |
| [0.1.2](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.2) | 2026-10-11 | Fermeture de l’application après le dernier document, fenêtres indépendantes, groupes multiples, règles de largeur, diagnostics et récupération. |
| [0.1.1](https://github.com/xlennart/openOfficeTab/releases/tag/v0.1.1) | 2026-10-10 | Première version publique : onglets natifs pour Word, Excel et PowerPoint, gestion des documents et packages EXE / ZIP x64. |

Les dates suivent les notes de version du projet en heure normale de la Chine (UTC+8). Pour le détail des changements, consultez [CHANGELOG.md](CHANGELOG.md) (en chinois) ; les téléchargements et les notes propres à chaque version sont sur les [Releases](https://github.com/xlennart/openOfficeTab/releases).

## Développement et contribution

Installez Visual Studio Build Tools avec les outils C++ et le SDK Windows, puis exécutez :

```powershell
pwsh -File .\scripts\build.ps1 -Architecture x64
pwsh -File .\scripts\build.ps1 -Architecture x86
pwsh -File .\scripts\test-native.ps1
pwsh -File .\scripts\package.ps1
```

Les compilations produisent `dist/x64/openOfficetab.dll` et `dist/x86/openOfficetab.dll` ; le packaging produit un EXE, un ZIP et des sommes de contrôle. La compilation du centre de gestion utilise Node.js, Rust/MSVC et .NET Framework de Windows. Son centre de gestion Tauri/WebView2 s’exécute séparément ; la barre d’onglets d’Office reste en C++ natif. Le packaging génère aussi des métadonnées de mise à jour signées. GitHub Actions compile le complément et vérifie les tests et les charges du programme d’installation ; les tests d’exécution réels dans Office nécessitent une installation locale d’Office de bureau.

Consultez le [guide de contribution](CONTRIBUTING.md) avant d’ouvrir une pull request. Le [guide de développement](docs/development.md) couvre les sources, les tests et les procédures de publication, et la [comparaison des fonctionnalités](docs/comparison.md) compare openOfficeTab à Office Tab. Les rapports de bogue reproductibles et les suggestions sont les bienvenus via les [Issues](https://github.com/xlennart/openOfficeTab/issues). Indiquez les versions de Windows et d’Office, l’architecture d’Office (32/64 bits) et l’échelle d’affichage.

## Soutenir le projet

<a href="https://afdian.com/a/xlennart?utm_source=copylink&amp;utm_medium=link"><img width="200" src="https://pic1.afdiancdn.com/static/img/welcome/button-sponsorme.png" alt="Soutenir openOfficeTab sur Afdian"></a>

## Licence

[MIT](LICENSE). openOfficeTab est une implémentation indépendante et n’inclut ni code source ni binaires du produit de référence. Il n’est affilié ni à Microsoft ni à ExtendOffice. Office et les autres noms de produits appartiennent à leurs propriétaires respectifs.
