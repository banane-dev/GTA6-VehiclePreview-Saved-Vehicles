# VehiclePreview languages

With the game closed, put `VehiclePreview.ini` and the entire `Localization\VehiclePreview` folder next to `VehiclePreview.asi` in VODKA's `mods` folder. Edit the existing section of the INI and restart the game. For example, to select French, use

```ini
[VehiclePreview]
Language=fr
```

`Language=Auto` follows the game's text language when recognized. This setting covers the photo session, preview hints and legacy card. The game controls native labels and button prompts. Catalog names and diagnostic messages do not change with this setting. Font support and text shaping depend on the renderer.

| Code | Language | Code | Language |
|---|---|---|---|
| en | English | de | German |
| es | Spanish | fr | French |
| it | Italian | pt | Brazilian Portuguese |
| ru | Russian | zh | Simplified Chinese |
| zh-tw | Traditional Chinese | ja | Japanese |
| ko | Korean | pl | Polish |
| tr | Turkish | id | Indonesian |
| hi | Hindi | bn | Bengali |
| ar | Arabic | ur | Urdu |

## Personal translations

1. Copy `mods\Localization\VehiclePreview\en.ini` to a new name in the same folder, such as `nl.ini`. Use up to 32 letters, digits and hyphens. Reserve `Auto` for detection.
2. Keep `[Text]`, the keys and each named field such as `{saved}` or `{left}`. Translate only the value after `=`. Each field must appear exactly once. Keep key names, controls and file names intact.
3. Save as UTF-8, one entry per line, up to 64 KiB per file. Keep `Sale` within 96 UTF-8 bytes and the other values within 191. Avoid extra braces, control characters, `~`, `<` and `>`.
4. Set `Language=nl` in `VehiclePreview.ini`. Restart the game.

Language codes are case-insensitive. For `pt-BR`, the plugin loads `pt.ini` and then any overrides in `pt-br.ini`. Missing or invalid lines keep the base translation or use the embedded fallback. English and German defaults are built into the ASI. Keep a copy of custom translations before updating.
