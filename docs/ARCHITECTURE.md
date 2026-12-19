# ASHI Studio architecture

## Layers

1. **Core** (`src/core`, Qt Core only). Pure C++ with no GUI dependency.
   - `Timeline`: tracks and clips, all times in integer milliseconds. Enforces
     non-overlap per track and keeps clips sorted. Every mutator validates
     before changing state.
   - `Project` / `saveProject` / `loadProject`: versioned JSON (`formatVersion`).
     Saves go through `QSaveFile`, so a crash cannot leave a truncated file.
   - `media_probe`: runs `ffprobe -print_format json`. Parsing is separate from
     process execution so it can be tested with fixed JSON.
   - `effects`: registry mapping effect ids to FFmpeg filter fragments.
   - `export`: pure function `buildExportArgs` turns the timeline into one
     `filter_complex` graph. `ExportRunner` runs it asynchronously and parses
     `-progress pipe:1` output.
2. **Bridge** (`src/ui`). `ProjectController` exposes the core to QML as a
   context object. It owns the open project, selection (tracked by clip id, so
   it survives re-sorting), the playhead, and undo history. Each edit calls
   `beginEdit()` first, and a failed edit pops that snapshot again.
3. **Interface** (`qml`). Components read model data through `tracks`,
   `effects`, and similar properties. Drags preview with local offsets and
   commit on release, because committing mid-drag would rebuild the delegate
   being dragged.

## Decisions

- **FFmpeg as processes, not libraries.** This keeps the Windows build to Qt
  plus two bundled executables, with no libav headers or import libraries to
  match. The cost is an extra process per probe and export. Replacing these
  later changes only `media_probe.cpp` and `export.cpp`.
- **Snapshot undo.** Projects are small value types, so a full copy per edit
  is cheap and cannot drift from the real state. Command-based undo would save
  memory only on very large projects.
- **Qt 6.4 compatibility.** The code avoids APIs newer than 6.4 where it can
  (no `loadFromModule` without a version check, no `RadialGradient`, no
  `MultiEffect`). CI targets 6.7.3.
- **Theme as a JavaScript module.** A QML singleton caused a Qt 6.4 cache hang,
  so design tokens live in `Theme.js` with `.pragma library`.

## Next steps

Multi-track preview, keyframes (a property-track model in core, with the
Graph Editor on top), and effect parameters. These need a parameter schema per
effect, which the current registry does not have yet.
