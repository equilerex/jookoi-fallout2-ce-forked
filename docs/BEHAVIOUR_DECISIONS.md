# Behaviour decisions

Source-backed behavior decisions that can affect mods. This page compares the original game, upstream CE, sfall, and this fork.

Source checked: `09319a50` on 2026-12-18.

## The rule

Decided by the owner, 2026-12-24 (replaces the 2026-12-17 "match sfall" rule):

1. Where CE has made a choice (implementation, config location, default value), the fork follows CE.
2. Exception: sfall features CE deprecated or refuses to support on purpose stay supported in the fork (`init_hook`).
3. Where CE has made no choice, behaviour matches sfall. Where sfall does not change the original game, that means the original game.
4. The fork adds quality of life features on top.
5. Not ported: raw memory access and shaders.

A change to existing behaviour needs a line in [`CHANGELOG.md`](CHANGELOG.md) and proof: sfall source, or the original engine (`fallout2-re`).

## `local_var` and `map_var` that cannot be read

| Case | Original game | Upstream CE | sfall | Fork | Proof |
|---|---|---|---|---|---|
| `local_var` in a map script | -1 | -1 | -1 | -1 | `scr_get_local_var` rejects system/map scripts |
| `local_var`, script has no `local_vars` | -1 | -1 | -1 | -1 | Opcode starts at -1; writes are rejected |
| `local_var`, index past the map's whole array | 0 | -1 | 0 | 0 | Original `map_get_local_var` returns 0; sfall does not override it |
| `map_var` out of range | 0 | -1 | 0 | 0 | Original `map_get_global_var` returns 0; sfall does not override it |
| `local_var` in a global/detached script context | not checked | -1 | not checked | 0 | Fork: `scriptContextGetLocalVar` returns 0 for non-normal contexts |
| `local_var`, negative index | reads a neighbouring slot, or 0 | -1 | reads a neighbouring slot, or 0 | 0 | Original local-var lookup adds the index to the script's offset; fork rejects negative indices before lookup |

An index past a script's own count but inside the map's array is a different case: every engine reads and **overwrites another script's variable**. The fork does not change that. The fix belongs in the mod: raise `local_vars` in `scripts.lst`.

### History

| When | What |
|---|---|
| 2022, `c521dcaf` (upstream) | A refactor made an out-of-array read give -1. Before it gave 0, as the original. Reads as a side effect: the commit is about storing pointers |
| 2026-12-17, `3384d67e` | Map-wide out-of-range reads changed to 0. The ledger row S1-04 did not distinguish cases |
| 2026-12-17, `d125e973` | Map-script and missing-script reads changed from -1 to 0. Scripts with no `local_vars` still effectively read -1 because the opcode initialized the result to -1 |
| 2026-12-17, `d164855d` | Map-script reads returned to -1; no-`local_vars` reads were explicitly set to -1; out-of-range `map_var` reads return 0 |

`fallout2-re/src/game/map.c` and `fallout2-re/src/int/support/intextra.c` confirm original-game results. The sfall source does not replace these engine routines. Upstream CE source confirms its `-1` results. `tests/local_var_range_test.cc` covers the map-script case. `tests/map_var_range_test.cc` covers out-of-range map variables and low-level local-array reads. The no-`local_vars`, negative-index, and global/detached-context cases have no dedicated runtime test. Global/detached behavior has no cross-engine proof.

### Scripts with missing `local_vars`

Static scan of the `.int` files, 2026-12-17: vanilla `master.dat` and `critter.dat`, plus Mutants Rising 0.0.3 on top. Read from decompiled source, **not played**. Map placement not checked. No map script in either set reads `local_var`.

Writes are dropped in these scripts on every engine, so the read value never changes. The fork's `d125e973` build did **not** change their effective read value. The comparison below shows what would happen if the engine returned `0` for missing locals.

| Script | With -1 (current, original, sfall, upstream CE) | If changed to 0 |
|---|---|---|
| `milstfnd`, Modoc lost and found | 25 XP reward never given | 25 XP on every repeat |
| `ecwarpty`, random encounter war party | never attacks on sight | adds a timer every tick and attacks on sight |
| `etgoo`, Military Base goo | message never shown | shown every time |
| `ncnikki`, `nicasmac` | every flag bit reads as set | every flag bit reads as clear |
| `fsbrodor`, Mutants Rising only | closes and locks the door as soon as it is open | never closes it by itself |
| `bcbrahmn` | no effect, the code is unreachable | no effect |

Several of these are bugs in the game data. The engine keeps them, per rule 1. Fixing one means giving the script a `local_vars` count, in the mod or as a fork quality of life feature.

### Would 0 be the intended value?

Partly. Most of these scripts assume a fresh variable starts at 0, so 0 is right on the first read. With no storage, every later read is "first" again, so 0 repeats one-time events. Neither value gives what the author meant.

The community patches fix this in the data, not the engine (`scripts.lst`, checked 2026-12-17):

| Script | Unofficial Patch | Restoration Project |
|---|---|---|
| `ecwarpty` | `local_vars=2` | `local_vars=2` |
| `etgoo`, `nicasmac` | `local_vars=1` | `local_vars=1` |
| `ncnikki` | `local_vars=1` | `local_vars=10` |
| `milstfnd` | still 0, source no longer calls `local_var` | same |
| `bcbrahmn` | still 0, unreachable | same |

So the engine stays as the original. **Owner confirmed, 2026-12-17: no `local_vars` reads -1.** `fsbrodor` (Mutants Rising) needs the same data fix in that mod.

## Checking a mod

`scan_fork_behaviour.py` in the modder skill (`jookoi-fallout2-modder-ce-fork`) lists what a game or mod folder uses that is missing, changed or broken. Read only.
