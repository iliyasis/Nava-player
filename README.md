# Nava (نوا)

An offline-first music player for Windows, written in [Blood](https://blood-lang.org). Nava is the rewrite of Bloodify on the same architecture and is being built up branch by branch.

**Status: localization branch.** Nava opens a small native window with the six-page shell, checks that its on-disk catalog engine, SQLite with FTS5 through pure-Blood `bsqlite`, works on the machine, and speaks English (LTR) and Persian (RTL) with bundled Vazirmatn fonts. It starts in the language of the environment or Windows locale, lets you switch from the sidebar or Settings, and remembers the choice. The library thread owns the catalog and answers over channels; the window never touches SQL and never waits on another thread.

Not built yet: local playback, drag-and-drop import, browsing and search, playlists, online metadata and downloads, the local recommender, live suggestions and the visualizer. The earlier Bloodify app remains under `app/bloodify` for reference while the rewrite is in progress.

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

- `app/nava`: the new Nava app (window shell, library thread, catalog, i18n/RTL and bundled fonts)
- `app/bloodify`: the earlier Bloodify app, kept for reference during the rewrite
- `sound`, `visuals`, `vorbis`, `librespot`, `soloist`: reusable Blood packages carried over from the repository

[app/nava/README.md](app/nava/README.md) describes the app and the current branch in detail.

## Licence

MIT, see [LICENSE](LICENSE). [NOTICE](NOTICE) names what the project is built from. Vazirmatn is under the SIL Open Font License 1.1 (`app/nava/fonts/Vazirmatn-OFL.txt`).
