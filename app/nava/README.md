# Nava (نوا)

Nava is an offline-first music player for Windows, written in [Blood](https://blood-lang.org) 0.0.23. It is the rewrite of Bloodify on the same architecture: a pure model with `state` / `on` / `draw`, and threads that talk only through channels.

### Previewing the redesigned interface

Run `powershell -ExecutionPolicy Bypass -File app\nava\build.ps1 -Preview` from the repository root to build `out\Nava-Preview\Nava.exe` alongside the regular build. Pass `--home DIR` for a separate test library. The preview otherwise shares the usual Nava data directory.

- In **Add music**, choose one or more songs with Ctrl or Shift, or select a folder. Nava indexes the selection automatically. **Copy or move files** opens the optional review workflow.
- Search from the top of any page. **Ctrl+F** opens Library search. Both `artist:Parisa genre:Jazz` and `هنرمند:پریسا سبک:جاز` are supported. Home shortcuts open the album and artist grids or playlists. Album previews use embedded square artwork from a representative local file. The grid displays a placeholder when a cover is unavailable.
- **Play selection** queues the current recommendations. Drag the timeline to preview a time and release to seek. The speaker button mutes and restores volume. The queue button always opens the Queue tab.
- Choose **Settings → Reduce motion** to limit animations.
- **Settings → Library diagnostics** shows database status.

Home shows up to eight tracks and a reason for each. Clicking a suggestion replaces the queue with that one track. Library and search queue the current page; Playlists queues the entire list. Navigating away or editing the list preserves the queue.

## Offline library

Use **Add music → Scan PC** to scan fixed drives. The worker skips hidden entries, dot files, the Windows directory at each drive root, reparse points, offline placeholders, empty files and files over 256 MiB. It checks audio extensions and reads tags where available. A supported extension does not guarantee playback. Files remain at their original paths. Stop keeps completed imports. Repeated paths and byte-identical copies are skipped.

Home shows recent additions, recent playback starts, genre browsing and recommendations. Completed plays determine **My most played** (up to 50 tracks) and album rankings. **Yet to finish** offers up to 30 songs without a recorded completion. Counts start with this version. Click a collection to browse it or press its play icon to start the queue.

Use **+** beside a library track or in Player to choose an existing playlist or start a new one with that track. In **Playlists**, enter a unique name and choose **Create**. Use **Add tracks** to select multiple songs across pages and search results. The selection is saved in click order as a single undoable edit. Smart playlists use a local search rule such as `genre:jazz`.

Click the current track or its cover to open Player. The queue opens over the current page; close it with Escape or the close icon. Player suggests editing missing titles, artists and albums.

**Settings → Reset music library** requires confirmation. It stops playback and clears catalog entries, playlists, imports, listening history and tag restore history. Music files, written tags and preferences stay on disk. Reset is irreversible.

The library thread resolves tracks before saving the playlist collection as a single JSON value under `playlists.v1` in the catalog's `meta` table. The window applies edits immediately, waits for acknowledgement before accepting another edit and rolls back failed saves. Undo/Redo keeps up to 50 edits in memory for the session. Large playlists are displayed 25 rows at a time; the complete selected list is held in memory.

The library thread owns the SQLite + FTS5 catalog, answers browse and search requests over channels, and runs the import inbox. The Inbox page stages a folder or a single audio file, identifies each track from real tags plus conservative filename/folder hints, scores its confidence, and shows every candidate in a review queue. A reviewer can edit the metadata, save it, reject the candidate (leaving the source untouched), or approve it as a Copy or a Move into a collision-safe `Artist/Album/NN - Title.ext` layout. Staging uses BLAKE3 content hashes to avoid duplicate pending rows and flags matches against already-staged or approved files; approval re-hashes the source and refuses changed, missing, untitled or duplicate files.

## How it is put together

- `main.blood`: registers the bundled fonts, starts the library thread and runs the window loop. State changes that bump the browse request number or inbox request number become one `.Browse` or `.Inbox` order to the library thread; one-shot staging, edit, approve and reject actions become `.Import`, `.EditImport`, `.ApproveImport` and `.RejectImport`. Browse orders carry the search text when the Library page is searching. Answers arrive through `News` and are applied only on the window thread through `State.hear`, which drops stale replies. Language changes are written to `settings.json` beside the loop. The command line (`--probe`, `--import`, `--inbox`, `--approve`, `--reject`, `--search`, `--home`, `--lang`, `--version`) lives here too.
- `protocol.blood`: what crosses channels (`ToLibrary`, `News`, `BrowseRequest`, `BrowsePage`, `ImportMode`, `ImportFields`, `ImportRequest`, `ImportSummary`, `InboxRequest`, `InboxPage`, `EditImportRequest`, `ApproveRequest`, `RejectRequest`, `ImportAction`) and the plain browse/import data types.
- `search.blood`: pure search text parsing; turns typed text into a quoted-prefix FTS5 expression plus field filters for `title:`, `artist:`, `album_artist:`, `album:`, `genre:`, `label:` and `composer:`, strips operator/punctuation syntax, splits Persian words on ZWNJ, and caps the term count.
- `intake.blood`: reading candidates: tag extraction through `sound`, pure filename/folder heuristics, confidence scoring, BLAKE3 file hashing, audio-file discovery, and safe destination path building. Windows and POSIX separators are both understood.
- `importer.blood`: `stage_folder` — the library-thread staging pass over a folder or single audio file. It counts found, staged, already-pending, unreadable files and unreadable folders, applies the default destination when none is given, and reports stable error codes.
- `catalog.blood`: schema version 2 (`tracks`, FTS5 index kept in step by triggers, `imports` review queue with content hashes and statuses), the on-disk gate (`probe`), a v1→v2 migration that keeps tracks and search, `Catalog.groups`/`Catalog.tracks`/`Catalog.browse` for the Library page (`browse` routes a non-empty query to a paged full-text search instead of facet rows), and the review operations: `stage_import` (idempotent by content hash), `inbox` (paged pending rows with duplicate detection), `edit_import`, `reject_import`, and `approve_import` (re-hash source, refuse changed/missing/untitled/duplicate files, pick a collision-free path, copy, insert track + update import atomically, and remove the source only for Move). Only the library thread owns a `Catalog`.
- `state.blood`: everything the window shows, and pure changes to it: browse state including the current search text, inbox staging fields, paging, selected row and editable draft, one-shot action sequence numbers, notices and stable error codes.
- `on.blood`: messages from the window (including `SearchQuery`/`ClearSearch`, `ImportSource`, `ImportDest`, `StageImport`, `InboxPrev`/`InboxNext`, `OpenImport`, `SetImportMode`, `ImportDraft`, `SaveImport`, `ApproveImport`, `RejectImport`) and the pure updates they make.
- `draw.blood`: the window, drawn from `State` alone. Labels support English and Persian; paragraphs are wrapped in logical order and drawn as shaped, visual-order lines, and the root style mirrors the layout for Persian. The Library page draws the search bar (with Clear while searching), then either the search results card or the facet rail, breadcrumb/back header, group or track rows and pager; the Inbox page draws the staging card (source/destination fields, Stage button, counts), the review queue with confidence and duplicate indicators, and the bilingual RTL-safe metadata editor with Copy/Move, Save, Approve and Reject actions. Field placeholders are shaped for Persian.
- `i18n.blood`: the `Lang` and `Key` catalogues, English and Persian text, count phrases, and the pure locale-tag rules.
- `visual.blood`: pure Blood shaping of Persian/Arabic letters into presentation forms and UAX #9 reordering through `ui.tokens`; it turns logical text into the visual order `ui` draws.
- `locale.blood` + `win/locale.c`: the initial language from `NAVA_LANG`, `LC_ALL`, `LC_MESSAGES` or `LANG`, then the Windows UI language and user locale.
- `settings.blood`: `settings.json` in Nava's folder through `std.json`, with atomic writes.
- `fonts/`: Vazirmatn Regular, Medium, SemiBold and Bold, under the SIL Open Font License 1.1 (`Vazirmatn-OFL.txt`).
- `sound` (package): tag reader extended in this branch with genre, composer and label for ID3 (including TXXX keys), MP4, FLAC and WAV INFO.

`main.blood` starts the library, player, discovery worker and spectrum thread alongside the window. `player.blood` owns the playback decoder and speaker, consumes `ToPlayer` orders and reports heard positions, completion and failures through `News`. Each load has a ticket so late messages cannot advance a newer queue. The player buffers the next file on the same speaker and switches the displayed track when the speaker reaches its first frame. Slow opens or decoder delays can still interrupt playback.

### Player controls

- On Home and Player, Space toggles playback and Left/Right seek five seconds. Ctrl+Space toggles playback and Ctrl+Left/Right select the previous/next track. Windows media commands are handled when delivered to the window.
- Shuffle changes the upcoming order. Toggle again to restore the original order. Moving or removing a row commits the current order and disables shuffle. Changing modes or editing the queue reloads the track at its last reported position and can briefly interrupt audio.
- Volume, shuffle and repeat persist across normal exits. The queue lasts for this session.
- Lyrics uses embedded timestamps or a matching UTF-8 `.lrc` file up to 512 KiB. Click a timed line to seek. Square embedded JPEG/PNG artwork is decoded locally.
- Spectrum opens a Direct3D stage on the visualizer thread during playback. A stereo waveform and 32 bands follow the decoded audio. On Direct3D initialization or rendering errors the worker falls back to CPU spectrum bars. Leaving the panel or pausing releases the stage.
- Drop files or folders into the window to index them in place. This does not edit tags in the source files.

### Editing metadata

Click **Edit** beside a library track or **Edit track** in Player. The in-app dialog stays on that track if playback advances. Save updates the catalog. Closing discards unsaved changes.

For imported FLAC files, **Write tags to FLAC** and **Restore previous file tags** each require a second confirmation. Save catalog edits first. These operations change only the file, preserving the catalog values. Repeated title, artist and album fields are replaced by one value per field. Other Vorbis comments, pictures and encoded frames are preserved. Each write stores the previous comment block in the local catalog. Restore checks the whole-file hash and can step back through earlier writes across restarts.

Supported files are native FLAC up to 64 MiB with a single existing Vorbis comment block up to 1 MiB and a matching catalog hash. Keep backups and avoid editing the same file in another program during a write. A replacement can fail if the decoder or another process locks the file. After an interruption between file replacement and catalog update, the next file action checks the pending hash before proceeding.

### Windows release candidate

With the build prerequisites and WiX 5.0.2 on PATH, run `powershell -ExecutionPolicy Bypass -File app\nava\release.ps1`. Alternatively pass `-WixDll PATH` for the WiX CLI assembly with a compatible .NET runtime. The script builds an unsigned per-user MSI, portable ZIP and SHA-256 manifest in `out\release`. It unpacks the ZIP and checks the catalog location before copying the packages there.

The MSI installs under `%LOCALAPPDATA%\Programs\Nava` with a Start menu shortcut. Uninstalling leaves `%LOCALAPPDATA%\Nava` intact. Extract the ZIP to a writable folder before running it. The `portable.flag` file selects `Data` beside `Nava.exe` for settings, catalog, downloads and default imports. Explicit home paths take priority. Back up `Data` before replacing the portable folder. Existing catalog paths are absolute; moving the folder to another drive may require relinking files.

`--play PATH [--silent]` plays one local file without opening the catalog. Silent mode drives the decoder and speaker buffer without an output device. Exit codes: 0 for completion, 1 for playback failure, 2 for invalid arguments.

## Import and review

1. **Stage**: under **Copy or move files**, choose the destination and then the source folder, or run `--import` from the command line. Staging reads tags, estimates missing fields and records content hashes. To keep pending files in place instead, check individual rows and choose **Add selected**, or choose **Add all** across pages. Changed files and duplicates remain pending. Save any draft edits first.
2. **Review**: open a pending row in the Inbox editor. Title, artist, album artist, album, genre, year, label, composer, track and disc are editable; technical fields (source path, destination root, format, folder, duration, confidence, cover flag) stay as staged. Low confidence and duplicate warnings are shown before filing.
3. **Approve**: choose Copy (default) or Move and approve. The library thread re-hashes the source (refusing a changed or missing file), requires a title and destination, refuses files already filed or staged with the same bytes, chooses a collision-free name (`Title (2).ext` and onward), copies the file, inserts the track and updates the import atomically, then deletes the source only for Move.
4. **Reject**: marks the row rejected and leaves the source file untouched.


## Local search

The Library page searches the local catalog without a network. A non-empty query asks the library thread for a page of matching tracks from the FTS5 index; while searching, the facet rail is hidden, the result card shows the query, match count, rows and pager, and Clear returns to the facet view that was open before. Every word is matched as a prefix (so `par` finds Parisa) and all words must match. Known prefixes narrow a word to one column: `title:`, `artist:`, `album_artist:` (also `albumartist:`), `album:`, `genre:`, `label:` and `composer:`. Punctuation and FTS operators in typed text are treated as data, Persian ZWNJ splits words, and extra terms beyond 16 are ignored. Results are ordered by title and artist, then track id, so pages stay stable. The same behaviour is available headlessly through `--search`.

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
blood run nava.main -- --import D:\music D:\lib D:\nava-home   # stage folder/file; DEST and HOME optional
blood run nava.main -- --inbox D:\nava-home                    # list pending imports; HOME optional
blood run nava.main -- --approve ID copy D:\nava-home          # approve as copy (default) or move
blood run nava.main -- --approve ID move D:\nava-home
blood run nava.main -- --reject ID D:\nava-home                # reject a pending import
blood run nava.main -- --search "artist:parisa nava" D:\nava-home  # search the catalog; HOME optional
blood run nava.main -- --home D:\nava-home                     # open the window on another data folder
blood run nava.main -- --lang                                  # print the detected language
blood run nava.main -- --version
```

`--probe` creates and removes a throwaway SQLite database, inserts a probe track, searches it through FTS5, and exits non-zero if SQLite or FTS5 is unusable.

`--import SOURCE [DEST] [HOME]` stages every audio file in `SOURCE` (or the single audio file itself). When `DEST` is omitted the staged destination root is `<HOME>/Music` (or `%LOCALAPPDATA%\Nava\Music`). `--inbox [HOME]` lists pending rows with their confidence, metadata and source path. `--approve ID [copy|move] [HOME]` files a pending row with its staged metadata; use the Inbox window editor to change metadata before approving. `--reject ID [HOME]` marks it rejected. `--search QUERY [HOME]` prints the match count and up to 100 matching tracks with ids, metadata and paths using the same search rules as the Library page. `--home DIR` runs the window with `settings.json`, `catalog.db` and the default `Music` destination in `DIR` instead of `%LOCALAPPDATA%\Nava`.

Tests:

```powershell
blood test app/nava
```

They cover the catalog gate (both in memory and on the real disk), v1→v2 migration preserving tracks/FTS, catalog methods, grouping/filtering/paging and triggers, search query building (prefix terms, field prefixes, operator stripping, Persian/ZWNJ, term cap), catalog search (prefix, multi-word AND, field filters, paging, empty/invalid queries, spaces-only fallback to facet browse), tag/filename/folder heuristics, confidence, Windows/POSIX path handling, destination sanitizing and collision naming, staging idempotence, duplicate detection, edit/reject/approve copy+move, changed/missing/untitled source errors, inbox state transitions and stale answers, search state transitions and stale answers, the message loop between the library thread and the window (browse, search, import, review and file over real channels), every translation key and count phrase in both languages, locale detection, settings round-trips, and Persian shaping/reordering.

## Where it keeps things

`%LOCALAPPDATA%\Nava` unless `--home` is given. It holds `settings.json` and, once the catalog opens, `catalog.db` (SQLite with an FTS5 index). The gate's throwaway database is created beside it and removed after the check. Approved files go under `<data folder>\Music` by default, organized as `Album Artist\Album\NN - Title.ext`. Caches and downloaded metadata arrive in later branches.

Nava has no telemetry, no account requirement and no network traffic in this branch. Search runs entirely against the local catalog.
