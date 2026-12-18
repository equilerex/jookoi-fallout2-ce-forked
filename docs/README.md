# Documentation

Start here to find the current reference for each part of the fork.

## Engine behavior and sfall support

| Document | Use it for |
|---|---|
| [Behaviour decisions](BEHAVIOUR_DECISIONS.md) | Source-backed decisions and edge cases that are easy to regress |
| [Fork changelog](CHANGELOG.md) | Behavior changes, added support, fixes, and known gaps |
| [sfall compatibility](SFALL_COMPATIBILITY.md) | Mod-facing status of sfall features in upstream CE and this fork |
| [sfall synchronization ledger](SFALL_SYNC.md) | Implementation tracker and remaining parity work |
| [sfall audit](SFALL_AUDIT.md) | Source comparison for compatibility functions and known differences |
| [Parity test results](SFALL_PARITY_TEST_RESULTS.md) | Limits and results of the focused in-game probes |

## Test agent

| Document | Use it for |
|---|---|
| [Fork features](FORK_FEATURES.md) | Fork-only features and how they are verified |
| [Wire protocol](PROTOCOL.md) | Test-agent command and event formats |

## Reference and work files

| Document | Status |
|---|---|
| [ddraw.ini TODO](DDRAW_INI_TODO.md) | Generated list of unported configuration keys |
| [CE issue triage](WORKREF_ce-open-issues.md) | Temporary research notes; not a current fork status document |
| [sfall issue triage](WORKREF_sfall-open-issues.md) | Temporary research notes; not a current fork status document |
| [Issue change crosswalk](ISSUE_CHANGE_CROSSWALK.md) | Maps reviewed issue reports to fork changes; kept with the temporary triage notes |

The two `WORKREF_` files and the issue crosswalk are research snapshots. Use the changelog and synchronization ledger for current implementation status.
