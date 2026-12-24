# Security review

A review of TRIPPY, a single-player SDL2 game (~5,500 lines of C++). For a game, the attack surface
isn't a network or privileges — it's **memory safety** and **the files the game parses**, since a
player might open a save file or a room pack from someone else. Scope: the save-file parser, the
room/meta loader, the audio callback, and the procedural-asset code.

## Summary

The C++ is clean. It uses `std::string`/`std::vector` throughout, bounds-checks tile access, and
has none of the classic landmines (`strcpy`, `sprintf`, raw `memcpy`, manual `new[]`). The first
review fixed two issues with untrusted input; a second review found that the path fix was
incomplete and also hardened the build and release pipeline.

| Area | State |
|---|---|
| Save-file JSON parser | Safe — bounded, no nested recursion, `stod` guarded |
| Tile indexing (`Room::tileAt`) | Safe — out-of-range returns `Wall` |
| Audio callback / synth render | Safe — writes exactly `len/2` samples |
| Procedural textures (`putPixel`) | Safe — goes through `SDL_FillRect`, which clips |
| **Room name → file path** | **Fixed: now validated** |
| **Save coordinates → `int` cast** | **Fixed: now validated** |
| **Sprite, music and sfx names → file path** | **Fixed: now validated** |
| **Map dimensions** | **Fixed: capped at 512x512** |
| **Release pipeline** | **Hardened: see below** |

## Linux packaging notes

`TRIPPY_ASSETS` (an environment variable) chooses the asset folder; it is read only by the local
user's own process, and room names are still validated before they become paths under it. The
installer scripts write only under `$PREFIX` (default `~/.local`) and never run as root unless you
choose a system prefix.

## What's done well

- **The save parser is defensive.** The hand-written JSON reader is bounded by the input length at
  every step, doesn't recurse into nested objects (so no stack-overflow from deep input), wraps
  `std::stod` in try/catch, and unknown keys are skipped for forward compatibility. A corrupt save
  is reported and the game starts fresh rather than crashing.
- **Tile access can't go out of bounds.** `Room::tileAt` returns `Tile::Wall` for any coordinate
  outside the grid, so even a garbage player position can't cause an out-of-bounds read.
- **The audio callback is correctly sized.** `musicHook` renders exactly `len / 2` samples into the
  mixer's buffer (mono S16), and the synth's render loop writes exactly that many.
- **Procedural art is clip-safe.** `putPixel` draws through `SDL_FillRect`, which clips to the
  surface, so out-of-range pixel coordinates are dropped rather than written past the buffer.

## Findings and fixes

### Fixed — room name was used as a file path unchecked (`src/RoomLoader.cpp`)

`RoomLoader::load(name)` built `assets/maps/<name>.txt` directly from `name`. That name comes from
the save file's `room` field and from `transitions` / `void_to` values in `.meta` files — both of
which could arrive in a save or room pack from elsewhere. A name like `../../../../etc/hostname`
walked out of the maps folder.

Impact was low (the file is opened read-only and parsed as a tile map; its contents aren't shown or
sent anywhere), but it's a clear footgun. *Fix:* room names are now validated against the
characters real rooms use (`[A-Za-z0-9_-]`, up to 64 chars) and anything else is refused before any
file is opened. Every built-in room passes; verified at runtime that a traversal name is rejected.

### Fixed — unvalidated save coordinates reached an `int` cast (`src/Game.cpp`)

`player_x` / `player_y` were read from the save as doubles and applied with no range check. They are
later cast to `int` for the camera (`static_cast<int>(player_.x())`) and tile lookup (`tileX()`).
Casting a non-finite or out-of-`int`-range `double` to `int` is **undefined behaviour** in C++, so a
hand-edited save with, say, `"player_x": 1e18` was UB. *Fix:* on load, a coordinate that isn't
finite or lies outside the room's pixel bounds is dropped in favour of the room's default spawn.

### Fixed — sprite and music names were also used as file paths unchecked

The room-name fix missed three other untrusted strings: `inventory` ids in the save file, and
`npcs` / `items` ids and `music_mood` in `.meta` files. An absolute path or `../` in any of them
opened a `.png` or audio file outside `assets/`. On Windows a `\\host\share` name could probably
also have made the system contact another machine (not tested). *Fix:* one shared check
(`src/SafeName.h`) now guards every place a name becomes a path: rooms, sprites, sfx and music.
Unsafe sprite names get the usual generated placeholder.

### Fixed — image decoder chosen by file contents (`src/Assets.cpp`)

SDL_image picks a decoder from the file's contents, so a file named `.png` could reach the rarely
used XCF, PCX, LBM and similar parsers. *Fix:* sprites are only ever decoded as PNG, and release
builds compile no other image decoder.

### Fixed — small map files could request gigabytes (`src/RoomLoader.cpp`)

The grid is longest line x line count, so a 180 KB file could ask for 3.6 GB. *Fix:* maps over
512 tiles on either side are refused.

### Hardened — build and release pipeline

- Only the release job has a write token; jobs that compile downloaded code are read-only.
- SDL downloads are verified by SHA-256; actions and the Arch container are pinned by hash.
- The version string (which can come from a tag name) is checked before any job uses it.

## Residual / out of scope

- **FreeType:** SDL2_ttf 2.24.0, the newest 2.x release, bundles FreeType 2.13.2, which contains
  the code affected by CVE-2025-27363. It only runs for variable-font instances, which the game
  never selects, so it should not be reachable. Update SDL2_ttf when it bundles 2.13.3 or later.

- **`.meta` numeric fields** (`trip`, `melt`, …) are already clamped to `0..1`; slot lists and
  directions are validated. No action needed.
- **Real asset files** (PNG/OGG/etc.) are decoded by SDL_image / SDL_mixer; their safety is those
  libraries', and CI links pinned, checksummed versions.
- The game has no network code and no elevated privileges. The untrusted input is files a player
  gets from someone else: saves, room packs, art, fonts and music.
