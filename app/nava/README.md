# Nava (نوا)

Nava is an offline-first music player for Windows, written in [Blood](https://blood-lang.org) 0.0.23. It is the rewrite of Bloodify on the same architecture: a pure model with `state` / `on` / `draw`, and threads that talk only through channels.

**Status: localization branch.** The window shell opens on six pages (Home, Library, Playlists, Inbox, Downloads, Settings), in English (left-to-right) or Persian (right-to-left), with a language switch in the sidebar and on the Settings page. The library thread runs the SQLite + FTS5 catalog gate on a throwaway database and reports the result to the window; the window never opens SQL. Playback, import, browsing, search, playlists, downloads and visuals are not built yet. The earlier Bloodify app stays in `app/bloodify` for reference while the rewrite proceeds.

## How it is put together

- `main.blood`: registers the bundled fonts, starts the library thread and runs the window loop. Channels from other threads are drained between frames and applied to `State` on the window's own thread. A language change is written to `settings.json` beside the loop.
- `protocol.blood`: what crosses channels (`ToLibrary`, `News`).
- `state.blood`: everything the window shows, and pure changes to it.
- `on.blood`: messages from the window and the pure updates they make.
- `draw.blood`: the window, drawn from `State` alone. Every label comes from `i18n`; paragraphs are wrapped in logical order and drawn as shaped, visual-order lines, and the root style mirrors the layout for Persian.
- `i18n.blood`: the `Lang` and `Key` catalogues, English and Persian text, and the pure locale-tag rules.
- `visual.blood`: pure Blood shaping of Persian/Arabic letters into presentation forms and UAX #9 reordering through `ui.tokens`; it turns logical text into the visual order `ui` draws.
- `locale.blood` + `win/locale.c`: the initial language from `NAVA_LANG`, `LC_ALL`, `LC_MESSAGES` or `LANG`, then the Windows UI language and user locale.
- `settings.blood`: `settings.json` in Nava's folder through `std.json`, with atomic writes.
- `catalog.blood`: schema version 1 (tracks, FTS5 full-text index kept in step by triggers), the on-disk gate (`probe`) and `Catalog`. Only the library thread owns a `Catalog`.
- `fonts/`: Vazirmatn Regular, Medium, SemiBold and Bold, under the SIL Open Font License 1.1 (`Vazirmatn-OFL.txt`).

The five thread kinds Bloodify was built on remain the plan: the window, the library thread, the player, the workers, and the visualizer. Only the window and the library thread exist in this branch.

## Build and run

You need Windows x64, Blood 0.0.23, LLVM's `clang` and `lld-link`, and the C++ build tools of Visual Studio with the Windows SDK.

```powershell
powershell -ExecutionPolicy Bypass -File app\nava\build.ps1
out\Nava\Nava.exe
```

The build copies the Vazirmatn fonts to `out\Nava\fonts` and their licence into `out\Nava\NOTICES.txt`.

### Language

The first run follows the environment (`NAVA_LANG`, `LC_ALL`, `LC_MESSAGES`, `LANG`, in that order), then the Windows display language and regional format: a Persian tag or Persian Windows starts in Persian, everything else in English. The language toggle in the sidebar or Settings page switches at once and is remembered in `settings.json`; a saved choice wins on the next start.

```powershell
$env:NAVA_LANG = 'fa'; out\Nava\Nava.exe   # Persian when nothing is saved yet
blood run nava.main -- --lang              # print the detected language without a window
```

`settings.json` lives at `%LOCALAPPDATA%\Nava\settings.json`; delete it to return to automatic detection.

## Command line

```powershell
blood run nava.main -- --probe              # check SQLite + FTS5
blood run nava.main -- --probe D:\some\dir
blood run nava.main -- --lang               # print the detected language
blood run nava.main -- --version
```

`--probe` creates and removes a throwaway SQLite database, inserts a probe track, searches it through FTS5, and exits non-zero if SQLite or FTS5 is unusable.

Tests:

```powershell
blood test app/nava
```

They cover the catalog gate (both in memory and on the real disk), the catalog methods and triggers, state transitions, the message loop between the library thread and the window, every translation key in both languages, locale detection, settings round-trips, and Persian shaping/reordering.

## Where it keeps things

`%LOCALAPPDATA%\Nava` unless a folder is given. It holds `settings.json`; the gate's throwaway database is removed after it runs. The real catalog and caches arrive in later branches.

Nava has no telemetry, no account requirement and no network traffic in this branch.
