# Testing

## Run everything

Build first, then:

```
bash tests/run.sh path/to/godot
```

Every check prints `PASS` or `FAIL`, then the number that failed. CI runs the same script on Windows and Linux.

## Run one test

```
godot --headless --path tests/smoke --import
godot --headless --path tests/smoke -s res://local_test.gd
```

Online tests need one terminal per peer, the host first:

```
godot --headless --path tests/smoke -s res://online_test.gd -- --host
godot --headless --path tests/smoke -s res://online_test.gd
```

`online_test.gd` takes extra flags, given to every peer:

| Flag | Does |
| --- | --- |
| `--lag` | 100 ms each way (200 ms ping), 20 ms jitter and 5% packet loss. |
| `--latency=150` | With `--lag`, ms each way. 150 is a 300 ms ping. |
| `--window=16` | Sets `prediction_window` and `max_prediction_window`. |
| `--delay=3` | Sets `input_delay`. |
| `--limited` | Turns on `limited_saving`. |
| `--mixed` | Gives the host and client different local settings. |
| `--port=47200` | Runs on another port, to run several matches at once. |
| `--runahead` | Runahead of 2 ticks. |
| `--couch` | Two local players on the host. |
| `--kick` | The host kicks the other player at tick 300. |
| `--retune` | Changes `prediction_window`, `input_delay` and `runahead` mid-match. |

The spectator test needs a third terminal with `-- --spectator`.

## What's covered

| Where | Tests |
| --- | --- |
| `tests/smoke/*_test.gd` | Local play, rollback, desyncs, replays, replay playback, spawning, smoothing, animation, helpers, sleeping objects, the tick clock, performance numbers. |
| `tests/smoke/online_*` | Online play, lag up to 300 ms ping, runahead, local players online, kicks, online desyncs, keeping to the tick rate. |
| `tests/smoke/spectator_test.gd` | Spectators joining and pausing. |
| `tests/smoke/spectator_playback_test.gd` | A spectator rewinding and pausing during a match, then catching up. |
| `tests/smoke/*_check.gd` | Unsaved variable and sleeping object warnings, and the match log finding a desync. |
| `tests/example_match.gd` | Both examples, local and online, at full player count. |

## Adding a test

Add `tests/smoke/<name>_test.gd`. Extend `SceneTree`, quit with 0 on pass and 1 on fail. `run.sh` picks it up. Online tests need their own `check` line in `run.sh`.
