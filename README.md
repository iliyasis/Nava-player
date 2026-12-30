# Nava (نوا)

An offline-first music player for Windows, written in [Blood](https://blood-lang.org). Nava is the rewrite of Bloodify on the same architecture and is being built up branch by branch.

**Status: catalog and browse branch.** Nava opens a native window with the six-page shell, speaks English (LTR) and Persian (RTL) with bundled Vazirmatn fonts, and browses its on-disk catalog. The library thread owns the catalog (SQLite with FTS5 through pure-Blood `bsqlite`), answers browse requests over channels, and the Library page lists Tracks, Albums, Artists, Album artists, Genres, Years, Labels, Composers, Formats and Folders, opens any group to its tracks, pages results, keeps an Unknown group for empty fields, and works right-to-left in Persian. A provisional `--scan DIR` populates the catalog from a folder of audio files until the real importer arrives.

Not built yet: local playback, drag-and-drop tag import and review, full-text search, playlists, online metadata and downloads, the local recommender, live suggestions and the visualizer. The earlier Bloodify app remains under `app/bloodify` for reference while the rewrite is in progress.

## Build (Windows)

Requirements: Windows x64, Blood 0.0.23, LLVM `clang`/`lld-link`, and the Visual Studio C++ build tools with the Windows SDK.

```powershell
powershell -ExecutionPolicy Bypass -File app\nava\build.ps1
out\Nava\Nava.exe
```

Run the catalog gate headlessly:

```powershell
blood run nava.main -- --probe
```

Populate a catalog with the provisional folder scan (file names and formats only; never overwrites existing rows), optionally in a separate data folder:

```powershell
out\Nava\Nava.exe --scan D:\music
out\Nava\Nava.exe --scan D:\music D:\nava-home
out\Nava\Nava.exe --home D:\nava-home
```

Check language detection, or force the initial language:

```powershell
blood run nava.main -- --lang
$env:NAVA_LANG = 'fa'; out\Nava\Nava.exe
```

Run the tests:

```powershell
blood test app/nava
```

## Layout

- `app/nava`: the new Nava app (window shell, library thread, catalog and browse, provisional scan, i18n/RTL and bundled fonts)
- `app/bloodify`: the earlier Bloodify app, kept for reference during the rewrite
- `sound`, `visuals`, `vorbis`, `librespot`, `soloist`: reusable Blood packages carried over from the repository

[app/nava/README.md](app/nava/README.md) describes the app and the current branch in detail.

## Licence

MIT, see [LICENSE](LICENSE). [NOTICE](NOTICE) names what the project is built from. Vazirmatn is under the SIL Open Font License 1.1 (`app/nava/fonts/Vazirmatn-OFL.txt`).
