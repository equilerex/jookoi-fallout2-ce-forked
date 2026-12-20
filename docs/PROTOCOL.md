# Test Agent Wire Protocol (`--test-agent`)

Authoritative specification for the JSON-lines protocol implemented in `src/test_agent.cc` and consumed by `jookoi-fallout2-testrunner`.

## Contents

- [Transport and lifecycle](#transport-and-lifecycle)
- [Commands from the driver](#commands-from-the-driver)
- [Messages from the engine](#messages-from-the-engine)
- [Screen names](#screen-names)
- [Direct state commands](#direct-state-commands)
- [Protocol v3 commands](#protocol-v3-commands)

## Transport and lifecycle

- **Activation:** start `fallout2-ce.exe --test-agent=<port>` (optional `--test-window=hidden`). Without `--test-agent`, the agent stays completely inert.
- **Connection:** the engine connects as a TCP client to `127.0.0.1:<port>` after engine initialization (`testAgentInit`). Nothing listens inside the game process.
- **Framing:** newline-delimited JSON (`\n`), max inbound command line length `4095` bytes.
- **Handshake:** on connect, the engine sends:
  ```json
  {"type":"hello","protocol":1}
  ```
- **Polling:** commands are read non-blockingly from a ticker (`tickersAdd`), so they work across all modal loops (field, dialog, combat, world map, menus).
- **Encoding:** valid multi-byte UTF-8 sequences are preserved in text telemetry lines (`monitor`, `dialog`, `float`), and single legacy CP1252/Latin-1 bytes (`>= 0x80`) are escaped as `\u00xx` so no bytes are dropped.

> [!NOTE]
> Inbound commands are parsed with fixed `sscanf` patterns in `testAgentHandleCommand`. Field order and spacing must match the exact forms below until the parser is upgraded.

---

## Commands from the driver

| Command | Exact JSON format | Response / Effect |
|---|---|---|
| `key` | `{"cmd":"key","code":<int>}` | Enqueues synthetic engine key event (`enqueueInputEvent`). No response line. |
| `observe` | `{"cmd":"observe"}` or `{"cmd":"observe","radius":<int>}` | Sends `{"type":"observe",...}` for world map or current local map (default radius `kObserveRadius`). |
| `teleport` | `{"cmd":"teleport","map":"<name>","tile":<int>,"elevation":<int>}` | Calls `mapSetTransition` and sends `{"type":"teleport","ok":true\|false}`. |
| `point` | `{"cmd":"point","tile":<int>,"beside":<0\|1>}` | Sends screen coordinates `{"type":"point","tile":<int>,...}` for `tile` (or adjacent hex when `beside` is `1`). |
| `toward` | `{"cmd":"toward","tile":<int>}` | Sends `{"type":"point","tile":<int>,...}` for the farthest on-screen hex on the path toward `tile`. |
| `center` | `{"cmd":"center","tile":<int>}` | Scrolls view to `tile` (`tileSetCenter`). Sends `{"type":"center","ok":true\|false}`. |
| `mouse` | `{"cmd":"mouse","x":<int>,"y":<int>,"left":<0\|1>,"right":<0\|1>}` | Sets synthetic mouse position and button state directly. No response line. |
| `click` | `{"cmd":"click","x":<int>,"y":<int>,"button":"left"\|"right"}` | Moves cursor, pauses speed scaling during click, presses/releases button, waits for action completion, then sends `{"type":"action-done",...}`. Fails with `error` if fullscreen/relative mouse or an action is already running. |
| `speed` | `{"cmd":"speed","percent":<int>}` | Sets game speed scaling (100 to 1000). Sends `{"type":"speed"}`. |
| `slot` | `{"cmd":"slot","slot":<0..9>}` | Sets quick-save slot (`lsgSetQuickSlot`). Sends `{"type":"slot"}`. |
| `loaded` | `{"cmd":"loaded"}` | Removes `WS_EX_NOACTIVATE` from the game window so the user can focus it manually. Sends `{"type":"loaded"}`. |
| `screenshot` | `{"cmd":"screenshot","file":"<path>"}` | Captures PNG via `takeScreenshot`. Sends `{"type":"screenshot-done"}`. |
| `eval` | `{"cmd":"eval","file":"<path.int>"}` | Loads and runs a compiled `.int` script's `start` procedure. Sends `{"type":"eval-done","ran":true\|false}`. Script can return values via `debug_msg("@eval <id> <value>")`. |
| `crash` | `{"cmd":"crash"}` | Triggers an intentional null-pointer dereference to test crash-dump reporting. |

Unknown commands return:
```json
{"type":"error","message":"unknown command"}
```

---

## Messages from the engine

### Control and query responses

| `type` | Fields | When emitted |
|---|---|---|
| `hello` | `protocol` (`1`) | Once on TCP connect |
| `heartbeat` | `screen`, `ms` | On screen change or every heartbeat interval |
| `observe` | `screen:"worldmap"`, `player`, `areas` (world map) OR `map`, `player`, `objects` (local map) | Response to `observe` |
| `point` | `tile`, `x`, `y` (when visible) | Response to `point` or `toward` (`tile: -1` if none) |
| `action-done` | `reason`, `from`, `tile` | When a `click` action finishes |
| `teleport` | `ok` | Response to `teleport` |
| `center` | `ok` | Response to `center` |
| `speed` | (none) | Response to `speed` |
| `slot` | (none) | Response to `slot` |
| `loaded` | (none) | Response to `loaded` |
| `screenshot-done` | (none) | Response to `screenshot` |
| `eval` | `id`, `value` | Intercepted from `debug_msg("@eval <id> <value>")` in `opDebugMessage` |
| `eval-done` | `ran` | Response to `eval` |
| `error` | `message` | Invalid command or invalid precondition (e.g. `not in game`) |
| `crash` | `code`, `dump` (`"test-agent-crash.dmp"`) | Unhandled Windows SEH exception |

### Async telemetry and engine events

| `type` | `name` / Fields | Source in engine |
|---|---|---|
| `monitor` | `text` | Message window (`displayMonitorAddMessage`, `src/display_monitor.cc`) |
| `dialog` | `reply`, `options` | Active dialog text and choices (`src/game_dialog.cc`) |
| `float` | speaker info, `text` | Floating text over objects (`textObjectAdd`, `src/text_object.cc`) |
| `popup` | `text` | Modal message box (`showMessageBox`, `src/dbox.cc`, suppressed in test mode) |
| `issue` | `text` | Debug log lines matching error patterns (`src/debug.cc`) |
| `event` | `name:"script"`, `proc`, `script`, `sid`, `instance`, `tile`, `target` | Standard script procedure dispatch (`src/scripts.cc`); `sid` is 1-based `scripts.lst` index, `instance` is owner object ID |
| `event` | `name:"door-opened" \| "door-closed"`, `tile` | Door state change (`src/proto_instance.cc`) |
| `event` | `name:"variable"`, `id`, `from`, `to` | Global variable write (`src/game.cc`) |
| `event` | `name:"combat-start" \| "combat-end"`, `combatants` | Combat lifecycle (`src/combat.cc`) |
| `event` | `name:"attack"`, `by`, `at`, `hit`, `damage` | Combat attack resolution (`src/combat.cc`) |
| `event` | `name:"flee"`, `who` | Critter flee trigger (`src/combat_ai.cc`) |
| `event` | `name:"hook"`, `hook`, `scripts`, `args`, `returns` | One per sfall hook call (`ScriptHookCall::reportToTestAgent`, `src/sfall_script_hooks.cc`) |
| `event` | `name:"script_error"`, `script`, `proc`, `offset`, `procOffset`, `opcode`, `parent`, `message`, `count`, `first`, `last` | Script error call site (`testAgentHandleScriptError`, called from `programPrintError`, `scriptError`, `scriptPredefinedError`). `offset` is the bytecode offset of the failing opcode, `procOffset` the offset inside `proc`, `opcode` the interpreter opcode, `parent` the calling script or empty. Identical errors (same script, offset and message) are counted. The event is sent for occurrence 1, 2, 4, 8 and so on, with `count`, and `first` and `last` in milliseconds since start |
| `event` | `name:"script_error_summary"` (same fields) | Sent once per repeated error when the game exits |

---

## Screen names

Derived from `GameMode` flags plus explicit overrides: `main-menu`, `movie` (auto-skipped via `KEY_ESCAPE`), `field`, `dialog`, `combat`, `worldmap`, `inventory`, `loot`, `barter`, `pipboy`, `charscreen`, `options`, `loadsave`, `unknown`.

---

## Direct state commands

These commands require `--test-agent=<port>` and are inert during normal gameplay. The v2 state commands remain supported; `hello` reports the current protocol version and capabilities.

| Command | Response | Notes |
|---|---|---|
| `{"cmd":"hello"}` | `{"type":"hello","version":3,"capabilities":["gvar","mvar","stat","skill","perk","traits","seed_rng","read_state","state_delta","trace_branch","list_actions","path_query","perform_action"]}` | Version and capability negotiation |
| `{"cmd":"get_gvar","id":N}` | `{"type":"gvar","id":N,"value":V}` | Read global variable |
| `{"cmd":"set_gvar","id":N,"value":V}` | `{"type":"gvar","id":N,"value":V,"ok":bool}` | Write global variable |
| `{"cmd":"get_mvar","id":N}` | `{"type":"mvar","id":N,"value":V,"ok":bool}` | Read current map variable |
| `{"cmd":"set_mvar","id":N,"value":V}` | `{"type":"mvar","id":N,"value":V,"ok":bool}` | Write current map variable |
| `{"cmd":"get_stat","stat":S}` | `{"type":"stat","stat":S,"value":V,"base":B,"ok":bool}` | Read `gDude` effective and base stat |
| `{"cmd":"set_stat","stat":S,"value":V}` | `{"type":"stat","stat":S,"value":V,"ok":bool}` | Set `gDude` base stat |
| `{"cmd":"get_skill","skill":S}` | `{"type":"skill","skill":S,"value":V,"ok":bool}` | Read `gDude` skill value |
| `{"cmd":"get_perk","perk":P}` | `{"type":"perk","perk":P,"rank":R,"ok":bool}` | Read `gDude` perk rank |
| `{"cmd":"get_traits"}` | `{"type":"traits","trait1":T1,"trait2":T2}` | Read selected player traits |
| `{"cmd":"set_traits","trait1":T1,"trait2":T2}` | `{"type":"traits","trait1":T1,"trait2":T2,"ok":true}` | Set selected player traits |
| `{"cmd":"seed_rng","seed":N}` | `{"type":"seed_rng","seed":N,"ok":true}` | Seed engine PRNG (`randomSeedPrerandom`) |
| `{"cmd":"return_to_menu"}` | `{"type":"return_to_menu","ok":true}` | Return through normal game cleanup to the main menu without restarting the engine process; the runner may then start a fresh New Game. |

---

## Protocol v3 commands

All commands below use flexible key-value JSON parsing (field order independent) and respect the 4095-byte inbound line limit.

| Command | Response | Notes |
|---|---|---|
| `{"cmd":"read_state","keys":[...]}` (or `"key":"..."`) | `{"type":"state","ok":true,"revision":R,"dropped":D,"screen":S,"map":M,"entries":{...}}` | Coherent snapshot of scoped keys (`global:`, `map:`, `stat:dude:`, `skill:dude:`, `perk:dude:`, `caps:dude`, `item:dude:`, `location:*`, `local:<script>[@<instance>]:<var>`). Distinguishes `ok`, `absent`, `inaccessible`, `stale`, `unsupported`. Never initializes unloaded maps. |
| `{"cmd":"state_delta","since":R,"keys":[...]}` | `{"type":"state_delta","ok":true,"fromRevision":R0,"revision":R,"dropped":D,"changed":{...},"entries":{...}}` | Diffs requested keys against the previous snapshot. |
| `{"cmd":"trace_branch","enabled":true\|false,"reset":true\|false}` | `{"type":"trace_branch","enabled":bool,"edges":N,"dropped":D,"ok":true}` | Toggles `opIf` bytecode branch edge streaming (`{"type":"event","name":"branch","script":S,"offset":O,"taken":bool}`), deduplicated per trial and resettable. |
| `{"cmd":"list_actions","radius":N}` | `{"type":"actions","ok":true,"revision":R,"screen":S,"cursor":C,"map":M,"menuGeneration":G,"scriptName":S,"speakerId":I,"dialogOptions":[...],"targetCount":T,"targetLimit":64,"targetsComplete":bool,"targets":[...]}` | Lists live dialog options with stable 1-based IDs, reply-program/speaker identity, menu generation, procedure name/index, and message identity where present. Each listed target includes its runtime object ID, prototype PID, optional script-list index, map tile, path steps and click point. `targetsComplete` is false when more than 64 eligible targets exist within the requested radius; `targetCount` still reports the full count. Cursor `0` walks, `1` is the pointer, and `2` attacks in combat. Procedure index `0` is exposed but cannot be dispatched. Completed tokenized choices report `lastDialogChoiceToken`, `lastDialogChoiceStatus`, and `lastInvokedHandler` or a refusal reason. |
| `{"cmd":"path_query","tile":T}` | `{"type":"path","ok":true,"tile":T,"reachable":bool,"steps":N,"ap":A}` | Queries exact engine pathfinding reachability, step count, and AP cost. |
| `{"cmd":"perform_action","verb":V,...}` | `{"type":"action_result","ok":bool,"accepted"\|"refused":true,"reason":...,"revision":R}` | Executes normal-rule actions (`dialog_option`, `key`, `wait`) with optional `expectedRevision` staleness check. A semantic `dialog_option` requires `expectedMenuGeneration`, `expectedSpeakerId`, `expectedScriptName`, `expectedHandler`, and `actionToken`; message list/ID are optional together and only disambiguate duplicate handlers. The token and handler are revalidated when the queued choice is consumed. Poll `list_actions` until the same token reports `invoked` and its actual handler. |
