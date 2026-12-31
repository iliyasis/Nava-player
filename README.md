# Nava (نوا)

An offline-first music player for Windows, written in [Blood](https://blood-lang.org). Nava is the rewrite of Bloodify on the same architecture and is being built up branch by branch.

**Status: optional online tools.** Nava starts offline. Enable online tools in Settings or Downloads to search MusicBrainz, Spotify, SoundCloud and Wikimedia Commons. Spotify and SoundCloud offer browser search without credentials. The Inbox can look up metadata by title or fingerprint. Downloads are restricted to supported Commons audio explicitly marked CC0 and require a click. See [setup and privacy](app/nava/README.md#optional-online-tools).

Home suggests up to eight library tracks based on the current selection and recent plays. Each suggestion explains its match. Clicking one starts a single-track queue. Listening history stays in the local catalog and can be cleared from Home.

Click a Library or search result track to queue the current page in display order. Playback starts at that track and advances to the end of the page. The persistent bar supports pause, resume, previous, next, seek and volume in English (LTR) and Persian (RTL).

In Playlists, enter a unique name and click Create. Leave the search field blank to add the current track manually, or enter a local search such as `genre:jazz` to create a smart playlist. Click a playlist track to queue the entire list. Undo and Redo cover playlist edits during the current session.

The library thread owns the catalog (SQLite with FTS5 through pure-Blood `bsqlite`), answers browse, search and inbox requests over channels, reads real tags through `sound` plus conservative filename/folder hints, scores candidate confidence, and shows a review queue. The Inbox page stages a folder or single audio file, lets a reviewer edit metadata, reject a candidate (source untouched), or approve it as a Copy or Move into a collision-safe `Artist/Album/NN - Title.ext` layout. Approval re-hashes the source and refuses changed, missing, untitled or duplicate files; content hashes also drive duplicate warnings and idempotent staging. The Library page lists Tracks, Albums, Artists, Album artists, Genres, Years, Labels, Composers, Formats and Folders, opens any group to its tracks, pages results, keeps an Unknown group for empty fields, and has a local full-text search bar with prefix terms and field filters (`title:`, `artist:`, `album_artist:`, `album:`, `genre:`, `label:`, `composer:`) in both English and Persian.

The Player page includes queue editing, shuffle and repeat, a ten-band equalizer, lyrics and a Direct3D visualizer with a CPU fallback. Drop files or folders onto the Windows window to stage them for Inbox review. **Player → Details** edits catalog metadata and optionally writes tags to supported FLAC files with restore history. See [Nava’s guide](app/nava/README.md) for file limits and Windows installer and portable builds. The earlier Bloodify app remains under `app/bloodify` for reference.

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

Stage and review imports from the command line (optionally in a separate data folder):

```powershell
out\Nava\Nava.exe --import D:\music D:\lib D:\nava-home
out\Nava\Nava.exe --inbox D:\nava-home
out\Nava\Nava.exe --approve 1 copy D:\nava-home
out\Nava\Nava.exe --reject 2 D:\nava-home
out\Nava\Nava.exe --search "artist:parisa nava" D:\nava-home
out\Nava\Nava.exe --play D:\Music\example.wav
out\Nava\Nava.exe --home D:\nava-home
```

The same flow is in the Inbox page: type a source folder or audio file, choose a destination (default `<home>\Music`), stage it, review and edit metadata, then Copy/Move approve or reject. Search is in the Library page: type to search the local catalog, use field prefixes to narrow, and Clear to return to facet browsing.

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

- `app/nava`: the new Nava app (window shell, library thread, catalog browse and local search, tag intake and import inbox, i18n/RTL and bundled fonts)
- `app/bloodify`: the earlier Bloodify app, kept for reference during the rewrite
- `sound`, `visuals`, `vorbis`, `librespot`, `soloist`: reusable Blood packages carried over from the repository

[app/nava/README.md](app/nava/README.md) describes the app and the current branch in detail.

## Licence

MIT, see [LICENSE](LICENSE). [NOTICE](NOTICE) names what the project is built from. Vazirmatn is under the SIL Open Font License 1.1 (`app/nava/fonts/Vazirmatn-OFL.txt`).
