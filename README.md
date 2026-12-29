# VehiclePreview · GTA VI Saved Vehicle Photos & Stats

[**Download v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/download/v1.0.1/VehiclePreview-1.0.1-VODKA.zip) · [ASI only](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/download/v1.0.1/VehiclePreview.asi) · [Release notes](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/tag/v1.0.1)

[In-game screenshots](#in-game-screenshots) · [Install](#install) · [Photo settings](#photo-settings) · [Controls](#controls) · [Deutsch](docs/Deutsch.md) · [Français](docs/Francais.md)

![Schafter S selected in Scooter Bros with its saved photo, full stats and comparison bars](assets/VehiclePreview-Cover.jpg)

**Which one has the white wheels?** Highlight a saved vehicle in **Scooter Bros** to see a photo of its saved setup above the game's own stats. At the workshop, open **Stored Vehicles** to see the same photo when the entry matches. You can compare two cars before calling one in, even if they share a model.

> [!TIP]
> **Open Scooter Bros first.** Stop moving, open the vehicle list on your phone and leave one saved car highlighted for half a second. Keep the list open while VehiclePreview photographs missing or changed cars. You only need to select one. The workshop uses the saved photos.
>
> To **turn off automatic photos**, set `PreviewCamera=0` in `VehiclePreview.ini`. To **disable all capture and keep only the stats**, use `GaragePhotos=0`. [All photo settings](#photo-settings)

## In-game screenshots

[![Scooter Bros with an orange Schafter S and green and red comparisons to the current vehicle](assets/screenshots/02-scooter-bros-schafter-s.jpg)](assets/screenshots/02-scooter-bros-schafter-s.jpg)

**Scooter Bros · Benefactor Schafter S.** The top right shows the stored car. Below it, `↑209 330` means the off-road score is 209 points higher, for a total of 330. The road score is 289 points lower, at 507. Select any screenshot for the full-size view.

| Scooter Bros · Progen Emerus | Pay ’n’ Spray · Pink Gin Tulip |
|---|---|
| [![Scooter Bros with the Emerus selected, its saved photo and five performance bars](assets/screenshots/01-scooter-bros-emerus.jpg)](assets/screenshots/01-scooter-bros-emerus.jpg) | [![Pink Gin Tulip selected under Stored Vehicles at Pay ’n’ Spray in Stockyard](assets/screenshots/03-workshop-pink-gin-tulip.jpg)](assets/screenshots/03-workshop-pink-gin-tulip.jpg) |

## Install

**GTA VI Story Mode 1.0.2.1** on Windows x64 (build 1794606036). Single-player only. Use one ViceHook provider. Enable the overlay. New photos require Windows Graphics Capture.

1. Close the game and extract the ZIP.
2. Copy `VehiclePreview.asi`, `VehiclePreview.ini` and `Localization\VehiclePreview` together into **one** folder.
   - **VISE with its ViceHook bridge** — use `plugins` beside the runner EXE. This includes VODKA Continued with VISE. LarpMoreBetter usually uses `bin\plugins`.
   - **Standalone ViceHook** on VODKA, larp or another compatible runner — enable native mods and use the active `mods` folder containing `ViceHook.dll`.
3. Keep your existing INI when updating. Merge the Localization folders. Restart the game and load Story Mode. Stop moving and highlight a saved vehicle in Scooter Bros for half a second. Keep the list open until the session ends. Reopen it to retry missing photos.

**Load error 1114 or 126?** Check that the selected loader provides ViceHook and that there is only one copy of this ASI. Check `Vise.log` for VISE or `ViceHook.log` for standalone ViceHook after restarting.

**ASI only** is the same binary. Use it to update an existing installation without replacing your settings. With no INI it uses defaults and does not create a file. English and German fallback text is built in. The ZIP includes the editable INI, [18 languages](docs/LOCALIZATION.md), [installation guide](docs/INSTALL.txt) and [notices](NOTICES.txt).

## Controls

| Action | Keyboard | Controller |
|---|---|---|
| Show or hide the photo, or cancel an active photo session | **O** | **L3** · press left stick |
| Switch between Performance and Specs in Scooter Bros | **C** | **R3** · press right stick |
| Retake a photo with the phone closed and your parked vehicle fully in view | **Ctrl + O** | Keyboard only |

The preview can stay visible on the service and rename screens. Shortcuts pause while you enter a name. The workshop uses its own page controls and displays existing photos. **Only the Scooter Bros vehicle list starts automatic photos.**

[Photo and comparison guide](assets/VehiclePreview-Guide.jpg)

### Reading the two pages

- **Performance** shows speed, acceleration, asphalt handling, off-road handling and strength. Sit in another vehicle for comparison. A borrowed car works too. Green means higher and red means lower. For road and off-road scores, read the change first and the selected car's total second. An unchanged score appears once.
- **Specs** shows the type, era and seat count when available. With a comparison active, it can also show the reference car's name and original scores. Getting out clears the comparison. If a car lacks valid ratings, the available specs can still appear.

A completed reading for the same model and garage ID in the current session takes priority. Otherwise the panel uses edition or model values. A photo reflects the car's appearance and cannot confirm its tuning figures. Empty slots clear the preview. The game still handles orders, prices and sales.

## Photo settings

Close the game. In `VehiclePreview.ini`, edit the existing lines under `[VehiclePreview]` and restart. **The defaults below enable automatic photos.** Leave the phone list open until the progress screen closes. If every photo is current, the list stays visible.

```ini
[VehiclePreview]
NativeUI=1
ScooterBros=1
StoredVehicles=1
Picture=1
GaragePhotos=1
PreviewCamera=1
```

| To change the defaults | Edit one line | What stays available |
|---|---|---|
| Turn off automatic photos | `PreviewCamera=0` | Saved photos and manual retakes with **Ctrl + O** |
| Turn off all capture and hide the frame | `GaragePhotos=0` | Native stats and comparisons |
| Turn off all capture and show photos on demand | `Picture=0` | **O / L3** reveals an existing photo with `GaragePhotos=1` |

These switches leave saved images on disk. Set the changed line back to `1` to restore its default. For a one-time cancellation, press **O / L3** during the session.

`Compare=0` disables comparisons. `DetailsPage=0` disables page switching in Scooter Bros. `NativeUI=0` selects the legacy card with catalog or personal images. For hints and photo progress, choose `Language=Auto` or a [language code](docs/LOCALIZATION.md).

Use `ScooterBros`, `Service`, `Rename` and `StoredVehicles` to choose where previews appear. Native labels follow the game. Legacy card size and position settings only apply to that card.

### How the album works

The selected car goes first if it needs a photo. The queue checks the three Scooter Bros lists and eligible saved garage or hotel vehicles, including some without a phone entry. The game renders a temporary copy with the saved setup in a showroom. A full-screen progress view shows the count and last successful shot. Your character stays in place. The mod does not order cars, register them or change parking assignments.

When it can save the current conditions, the mod briefly requests sunny weather at 13:00 and restores the previous clock and weather when the session ends or stops. Moving, changing selection, losing focus or leaving the list can interrupt it. Reopen the list to retry missing photos. **Let the camera finish and close the menus before reloading ASIs.**

Windows may show a capture border around the foreground game window. Browsing existing photos and reading stats require no new capture. The plugin keeps the images on this PC and uploads nothing.

- Native photos are **512 × 256 BMPs** under `%LOCALAPPDATA%\VehiclePreview\1.0.2.1\Garage\physical`. The key uses the model, saved record and configuration, including paint and parts. The game can supply a garage ID or only a save key.
- A saved respray or parts change can queue a new photo. The latest valid manual retake takes priority for that exact setup. `showroom185.bmp` is the automatic photo's cache name. Keep it to reuse compatible photos.
- A missing photo may leave a paint swatch or a hint. The workshop only shows matching entries made available by the game. The legacy card has its own catalog and personal image paths.

## Troubleshooting and removal

- **No panel?** Check `Vise.log` or `ViceHook.log` for `VehiclePreview 1.0.1: active for Story Mode.` and `native stat_info_panel ready`. Avoid another mod changing the same panel. Native mode waits for a valid menu and does not switch to the old card automatically.
- **No photo?** Return to the Scooter Bros list, make sure the photo is visible and keep the game in focus. Check `album complete` for the saved count and `verified GTA photo shown` for a matched photo. If the showroom or capture is unavailable, the entry can stay pending. For a missing legacy catalog, check `GameFolder` in the INI.
- **Uninstall** with the game closed. Remove `VehiclePreview.asi`, `VehiclePreview.ini` and only `Localization\VehiclePreview`. The local cache remains. Back up manual photos and any personal images under `VehiclePreview\Photos` before optional cleanup.

## Build and verification

Run `build.cmd` with Visual Studio 2022 C++ x64 tools, the Windows SDK and Python 3.9+. It builds the ASI, runs offline tests and stages `dist\mods`. Use `release.cmd` to build, test and package both downloads. See [build instructions, test scope and sources](docs/BUILD.md).

The three screenshots show VehiclePreview in Story Mode. The game draws the native stats panel. ViceHook draws the photo, progress screen and colored numbers for the compact comparison. The cover and guide use gameplay screenshots and AI-generated icons.

An independent Story Mode mod by **banane-dev**. Thanks to ViceHook, WainkScanner, Kerosene, MinHook, chomp, Leonidapedia, bcpack-rs and silicon-rans. See [credits and third-party notices](NOTICES.txt). The download includes no game files, player photos, launcher or loader.
