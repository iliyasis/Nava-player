# Nava (نوا)

Nava is an offline-first music player for Windows, written in [Blood](https://blood-lang.org) 0.0.23. It is the rewrite of Bloodify on the same architecture: a pure model with `state` / `on` / `draw`, and threads that talk only through channels.

**Status: catalog and browse branch.** The window shell opens on six pages (Home, Library, Playlists, Inbox, Downloads, Settings), in English (left-to-right) or Persian (right-to-left), with a language switch in the sidebar and on the Settings page. The library thread runs the SQLite + FTS5 catalog gate, opens the real catalog, and answers browse requests over channels; the window never opens SQL. The Library page browses the catalog one facet at a time (Tracks, Albums, Artists, Album artists, Genres, Years, Labels, Composers, Formats, Folders), opens a group to list its tracks, pages long results, and shows an Unknown group when a facet is empty. A provisional folder scan (`--scan DIR`) populates the catalog from file names so browsing can be tried before the real importer lands: it derives only the title (file stem), format and folder and never overwrites an existing row. Playback, tag import/review, full-text search, playlists, downloads and visuals are not built yet. The earlier Bloodify app stays in `app/bloodify` for reference while the rewrite proceeds.

## How it is put together

- `main.blood`: registers the bundled fonts, starts the library thread and runs the window loop. A state change that bumps the browse request number is sent once to the library thread as a `.Browse` order; pages arriving from the thread are applied through `State.hear`, which ignores any answer older than the newest request. A language change is written to `settings.json` beside the loop. The command line (`--probe`, `--scan`, `--home`, `--lang`, `--version`) lives here too.
- `protocol.blood`: what crosses channels (`ToLibrary`, `News`, `BrowseRequest`, `BrowsePage`) and the plain browse data types (`Facet`, `GroupRow`, `TrackRow`, `BrowseRow`).
- `state.blood`: everything the window shows, and pure changes to it, including the browse state (facet, group, paging, loading, error) and its transitions.
- `on.blood`: messages from the window and the pure updates they make.
- `draw.blood`: the window, drawn from `State` alone. Every label comes from `i18n`; paragraphs are wrapped in logical order and drawn as shaped, visual-order lines, and the root style mirrors the layout for Persian. The Library page draws the facet rail, the breadcrumb/back header, group or track rows, the pager, and loading/empty/error states.
- `i18n.blood`: the `Lang` and `Key` catalogues, English and Persian text, count phrases, and the pure locale-tag rules.
- `visual.blood`: pure Blood shaping of Persian/Arabic letters into presentation forms and UAX #9 reordering through `ui.tokens`; it turns logical text into the visual order `ui` draws.
- `locale.blood` + `win/locale.c`: the initial language from `NAVA_LANG`, `LC_ALL`, `LC_MESSAGES` or `LANG`, then the Windows UI language and user locale.
- `settings.blood`: `settings.json` in Nava's folder through `std.json`, with atomic writes.
- `catalog.blood`: schema version 1 (tracks, FTS5 full-text index kept in step by triggers), the on-disk gate (`probe`) and `Catalog`. `Catalog.groups` groups by one facet (including empty values as the Unknown group, years newest first, albums by album artist), `Catalog.tracks` filters and pages tracks in a stable order, `Catalog.browse` turns either into a `BrowsePage`, and `Catalog.add_scanned` inserts new paths without touching existing rows. Only the library thread owns a `Catalog`.
- `scan.blood`: the provisional recursive folder scan behind `--scan` (skips hidden entries and symlinks, recognises common audio extensions, derives title/format/folder only).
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

`settings.json` lives at `%LOCALAPPDATA%\Nava\settings.json` (or `--home DIR`); delete it to return to automatic detection.

## Command line

```powershell
blood run nava.main -- --probe              # check SQLite + FTS5
blood run nava.main -- --probe D:\some\dir
blood run nava.main -- --scan D:\music      # provisional scan into the default catalog
blood run nava.main -- --scan D:\music D:\nava-home
blood run nava.main -- --home D:\nava-home  # open the window on another data folder
blood run nava.main -- --lang               # print the detected language
blood run nava.main -- --version
```

`--probe` creates and removes a throwaway SQLite database, inserts a probe track, searches it through FTS5, and exits non-zero if SQLite or FTS5 is unusable.

`--scan DIR [HOME]` walks `DIR` recursively and inserts audio files that are not in the catalog yet, printing how many files were found, added and now in the catalog. It is a provisional stand-in for the importer: titles come from file names, other tag fields stay empty until the import branch fills them, and re-scanning never overwrites existing rows. `--home DIR` runs the window with `settings.json` and `catalog.db` in `DIR` instead of `%LOCALAPPDATA%\Nava`.

Tests:

```powershell
blood test app/nava
```

They cover the catalog gate (both in memory and on the real disk), the catalog methods, grouping/filtering/paging and triggers, the scan's insert-only behaviour, browse state transitions and stale-page handling, the message loop between the library thread and the window (including real browse requests and answers), every translation key and count phrase in both languages, locale detection, settings round-trips, and Persian shaping/reordering.

## Where it keeps things

`%LOCALAPPDATA%\Nava` unless `--home` is given. It holds `settings.json` and, once the catalog opens, `catalog.db` (SQLite with an FTS5 index). The gate's throwaway database is created beside it and removed after the check. Caches and downloaded metadata arrive in later branches.

Nava has no telemetry, no account requirement and no network traffic in this branch.
