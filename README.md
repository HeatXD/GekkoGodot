# GekkoNet for Godot

Rollback netcode for Godot 4.8, built on [GekkoNet](https://github.com/HeatXD/GekkoNet).

New to rollback? Start with [GekkoGodot for dummies](docs/gekkogodot-for-dummies.md).

## Building

```
git submodule update --init --recursive
scons target=template_debug
scons target=template_release
```

The library lands in `addons/gekkonet/bin/` and is copied into every project under `examples/` and `tests/`.

## Using it

1. Copy `addons/gekkonet` into your project.
2. Add a `GekkoSession` to the match scene and give it a `GekkoInputSchema`.
3. Give every synced entity a `GekkoSync` child, list the properties to save and set the player whose input it receives.
4. Implement `_gekko_tick(input: GekkoInput)` on the entity.
5. Use `GekkoAnimationPlayer` for animations that affect the game. The session advances and saves it every tick, and its method and audio tracks stay silent while rolling back.
6. Call `start()` for local play, or `start_online()` on the host once everyone is connected.

```gdscript
extends Node2D

func _gekko_tick(input: GekkoInput) -> void:
    position += Vector2(input.get_axis(&"move_x"), input.get_axis(&"move_y")) * 4
```

Spectators call `spectate()` once connected to the host, also while a match is running. The host needs a free slot in `max_spectators`.

### Sounds, effects and spawning

Rollback runs ticks again, so code in `_gekko_tick` must not play a sound or spawn a node directly.

- `Gekko.play_sound(stream, position, volume_db, bus)` plays a sound once, even when its tick runs again. A `Vector2` or `Vector3` position makes it positional.
- `Gekko.spawn_effect(scene, parent, position)` adds a cosmetic scene, such as particles, once in the same way. It is not saved, so it must not affect the game.
- A `GekkoSpawner` node adds and removes synced nodes. `spawn(scene, data)` adds an instance as its child, and `despawn(node)` removes one. Rollback restores both. A spawned node receives `data` in `_gekko_spawn(data)`, and its `GekkoSync` children are saved like any other.

```gdscript
func _gekko_tick(input: GekkoInput) -> void:
    if input.is_just_pressed(&"fire"):
        spawner.spawn(BULLET, {"cell": cell})
        Gekko.play_sound(SHOT, position)
```

## Debugging

![The overlay in an online match with simulated lag](docs/overlay-online.png)

When a desync is detected, `desync_detected` reports the synced nodes that differ and writes a report to `user://gekko/desync_<tick>.txt`. Online, the peers exchange per node hashes to find them. Local play runs every tick twice in debug builds (`gekko/debug/stress_local_play`), so its reports also name the properties that differ.

| Project setting | Effect |
| --- | --- |
| `gekko/debug/tick_log` | Adds the inputs and per node hashes of the last 600 ticks to desync reports. |
| `gekko/debug/record_matches` | Records every match to `user://gekko/replays/`. Play one back with `start_replay(path)`. |
| `gekko/debug/unsynced_detector` | Warns when a variable changed in `_gekko_tick` is not saved. On by default in debug builds; list display-only variables in `GekkoSync.ignored`. |
| `gekko/debug/overlay` | Shows the session mode, rollbacks or stress checks, stalls, state size, ping and the last desync. F3 toggles it in debug builds. |
| `gekko/debug/simulated_latency_ms`, `simulated_jitter_ms`, `simulated_packet_loss` | Delay and drop received packets in debug builds, to test rollback on one machine. |

![The overlay after a desync](docs/overlay-desync.png)

Debug builds also log every confirmed tick to `user://gekko/logs/<match>/<peer>.gklog` (`gekko/debug/match_log`). Enable the GekkoNet plugin and open the GekkoNet bottom panel to compare the logs of all peers side by side. It jumps to the first tick whose checksums differ and shows each input and synced property, with the values that differ highlighted. Peers on one machine share the folder; logs from other machines can be copied into one folder and opened with the folder button.

![The match log inspector showing the first desync](docs/match-log-inspector.png)

## Examples

Open either folder in Godot and press play. Pick the player count, then play locally or host and join. Online matches connect every player directly through an ENet mesh, set up by `lobby.gd`.

### Pong, 2 to 4 players

`examples/2d` is the GekkoGame pong from GekkoNet, rebuilt in Godot.

![Four player pong](docs/pong.png)

### Arena, 2 to 8 players

`examples/3d` is a small arena game built from basic shapes. Push the others off the platform.

![Eight player arena](docs/arena.png)

Pong uses WASD, the arrow keys, IJKL and the numpad for players 1 to 4. In the arena, player 1 uses WASD and player 2 the arrow keys. Every player can also use the gamepad with their number.

## Tests

```
godot --headless --path tests/smoke --import
godot --headless --path tests/smoke -s res://local_test.gd
godot --headless --path tests/smoke -s res://desync_test.gd
godot --headless --path tests/smoke -s res://replay_test.gd
godot --headless --path tests/smoke -s res://animation_test.gd
godot --headless --path tests/smoke -s res://animation_method_test.gd
godot --headless --path tests/smoke -s res://online_test.gd -- --host
godot --headless --path tests/smoke -s res://online_test.gd
godot --headless --path tests/smoke -s res://online_desync_test.gd -- --host
godot --headless --path tests/smoke -s res://online_desync_test.gd
godot --headless --path tests/smoke -s res://spectator_test.gd -- --host
godot --headless --path tests/smoke -s res://spectator_test.gd
godot --headless --path tests/smoke -s res://spectator_test.gd -- --spectator
```

Run the commands of each online test in separate terminals, the spectator last.
