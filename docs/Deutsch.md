# VehiclePreview · Gespeicherte Fahrzeuge in GTA VI

[**Version 1.0.1 herunterladen (ZIP)**](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/download/v1.0.1/VehiclePreview-1.0.1-VODKA.zip) · [Nur ASI](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/download/v1.0.1/VehiclePreview.asi) · [Versionshinweise](https://github.com/banane-dev/GTA6-VehiclePreview-Saved-Vehicles/releases/tag/v1.0.1)

[Spielbilder](#spielbilder) · [Installation](#installation) · [Einstellungen](#einstellungen) · [Bedienung](#bedienung) · [English](../README.md) · [Français](Francais.md)

![Schafter S in Scooter Bros mit Fahrzeugfoto, allen Werten und Vergleichsbalken](../assets/VehiclePreview-Cover.jpg)

**Welcher der beiden Wagen hat die weißen Felgen?** Markiere in **Scooter Bros** ein Fahrzeug. Über den Leistungswerten des Spiels erscheint ein Foto mit der gespeicherten Lackierung und den Anbauteilen. In der **Werkstatt** siehst du bei den gespeicherten Fahrzeugen dasselbe Bild, sobald die Zuordnung passt.

> [!TIP]
> **Öffne zuerst Scooter Bros.** Bleib stehen, öffne auf dem Handy die Fahrzeugliste und lass einen gespeicherten Wagen etwa eine halbe Sekunde markiert. Lass die Liste bis zum Ende der Fotoserie offen. Die Mod fotografiert die passenden Fahrzeuge mit fehlendem oder veraltetem Bild automatisch. Du musst sie nicht einzeln auswählen. Die Werkstatt zeigt die vorhandenen Fotos.
>
> **Automatische Fotos abschalten** kannst du mit `PreviewCamera=0` in `VehiclePreview.ini`. Für **Leistungswerte ohne Aufnahme und Fotorahmen** wähle `GaragePhotos=0`. [Alle Fotoeinstellungen](#einstellungen)

## Spielbilder

[![Scooter Bros mit orangefarbenem Schafter S und farbigen Vergleichswerten](../assets/screenshots/02-scooter-bros-schafter-s.jpg)](../assets/screenshots/02-scooter-bros-schafter-s.jpg)

**Scooter Bros · Benefactor Schafter S.** Rechts oben siehst du das gespeicherte Auto. Darunter bedeutet `↑209 330`, dass die Geländewertung um 209 Punkte höher liegt und insgesamt 330 beträgt. Die Straßenwertung liegt 289 Punkte niedriger und beträgt 507. Ein Klick öffnet das jeweilige Bild in voller Größe.

| Scooter Bros · Progen Emerus | Werkstatt · Pink Gin Tulip |
|---|---|
| [![Markierter Emerus mit gespeichertem Foto und fünf Leistungswerten](../assets/screenshots/01-scooter-bros-emerus.jpg)](../assets/screenshots/01-scooter-bros-emerus.jpg) | [![Pink Gin Tulip bei den gespeicherten Fahrzeugen von Pay ’n’ Spray in Stockyard](../assets/screenshots/03-workshop-pink-gin-tulip.jpg)](../assets/screenshots/03-workshop-pink-gin-tulip.jpg) |

## Installation

**GTA VI Story-Modus 1.0.2.1** für Windows x64 (Build 1794606036). Nur Einzelspieler. Verwende genau eine ViceHook-Variante. Aktiviere das Overlay. Neue Fotos erfordern die Windows-Fensteraufnahme.

1. Schließe das Spiel und entpacke die ZIP-Datei.
2. Kopiere `VehiclePreview.asi`, `VehiclePreview.ini` und `Localization\VehiclePreview` zusammen in **einen** Ordner.
   - **VISE mit ViceHook-Brücke** — nutze `plugins` neben der EXE des Runners. Das gilt auch für VODKA Continued mit VISE. Bei LarpMoreBetter ist es meist `bin\plugins`.
   - **Eigenständiges ViceHook** bei VODKA, larp oder einem kompatiblen Runner — aktiviere native Mods und nutze den aktiven `mods`-Ordner mit `ViceHook.dll`.
3. Behalte beim Update deine INI. Führe die Localization-Ordner zusammen. Starte das Spiel neu und lade den Story-Modus. Bleib stehen und markiere bei Scooter Bros ein gespeichertes Fahrzeug für eine halbe Sekunde. Lass die Liste bis zum Ende geöffnet. Öffne sie für fehlende Fotos erneut.

**Ladefehler 1114 oder 126?** Prüfe, ob der gewählte Loader ViceHook bereitstellt und die ASI nur einmal installiert ist. Prüfe nach dem Neustart `Vise.log` bei VISE oder `ViceHook.log` bei eigenständigem ViceHook.

Die **einzelne ASI** ist identisch mit der im ZIP. Zum Aktualisieren lässt sich die ASI separat ersetzen. Ohne INI verwendet die Mod Standardwerte und legt keine Datei an. Englisch und Deutsch sind eingebaut. Die INI und alle [18 Sprachdateien](LOCALIZATION.md) liegen im ZIP.

## Bedienung

| Aktion | Tastatur | Controller |
|---|---|---|
| Foto ein- oder ausblenden, laufende Fotoserie abbrechen | **O** | **L3** · linken Stick drücken |
| In Scooter Bros zwischen Leistung und Fahrzeugdaten wechseln | **C** | **R3** · rechten Stick drücken |
| Handy schließen, geparktes Fahrzeug vollständig im Blick halten und neu fotografieren | **Strg + O** | Nur Tastatur |

Die Vorschau kann beim Service und beim Umbenennen sichtbar bleiben. Während der Namenseingabe sind die Kürzel inaktiv. Die Werkstatt behält ihre eigene Seitensteuerung. **Nur die Fahrzeugliste in Scooter Bros startet die automatische Fotoserie.**

[Anleitung zu Fotos und Fahrzeugvergleich auf Englisch](../assets/VehiclePreview-Guide.jpg)

- **Leistung** zeigt Geschwindigkeit, Beschleunigung, Fahrverhalten auf Asphalt und im Gelände sowie Robustheit. Für den Vergleich in einem anderen Fahrzeug sitzen bleiben. Auch ein geliehener Wagen zählt. Grün bedeutet höher, Rot niedriger. Bei den Straßen- und Geländewertungen steht die Änderung vor dem neuen Gesamtwert. Unveränderte Werte stehen einzeln.
- **Fahrzeugdaten** zeigen Typ, Bauzeitraum und Sitzplätze, soweit verfügbar. Beim Vergleich können der Name und die Ausgangswerte des aktuellen Fahrzeugs hinzukommen. Beim Aussteigen endet der Vergleich. Fehlen gültige Leistungswerte, können die verfügbaren Fahrzeugdaten trotzdem erscheinen.

Liegen in dieser Sitzung vollständige Messwerte für dasselbe Modell und dieselbe Garagen-ID vor, haben sie Vorrang. Sonst gelten die Werte der Edition oder des Modells. Aus dem Foto lässt sich der Tuningstand der Werte nicht ableiten. Bei leeren Einträgen verschwindet die Vorschau. Bestellung, Preise und Verkauf bleiben beim Spiel.

## Einstellungen

Schließe das Spiel. Ändere in `VehiclePreview.ini` unter `[VehiclePreview]` die vorhandenen Zeilen und starte das Spiel neu. **Mit diesen Standardwerten läuft die Fotoserie automatisch.** Lass die Liste geöffnet, bis die Fortschrittsanzeige verschwindet. Sind alle Aufnahmen aktuell, bleibt die Fahrzeugliste sichtbar.

```ini
[VehiclePreview]
NativeUI=1
ScooterBros=1
StoredVehicles=1
Picture=1
GaragePhotos=1
PreviewCamera=1
```

| Gewünschte Änderung | Eine Zeile ändern | Was verfügbar bleibt |
|---|---|---|
| Automatische Fotos abschalten | `PreviewCamera=0` | Vorhandene Bilder und manuelle Aufnahmen mit **Strg + O** |
| Alle Aufnahmen abschalten und den Bildrahmen ausblenden | `GaragePhotos=0` | Native Werte und Vergleiche |
| Alle Aufnahmen abschalten und Fotos nur bei Bedarf anzeigen | `Picture=0` | Mit **O / L3** vorhandene Fotos einblenden, wenn `GaragePhotos=1` bleibt |

Alle drei Varianten erhalten die gespeicherten Bilder. Setze die geänderte Zeile zum Wiedereinschalten auf `1`. Für einen einmaligen Abbruch genügt **O / L3** während der Fotoserie.

`Compare=0` deaktiviert Vergleiche, `DetailsPage=0` den Seitenwechsel in Scooter Bros. `NativeUI=0` aktiviert die ältere Infokarte mit Katalog- oder eigenen Bildern. Mit `Language=Auto` oder etwa `Language=de` wählst du die Sprache für Hinweise und Fortschritt.

`ScooterBros`, `Service`, `Rename` und `StoredVehicles` steuern die einzelnen Ansichten. Die nativen Beschriftungen folgen dem Spiel. Größe und Position in der INI gelten für die ältere Karte.

## Fotos und Grenzen

Fehlt das ausgewählte Foto, kommt es zuerst an die Reihe. Die Mod berücksichtigt die drei Listen in Scooter Bros und passende dauerhaft gespeicherte Fahrzeuge in Garagen und auf Hotelparkplätzen. Das Spiel rendert eine temporäre Kopie im Ausstellungsraum. Währenddessen zeigt eine Vollbildansicht den Fortschritt und das letzte erfolgreiche Bild. Die Spielfigur bleibt am Ort. Die Mod bestellt und registriert keine Fahrzeuge und ändert keine Stellplätze.

Wenn sich die aktuellen Bedingungen sichern lassen, stellt die Mod kurz sonniges Wetter um 13 Uhr ein. Bei Abschluss oder Abbruch stellt sie Uhrzeit und Wetter wieder her. Bewegung, Auswahlwechsel, Fokusverlust oder Schließen der Liste können die Aufnahme unterbrechen. Liste erneut öffnen, um fehlende Fotos nachzuholen. **Vor einem ASI-Reload die Aufnahme abwarten und die Menüs schließen.**

Windows kann während der Aufnahme das aktive Spielfenster umranden. Das Lesen der Werte und das Anzeigen vorhandener Fotos erfordern keine Aufnahme. Die Bilder bleiben auf diesem PC.

- Die Mod speichert **512 × 256 Pixel große BMP-Dateien** unter `%LOCALAPPDATA%\VehiclePreview\1.0.2.1\Garage\physical`. Modell, gespeicherter Eintrag, Lackierung und Teile bestimmen die Zuordnung. Je nach Eintrag kommt die Garagen-ID oder der Speicherschlüssel zum Einsatz.
- Nach dem Speichern einer neuen Lackierung oder anderer Teile kann ein neues Foto entstehen. Die jüngste gültige manuelle Aufnahme hat für diesen Stand Vorrang. `showroom185.bmp` bleibt der Name für kompatible automatische Aufnahmen.
- Fehlt das Foto, kann die Vorschau die Grundfarbe oder einen Hinweis anzeigen. Die Werkstatt zeigt nur zuordenbare Fahrzeuge, die das Spiel dort tatsächlich anbietet.

## Hilfe und Deinstallation

- **Keine Anzeige** – In `Vise.log` oder `ViceHook.log` nach `VehiclePreview 1.0.1: active for Story Mode.` und `native stat_info_panel ready` suchen. Andere Mods, die dasselbe Feld verändern, können stören.
- **Kein Bild** – Fotos einblenden, die Liste in Scooter Bros erneut öffnen und das Spiel im Vordergrund lassen. `album complete` meldet die Anzahl gespeicherter Bilder. `verified GTA photo shown` meldet ein passendes angezeigtes Foto.
- **Entfernen** – Spiel schließen und nur `VehiclePreview.asi`, `VehiclePreview.ini` und `Localization\VehiclePreview` aus `mods` entfernen. Der lokale Cache bleibt erhalten. Eigene Aufnahmen und persönliche Bilder in `VehiclePreview\Photos` vor einer optionalen Bereinigung sichern.

Die drei Screenshots zeigen VehiclePreview im Story-Modus. Das Spiel zeichnet die Werte und Symbole. ViceHook ergänzt Foto, Fortschrittsanzeige und farbige Differenzen in der kompakten Ansicht. Titelbild und Anleitung kombinieren Spielaufnahmen mit KI-generierten Symbolen.

Mod von **banane-dev** · [Build und Tests](BUILD.md) · [Lizenzhinweise](../NOTICES.txt)
