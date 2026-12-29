# Nava (نوا)

Nava is an offline-first music player for Windows, written in [Blood](https://blood-lang.org) 0.0.23. It is the rewrite of Bloodify on the same architecture: a pure model with `state` / `on` / `draw`, and threads that talk only through channels.

**Status: foundation branch.** The window shell opens on six pages (Home, Library, Playlists, Inbox, Downloads, Settings). The library thread runs the SQLite + FTS5 catalog gate on a throwaway database and reports the result to the window; the window never opens SQL. Playback, import, browsing, search, playlists, downloads, Persian localization and visuals are not built yet. The earlier Bloodify app stays in `app/bloodify` for reference while the rewrite proceeds.

## How it is put together

- `main.blood`: starts the library thread and runs the window loop. Channels from other threads are drained between frames and applied to `State` on the window's own thread.
- `protocol.blood`: what crosses channels (`ToLibrary`, `News`).
- `state.blood`: everything the window shows, and pure changes to it.
- `on.blood`: messages from the window and the pure updates they make.
- `draw.blood`: the window, drawn from `State` alone.
- `catalog.blood`: schema version 1 (tracks, FTS5 full-text index kept in step by triggers), the on-disk gate (`probe`) and `Catalog`. Only the library thread owns a `Catalog`.

The five thread kinds Bloodify was built on remain the plan: the window, the library thread, the player, the workers, and the visualizer. Only the window and the library thread exist in this branch.

## Build and run

You need Windows x64, Blood 0.0.23, LLVM's `clang` and `lld-link`, and the C++ build tools of Visual Studio with the Windows SDK.

```powershell
powershell -ExecutionPolicy Bypass -File app\nava\build.ps1
out\Nava\Nava.exe
```

Check the catalog gate from the command line without opening a window:

```powershell
blood run nava.main -- --probe
blood run nava.main -- --probe D:\some\folder
```

It creates and removes a throwaway SQLite database, inserts a probe track, searches it through FTS5, and exits non-zero if SQLite or FTS5 is unusable. `blood run nava.main -- --version` prints the version.

Tests:

```powershell
blood test app/nava
```

They cover the catalog gate (both in memory and on the real disk), the catalog methods and triggers, state transitions, and the message loop between the library thread and the window.

## Where it keeps things

`%LOCALAPPDATA%\Nava` unless a folder is given. The gate's throwaway database is removed after it runs. Persistent settings, the real catalog and caches arrive in later branches.

Nava has no telemetry, no account requirement and no network traffic in this branch.
