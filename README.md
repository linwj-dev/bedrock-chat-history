# chat-history

A LeviLamina server mod that records public chat and replays the most recent messages to players when they join.

## Features

- Records public chat from `PlayerChatEvent` (player name, message, Unix timestamp).
- Replays the latest `showOnJoin` messages in gray (`§7`) to a player on join, oldest first.
- Messages cancelled by other mods (blocked or filtered) are never recorded.
- Records are persisted to `mods/chat-history/data/history.json` and flushed to disk on every message; entries beyond `maxRecords` are dropped.
- Saves once more when the mod is disabled or unloaded.

## Requirements

- LeviLamina `26.60.x` (BDS `1.26.60.6` server). This project is built and verified against `26.60.8`; other patch releases in the same line should work as is.
- Other version lines (for example `26.51.x`) require changing the `levilamina` version in [xmake.lua](xmake.lua) and rebuilding.
- Build toolchain: xmake + clang-cl (Visual Studio).

## Build

```powershell
xmake
```

The output goes to `bin/chat-history/` (`chat-history.dll` and `manifest.json`). The version in `manifest.json` comes from the latest git tag in the form `vX.Y.Z`; without a parsable tag it falls back to `0.0.0`.

## Install

Copy the whole `bin/chat-history` directory into the server's `mods/` directory and restart the server.

## Configuration

`mods/chat-history/config/config.json`, created with default values on first start:

```json
{
  "version": 1,
  "showOnJoin": 20,
  "maxRecords": 100
}
```

| Field | Meaning | Notes |
| --- | --- | --- |
| `showOnJoin` | Number of messages replayed on join | Values of 0 or less are treated as 20 |
| `maxRecords` | Maximum number of records kept | Values of 0 or less are treated as 100 |

The configuration is read during the mod's `load` stage, so a server restart or mod reload is required after editing it.

## Data

`mods/chat-history/data/history.json`:

```json
{
  "records": [
    { "player": "Steve", "message": "hello", "time": 1730000000 }
  ]
}
```

If the file is missing, empty, corrupted, or has an unexpected shape, the mod starts with an empty history.

## Behavior

- Only `PlayerChatEvent` is recorded. Vanilla private messages (`/tell`, `/msg`, and similar) go through the command channel and do not fire this event, so they are not recorded. If another mod publishes private or custom messages through `PlayerChatEvent`, those will be recorded and replayed to every joining player.
- The chat listener uses `EventPriority::Lowest`, so it runs after the filters of other mods. LeviLamina stops calling further listeners once an event is cancelled, so blocked messages never enter the history.
- Replayed text is identical to the original message and is not escaped, so `§` formatting codes in a message take effect in the replay.
- The mod registers no commands or permission nodes and makes no network requests.

## Security Notes

- No path, command, or format string is controllable by external input: file paths are fixed inside the mod's config and data directories, and replay uses a constant `std::format` string with the message passed as an argument.
- The history file is read and written by this mod only. Anyone who can modify `mods/chat-history/data/history.json` can forge replayed messages under any player name, so keep the mod directory writable only by the account running the server.

## Project Layout

| File | Purpose |
| --- | --- |
| `src/mod/ChatHistoryMod.{h,cpp}` | Mod entry point, config loading, listener registration |
| `src/mod/ChatHistory.{h,cpp}` | In-memory record storage and persistence |
| `src/mod/Config.h` | Configuration structure |
| `src/mod/MemoryOperators.cpp` | Hooks into LeviLamina's memory allocators |
| `manifest.json` | Mod manifest template |
| `xmake.lua` | Build configuration |
