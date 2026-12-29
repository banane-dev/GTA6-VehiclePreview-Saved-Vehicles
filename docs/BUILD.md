# Building VehiclePreview

Use Windows x64, Visual Studio 2022 with the C++ x64 toolset, the Windows SDK with C++/WinRT and Python 3.9 or later on `PATH`. Open a Command Prompt in the repository root. The build locates Visual Studio using `vswhere.exe`. No game installation, sibling project, network download or Python packages are needed for the default build.

| Command | Result |
|---|---|
| `build.cmd` | Compiles the ASI, runs offline tests, then stages the plugin, INI and 18 language files in `dist\mods`. |
| `release.cmd` | Runs that build, then writes `VehiclePreview-1.0.1-VODKA.zip`, `VehiclePreview.asi` and `SHA256SUMS.txt` under `dist`. |
| `test-capture.cmd` | Rebuilds and runs the optional Windows Graphics Capture test against its own test window. Requires an interactive Windows desktop with capture support. |
| `test-pictures.cmd "X:\Game\data\ttdb\ui\ttdb_ui.ttpf"` | Optional legacy catalog check against your own local UI archive. Use the actual path on your machine. Keep all generated images local. |

`tools/locales.py` validates the 103 keys and placeholders in each dictionary, builds the English and German defaults and stages only the supported files. `tools/package.py` compares the binary from the simulated host with the build and staged ASI, checks embedded notices and version text, checks the INI and translations against source, then verifies each archive member. The ZIP starts at the level of `mods`.

## Test coverage

The default suite checks menu selection, record matching, empty slots, renaming, native panel data and cleanup, score changes, page switching, garage and hotel records, retry order, manual retakes, display scaling, frame composition, camera cleanup and time and weather restoration. The progress test draws synthetic UI in the build directory.

The host loads the actual ASI against a local test double. It checks compatibility guards, native mode without a real UI registry, legacy card interactions, language overrides and missing files. Native bindings are exercised separately in data model tests.

**Never install `build\sim\ViceHook.dll`.** It exists only for the test host. The game archive test can create local samples in `build`. Release packaging reads an explicit file list and excludes the test host, samples and game data.

## Source notes

- `src/story.hpp` contains the Story Mode program locator and checks the two owner records before native UI binding. `src/locale.hpp` is the text reader used by this plugin. Both headers are local to this repository.
- `showroom185.bmp` and `Numbers\rating171_*.bmp` identify compatible photo and digit formats. These names are independent of the public plugin version. `1.0.2.1` identifies the target game version and cache directory. Older photo names in the tests are deliberately rejected fixtures.
- The source includes the compiled-in lookup tables needed for model matching, edition labels and rating fallbacks. The release contains no original game archive, extracted pictures, saves, photo library or external dataset.

### Credits and optional table maintenance

The UI layout, menu visibility and rating comparisons draw on [WainkScanner by Says24](https://github.com/Says24/WainkScanner) at `0a7d46fbd33a`. `python tools\ratings.py path\to\ws_vehicle_db.luau` refreshes the numeric fallback from that revision and checks input integrity. [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook) supports the picker visibility hook. The plugin uses the [ViceHook interface](https://github.com/0x000NULL/vicehook).

The menu mapping and decoder use [Kerosene](https://github.com/ACDevkit/Kerosene) at `b811081d50ae3c2062f5ef79d50c26043cdca6e1`, including work from [bcpack-rs](https://github.com/Ahmet-Dedeler/bcpack-rs) and [silicon-rans](https://github.com/microsoft/silicon-rans). Geometry and paint references come from [chomp](https://github.com/dhannyell/chomp). Menu references include Leonidapedia's GameModes and Shared listings.

For optional catalog regeneration only, `tools/catalog.py` expects these local inputs under `build\ref`. It checks their identity before writing `src\catalog.inc`. The ordinary build uses the checked-in table.

| Source | Local filename |
|---|---|
| Leonidapedia vehicle menu metadata, revision `af50256f60` | `vehicle_data.zip` |
| Kerosene `data/vehicles.txt` | `k_data_vehicles.txt` |
| Kerosene `tools/re/vehicle_pictures/vehicle_pictures.tsv` | `k_tools_re_vehicle_pictures_vehicle_pictures.tsv` |

See [NOTICES.txt](../NOTICES.txt) and the [MinHook license](../third_party/minhook/LICENSE.txt). The notices are also embedded in the standalone ASI.
