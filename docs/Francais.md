# VehiclePreview · Photos et statistiques des véhicules sauvegardés dans GTA VI

[**Télécharger la v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/download/v1.0.1/VehiclePreview-1.0.1-VODKA.zip) · [ASI seule](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/download/v1.0.1/VehiclePreview.asi) · [Notes de version](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/tag/v1.0.1)

[Captures en jeu](#captures-en-jeu) · [Installation](#installation) · [Réglages](#réglages) · [Commandes](#commandes) · [English](../README.md) · [Deutsch](Deutsch.md)

![Schafter S dans Scooter Bros avec sa photo et la comparaison de toutes les performances](../assets/VehiclePreview-Cover.jpg)

**Laquelle des deux voitures a les jantes blanches ?** Sélectionnez un véhicule dans **Scooter Bros**. Une photo de sa configuration sauvegardée apparaît au-dessus des statistiques du jeu. À l’**atelier**, la liste des véhicules stockés affiche la même photo quand le véhicule correspond.

> [!TIP]
> **Ouvrez d’abord Scooter Bros.** Restez immobile, ouvrez la liste des véhicules sur le téléphone et gardez un véhicule sélectionné pendant une demi-seconde. Laissez la liste ouverte jusqu’à la fin de la série. Le mod photographie les véhicules modifiés ou sans photo. Inutile de les sélectionner un par un. L’atelier reprend les photos enregistrées.
>
> Pour **désactiver les photos automatiques**, choisissez `PreviewCamera=0` dans `VehiclePreview.ini`. Pour **garder les statistiques sans capture ni cadre**, choisissez `GaragePhotos=0`. [Tous les réglages](#réglages)

## Captures en jeu

[![Scooter Bros avec une Schafter S orange et les écarts de performance en couleur](../assets/screenshots/02-scooter-bros-schafter-s.jpg)](../assets/screenshots/02-scooter-bros-schafter-s.jpg)

**Scooter Bros · Benefactor Schafter S.** La photo du véhicule apparaît en haut à droite. En dessous, `↑209 330` indique un gain de 209 points en tout-terrain pour un total de 330. Sur route, le score baisse de 289 points et passe à 507. Cliquez sur une image pour la voir en pleine taille.

| Scooter Bros · Progen Emerus | Atelier · Pink Gin Tulip |
|---|---|
| [![L’Emerus sélectionnée, sa photo et cinq barres de performance](../assets/screenshots/01-scooter-bros-emerus.jpg)](../assets/screenshots/01-scooter-bros-emerus.jpg) | [![Pink Gin Tulip dans la liste des véhicules stockés chez Pay ’n’ Spray à Stockyard](../assets/screenshots/03-workshop-pink-gin-tulip.jpg)](../assets/screenshots/03-workshop-pink-gin-tulip.jpg) |

## Installation

**GTA VI en mode Histoire 1.0.2.1** sous Windows x64 (build 1794606036). Mode solo uniquement. Utilisez une seule version de ViceHook. Activez la surcouche. Les nouvelles photos nécessitent la capture de fenêtre de Windows.

1. Fermez le jeu et décompressez le ZIP.
2. Copiez `VehiclePreview.asi`, `VehiclePreview.ini` et `Localization\VehiclePreview` dans **un seul** dossier.
   - **VISE avec son interface ViceHook** — utilisez `plugins` à côté de l’exécutable, y compris sur VODKA Continued avec VISE. Sur LarpMoreBetter, il s’agit généralement de `bin\plugins`.
   - **ViceHook autonome** sur VODKA, larp ou un autre environnement compatible — activez les mods natifs et utilisez le dossier `mods` actif contenant `ViceHook.dll`.
3. Conservez votre fichier INI lors des mises à jour. Fusionnez les dossiers Localization. Relancez le jeu en mode Histoire. À l’arrêt, sélectionnez un véhicule enregistré dans Scooter Bros pendant une demi-seconde. Laissez la liste ouverte jusqu’à la fin. Rouvrez-la si des photos manquent.

**Erreur 1114 ou 126 ?** Vérifiez que le chargeur fournit ViceHook et qu’il existe une seule copie de ce fichier ASI. Après redémarrage, consultez `Vise.log` pour VISE ou `ViceHook.log` pour ViceHook autonome.

L’**ASI seule** est identique à celle du ZIP. Remplacez uniquement l’ASI pour conserver vos réglages lors d’une mise à jour. Sans fichier INI, le mod utilise ses valeurs par défaut et ne crée aucun fichier de configuration. L’anglais et l’allemand sont intégrés. Le ZIP contient le fichier INI et les [18 langues](LOCALIZATION.md), dont le français.

## Commandes

| Action | Clavier | Manette |
|---|---|---|
| Afficher ou masquer la photo, ou interrompre la série | **O** | **L3** · appuyer sur le stick gauche |
| Passer des performances aux caractéristiques dans Scooter Bros | **C** | **R3** · appuyer sur le stick droit |
| Fermer le téléphone et reprendre une photo du véhicule garé, entièrement visible | **Ctrl + O** | Clavier uniquement |

L’aperçu peut rester visible dans le menu de service et pendant le changement de nom. Les raccourcis sont inactifs pendant la saisie. À l’atelier, utilisez les commandes habituelles pour changer de page. **Seule la liste de véhicules de Scooter Bros lance une série automatique.**

[Guide des photos et des comparaisons en anglais](../assets/VehiclePreview-Guide.jpg)

- **Performances** – Vitesse, accélération, tenue de route sur asphalte et en tout-terrain, résistance. Pour comparer, restez à bord d’un autre véhicule, même emprunté. Le vert indique une valeur supérieure, le rouge une valeur inférieure. Pour les scores sur route et hors route, l’écart précède le nouveau total. Un score inchangé apparaît seul.
- **Caractéristiques** – Type, époque et nombre de places selon les données disponibles. Pendant une comparaison, le nom et les scores initiaux du véhicule de référence peuvent aussi apparaître. La comparaison prend fin dès que vous descendez. Si les performances manquent, les caractéristiques disponibles peuvent encore s’afficher.

Le mod privilégie un relevé complet de la session en cours pour le même modèle et le même identifiant de garage. À défaut, il utilise les valeurs de la version ou du modèle. La photo ne permet pas de déduire les performances après modification. Un emplacement vide efface l’aperçu. Le jeu garde la main sur les commandes, les prix et les ventes.

## Réglages

Fermez le jeu. Modifiez les lignes existantes dans la section `[VehiclePreview]` de `VehiclePreview.ini`, puis relancez le jeu. **Les valeurs par défaut ci-dessous activent les photos automatiques.** Laissez la liste ouverte jusqu’à la disparition de l’écran de progression. Si toutes les photos sont à jour, la liste reste visible.

```ini
[VehiclePreview]
NativeUI=1
ScooterBros=1
StoredVehicles=1
Picture=1
GaragePhotos=1
PreviewCamera=1
```

| Changement souhaité | Modifier une ligne | Ce qui reste disponible |
|---|---|---|
| Désactiver les photos automatiques | `PreviewCamera=0` | Photos existantes et prises manuelles avec **Ctrl + O** |
| Désactiver toute capture et masquer le cadre | `GaragePhotos=0` | Statistiques natives et comparaisons |
| Désactiver toute capture et afficher les photos à la demande | `Picture=0` | **O / L3** affiche les photos existantes si `GaragePhotos=1` reste actif |

Ces choix conservent les photos sur le disque. Remettez la valeur modifiée à `1` pour revenir au réglage par défaut. Pour interrompre uniquement la série en cours, appuyez sur **O / L3**.

`Compare=0` désactive les comparaisons et `DetailsPage=0` le changement de page dans Scooter Bros. `NativeUI=0` active l’ancienne fiche avec les images du catalogue ou vos photos. Choisissez `Language=Auto` ou `Language=fr` pour les indications et la progression.

`ScooterBros`, `Service`, `Rename` et `StoredVehicles` activent les vues correspondantes. Les libellés natifs suivent la langue du jeu. Les réglages de taille et de position concernent l’ancienne fiche.

## Photos et limites

Le véhicule sélectionné passe en premier si sa photo manque. Le mod vérifie les trois listes de Scooter Bros ainsi que les véhicules sauvegardés dans les garages et les parkings d’hôtel, y compris certains véhicules absents du téléphone. Le jeu affiche une copie temporaire dans un hall d’exposition. Un écran de progression présente la dernière photo réussie. Votre personnage reste sur place. Le mod ne commande ni n’enregistre de véhicule et ne modifie aucune place de stationnement.

Lorsque le mod peut mémoriser les conditions de jeu, il règle brièvement l’heure sur 13 h et demande un temps ensoleillé. Il rétablit l’heure et la météo à la fin de la série ou en cas d’interruption. Si vous bougez, changez de sélection, quittez la liste ou passez à une autre fenêtre, la série peut s’arrêter. Rouvrez la liste pour reprendre les photos manquantes. **Attendez la fin de la prise de vue et quittez les menus avant de recharger les ASI.**

Windows peut entourer la fenêtre active du jeu d’une bordure lors de la capture. Lire les statistiques ou consulter les photos existantes ne déclenche aucune nouvelle capture. Les photos restent sur ce PC.

- Les fichiers **BMP de 512 × 256 pixels** se trouvent dans `%LOCALAPPDATA%\VehiclePreview\1.0.2.1\Garage\physical`. Le mod associe la photo au modèle, à la sauvegarde du véhicule, à sa peinture et à ses pièces. Il utilise l’identifiant du garage ou la clé de sauvegarde selon le cas.
- Une nouvelle peinture ou de nouvelles pièces sauvegardées peuvent déclencher une nouvelle photo. La dernière prise manuelle valide est prioritaire pour cette configuration. Le nom `showroom185.bmp` préserve la compatibilité des photos automatiques.
- En l’absence de photo, la couleur principale ou une indication peut apparaître. L’atelier affiche les photos des véhicules que le jeu propose dans sa liste et que le mod peut identifier.

## Aide et désinstallation

- **Panneau absent** – Cherchez `VehiclePreview 1.0.1: active for Story Mode.` et `native stat_info_panel ready` dans `Vise.log` ou `ViceHook.log`. Évitez les autres mods qui modifient le même panneau.
- **Photo absente** – Affichez les photos, rouvrez la liste dans Scooter Bros et gardez le jeu au premier plan. `album complete` indique le nombre de prises enregistrées. `verified GTA photo shown` signale l’affichage d’une photo correspondante.
- **Désinstallation** – Fermez le jeu. Retirez uniquement `VehiclePreview.asi`, `VehiclePreview.ini` et `Localization\VehiclePreview`. Le cache reste en place. Conservez vos prises manuelles et vos images dans `VehiclePreview\Photos` avant tout nettoyage facultatif.

Les trois captures montrent VehiclePreview en mode Histoire. Le jeu affiche le panneau de statistiques natif. ViceHook ajoute la photo, l’écran de progression et les écarts en couleur dans la vue compacte. La couverture et le guide associent des captures en jeu à des icônes générées par IA.

Mod de **banane-dev** · [Compilation et tests](BUILD.md) · [Mentions et licences](../NOTICES.txt)
