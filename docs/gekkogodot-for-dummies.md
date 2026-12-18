# GekkoGodot for dummies

Rollback netcode for Godot 4.8. Every player runs the game. Late inputs are guessed, then corrected.

1. [How it works](#1-how-it-works)
2. [Quick start](#2-quick-start)
3. [The rules](#3-the-rules)
4. [Core features](#4-core-features)
5. [Online](#5-online)
6. [Debugging](#6-debugging)
7. [Reference](#7-reference)

## 1. How it works

Every tick is saved. If a guessed input was wrong, the game loads the save and replays the ticks.

```mermaid
flowchart LR
    save[Save tick] --> run[Run with guess] --> right{Guess right?}
    right -- yes --> next[Next tick]
    right -- no --> load[Load save] --> replay[Replay ticks] --> next
    next --> save
```

## 2. Quick start

1. Download `GekkoGodot-Release.zip` from the [latest release](https://github.com/HeatXD/GekkoGodot/releases/latest), copy `addons/gekkonet` into your project and enable the GekkoNet plugin.
2. Add a **GekkoSession** to your match scene.
3. Give it a **GekkoInputSchema** with your buttons and axes.
4. Add a **GekkoSync** under each game object. List the variables to save.
5. Write your logic in `_gekko_tick(input)`.
6. Call `session.start()`.

![Pong scene tree](guide/scene.png)

1. The session.
2. A game object with `_gekko_tick`.
3. Its GekkoSync.

```gdscript
func _gekko_tick(input: GekkoInput) -> void:
    position_fp += Vector2i(input.get_axis(&"move_x"), 0) * 4
```

## 3. The rules

A tick can run many times and must match on every machine.

- Change the game only in `_gekko_tick`.
- Save every variable it changes.
- Whole numbers or fixed point for logic, floats for drawing. Use floats in logic only if you know they match on every machine.
- `Gekko.randi()`, not `randi()`.
- `GekkoTimer`, not `Timer`.
- `Gekko.play_sound`, not `AudioStreamPlayer.play()`.
- No built-in physics for gameplay. See below.

### Built-in physics isn't supported

Godot's physics isn't saved or rolled back. It runs on its own clock, keeps its state inside the engine and isn't deterministic, so the same inputs can give a different game. Move and collide in `_gekko_tick` with whole numbers, like the examples. Physics is fine for effects that don't change the game, like debris.

## 4. Core features

### GekkoSession

Runs the match. One per match scene.

| Call | Does |
| --- | --- |
| `start()` | Local play. |
| `start_online(peer_ids)` | Online, called by the host. |
| `spectate(host_peer)` | Watch a match. |
| `start_replay(path)` | Play a recording. |
| `save_replay()` | Save the replay so far, mid-match. |
| `seek(tick)` | Replays and spectators: jump to a tick. |
| `get_playback_range()` | Replays and spectators: the first and last tick `seek` can reach. |
| `disconnect_player(handle)` | Kick a player. |
| `stop()` | End the match. |

| Property | Does |
| --- | --- |
| `num_players` | Players in the match. Above 8 warns: untested. |
| `ticks_per_second` | Game speed. Separate from the physics rate. |
| `input_delay` | Ticks of delay. Fewer rollbacks, more lag. |
| `runahead` | Runs ticks ahead to hide your own input lag. Costs CPU. |
| `prediction_window` | How far ahead it may guess. |
| `max_prediction_window` | The most `prediction_window` can be, set before starting. Saves this many states. |
| `limited_saving` | Saves only the last tick every player confirmed, not every tick. Cheaper saves, longer rollbacks. |
| `polls_per_tick` | Network polls per tick. Never faster than every 2 ms. |
| `max_spectators` | Spectator slots on the host. |
| `spectator_delay` | Ticks spectators stay behind. |
| `playback_speed` | Replays and spectators: 1 is normal, 0 pauses, 0.5 is half speed, -1 plays backwards. |
| `rewind_limit` | How far replays and spectators can go back, 0 turns it off. Set before starting. |
| `rewind_interval` | Advanced: ticks between the states kept for going back. |
| `local_action_prefixes` | Input map prefixes for local players, like `p1_`, `p2_`. |
| `replay_data` | Your own data saved in replays, like the stage. |
| `autostart` | Start local play on load. |

`input_delay`, `runahead` and `prediction_window` can change mid-match.

Every player needs the same `num_players`, input schema and `ticks_per_second`. The other settings are per player, so each one can pick their own.

Signals: `ticked`, `session_started`, `session_stopped`, `player_connected`, `player_disconnected`, `stalled`, `resumed`, `spectator_paused`, `spectator_resumed`, `desync_detected`, `replay_saved`, `replay_finished`.

### GekkoInputSchema and GekkoInput

The schema lists what players can press. `buttons` are on or off. `axes` go from -1 to 1, built from two actions.

```gdscript
# axes entry: {"name": &"move_x", "negative": &"left", "positive": &"right"}
if input.is_just_pressed(&"jump"):
    velocity.y = -10
var x := input.get_axis(&"move_x")
```

`GekkoInput` also has `is_pressed`, `is_just_released` and `get_handle` (which player). To read input your own way, extend the schema and override `_sample`.

### GekkoSync

Saves one object and feeds it input.

- `properties`: variables to save.
- `player`: whose input it gets. -1 for none.
- `active`: off puts the object to sleep. It isn't ticked, saved or loaded again until it wakes, so big scenes stay fast.
- `ignored`: display-only variables, so the debugger leaves them alone.

For state that isn't a plain variable, add `_gekko_save(state)` and `_gekko_load(state)` and use the dictionary.

Put idle objects to sleep. Wake one before changing it from elsewhere:

```gdscript
crate_sync.active = true
crate.health -= 10
```

Debug builds warn if a sleeping object changes.

### Gekko helpers

A global, usable anywhere.

| Call | Does |
| --- | --- |
| `Gekko.tick` | Current tick. |
| `Gekko.randi()`, `randf()`, `randi_range(a, b)` | Synced random numbers. |
| `Gekko.get_input(player)` | Any player's input this tick. |
| `Gekko.is_resimulating()` | True while replaying ticks. |
| `Gekko.play_sound(stream, position)` | Sound that plays once. |
| `Gekko.spawn_effect(scene, parent, position)` | Particles or flashes, once. |
| `Gekko.teleport(node)` | Draw a jump instantly instead of sliding. |

### GekkoTimer

A `Timer` that counts ticks and rolls back.

- `wait_ticks`, `one_shot`, `autostart`.
- `start()`, `stop()`, `time_left`.
- Emits `timeout`.

### GekkoSpawner

Adds and removes synced objects. Rollback undoes them correctly.

```gdscript
spawner.spawn(BULLET, {"cell": cell})
spawner.despawn(bullet)

# in bullet.gd
func _gekko_spawn(data: Dictionary) -> void:
    cell = data.cell
```

### GekkoSmoothing

Draws an object smoothly. It slides between ticks, and after a rollback it slides to the fixed position instead of jumping.

- `visual`: the node to slide.
- `interpolate`: slide between ticks. On by default.
- `blend_ticks`: how long a rollback fix takes.
- `snap_distance`: bigger jumps stay instant, like teleports.

Put the drawing on a child node and point `visual` at it. Without GekkoSmoothing an object moves only once per tick, which stutters on screens faster than the tick rate. Call `Gekko.teleport(self)` when an object jumps, like a respawn, so it doesn't slide there. The examples do both.

### GekkoAnimationPlayer

For animations that affect the game, like hitboxes. Saved and rolled back. Its sounds and method calls don't repeat.

## 5. Online

### Hosting and joining

Connect players with Godot multiplayer. The examples do it in `lobby.gd`. Then the host calls `start_online`.

When one player's game gets ahead, its ticks run up to 3% slower and the others' up to 3% faster until they line up. No frames are skipped, and the match stays at `ticks_per_second` on average.

```mermaid
flowchart LR
    join[Host or join] --> lobby[Lobby connects all] --> start[Host: start_online] --> match[Match runs]
```

### High ping

Mix input delay and rollback. Delay hides part of the ping, rollback hides the rest. Recommended values with the default `max_prediction_window` of 8:

| Ping | `input_delay` |
| --- | --- |
| Up to 50 ms | 0 |
| 100 ms | 1 |
| 150 ms | 2 |
| 200 ms | 3 |
| 300 ms | 5 |

Measured at 60 ticks per second with 20 ms jitter and 5% packet loss. Matches kept 60 ticks per second and stalled only a few times, mostly from lost packets.

`runahead` hides the delay on your own screen by simulating ahead, at the cost of CPU. Keep it at or below `input_delay`.

### Several players on one machine

List a peer once per player. Each local player reads its own prefix from `local_action_prefixes`.

```gdscript
session.num_players = 3
session.start_online([1, 1, guest_peer])  # two on the host, one guest
```

### Spectators

Set `max_spectators` on the host. Spectators connect and call `spectate()`, even mid-match. `spectator_delay` keeps them behind the players. `spectator_paused` fires while they wait for input.

### Replays

Turn on `gekko/debug/record_matches`. Matches save to `user://gekko/replays/`. Play one with `start_replay(path)`. Set `replay_data` before starting to store your own info, and read it back after `start_replay`.

### Playback

Replays and spectators can pause, slow down, seek and play backwards. Set `rewind_limit` before `start_replay()` or `spectate()` to go back at all.

```gdscript
func _process(_delta: float) -> void:
    session.playback_speed = -1.0 if Input.is_action_pressed(&"rewind") else 1.0
```

- Everything a rollback restores comes back: synced properties, spawned nodes, timers, animations and random.
- The speed counts ticks of the session clock, so it does not depend on the frame rate.
- `seek(tick)` jumps anywhere in `get_playback_range()`, `get_tick()` is the tick shown. A timeline slider is those three calls.
- The session keeps a state every `rewind_interval` ticks. Going back loads the nearest one and resimulates up to the tick, so `Gekko.is_resimulating()` is true for those ticks. Playing backwards rebuilds one interval at a time, under two ticks of work per tick shown.
- Kept states are stored as the change from the previous one, with a full state every 8. A minute at 60 ticks a second with the default interval of 30 keeps 120 states: about 200 KB for the 3D playground's 3.8 KB state, 8 KB for pong.
- Each save is written into a `max_state_bytes` buffer before it is compressed. One stays around, playing backwards uses up to 5.
- `ticked` fires with the tick shown. After a jump or a step backwards smoothing snaps instead of blending.
- `stalled` only fires when the speed is 1 or more, so pausing is not a stall.
- With `rewind_limit` set, a finished replay emits `replay_finished` and keeps running so it can be rewound. Otherwise it stops.
- Spectators keep receiving inputs while paused or rewound. Back at speed 1 they play twice as fast until they catch up.
- A spectator that joined mid-match can go back to the tick it joined at.

### Custom networking

By default it uses Godot multiplayer. For something else, like Steam, extend `GekkoTransport`, implement `_get_local_peer`, `_send` and `_poll`, and call `receive` with incoming packets. Set it as the session's `transport`.

## 6. Debugging

Debug builds only. Export a release build and it all goes away.

### How to use it

1. Open Project Settings, turn on **Advanced Settings**, go to `gekko/debug`.
2. Most tools are already on. Turn on `overlay`, `tick_log` and `record_matches` if you want them.
3. Play. Warnings show up in the Output panel.
4. Something looks wrong? Follow the chart.

```mermaid
flowchart TD
    play[Play a match] --> warn{Warning?}
    warn -->|unsaved variable| save[Add it to properties]
    warn -->|desync| panel[Open the GekkoNet panel]
    panel --> tick[Go to the first bad tick]
    tick --> save
    warn -->|none| lag[Try again with fake lag]
```

Test online on one PC: run two instances from **Debug → Customize Run Instances**, host in one and join from the other.

### Overlay

Press F3 in game.

![Overlay in an online match](guide/overlay.png)

1. Mode and tick.
2. Rollbacks so far.
3. Frames ahead, the current tick rate, and stalls.
4. Performance and rollback budget. See below.
5. Fake lag in use.
6. Ping per player.

### Performance

The overlay shows how long one tick, one save and one load take on this PC, and the rollback budget: how many ticks fit in one frame. It turns yellow when the budget is below `max_prediction_window`, or when a frame took longer than a tick. Then rollbacks can drop frames, so make ticks cheaper or lower the window.

Read the same numbers in code with `session.get_stats().performance`. The budget counts only GekkoGodot's work, so leave room for drawing.

### Stress test

Local play runs each tick twice and compares. Bugs show up without a second machine.

### Unsaved variable warning

When `_gekko_tick` changes a variable you didn't save, you get:

`ball.gd: hitstop changed inside _gekko_tick but is not saved.`

Add it to `properties`, or to `ignored` if it's only for display.

### Sleeping object warning

When something changes an object whose `GekkoSync` is inactive, you get:

`crate.gd: health changed while its GekkoSync was inactive, so rollback will undo it.`

Set `active = true` before changing it.

### Desync reports

When players' games differ, `desync_detected` fires and a report names the object: `user://gekko/desync_<tick>.txt`.

### Match log inspector

The **GekkoNet** panel at the bottom of the editor. It jumps to the first bad tick and shows every value side by side.

```mermaid
flowchart LR
    warning[Desync warning] --> panel[Open GekkoNet panel] --> find[Find first bad tick] --> fix[Save the variable]
```

![GekkoNet panel at a desync](guide/inspector.png)

The panel only sees ticks that were saved. With `limited_saving` few ticks are saved, so turn it off while you hunt a desync. Desync reports still work either way.

1. Pick a match.
2. Previous or next desync.
3. Show only differences.
4. Timeline. Red is desynced.
5. Ticks. The icon marks the first bad one.
6. The values that differ.

Logs from other machines: copy them into one folder and open it with the folder button.

### Fake lag

Set `simulated_latency_ms`, `simulated_jitter_ms` and `simulated_packet_loss` to test a bad connection on one machine.

### Editor warnings

A yellow icon on a GekkoSync means a name in `properties` doesn't exist.

## 7. Reference

### Settings

Project Settings → `gekko/debug`.

| Setting | Default | Does |
| --- | --- | --- |
| `overlay` | off | Shows the overlay at start. F3 toggles it anyway. |
| `stress_local_play` | on | Runs local ticks twice. |
| `stress_check_distance` | 7 | How far back the stress test replays. |
| `unsynced_detector` | on | Warns about unsaved variables and changed sleeping objects. |
| `match_log` | on | Writes logs for the inspector. |
| `tick_log` | off | Adds recent inputs to desync reports. |
| `record_matches` | off | Saves replays. |
| `simulated_latency_ms`, `simulated_jitter_ms`, `simulated_packet_loss` | 0 | Fake lag. |

### Words

- **Tick**: one game step.
- **Rollback**: load a save and replay.
- **Prediction**: guessing a late input.
- **Desync**: two games disagree.
- **Deterministic**: same input, same result, everywhere.
