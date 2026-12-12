# GekkoNet for Godot

Rollback netcode for Godot 4.8, built on [GekkoNet](https://github.com/HeatXD/GekkoNet).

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
5. Call `start()` for local play, or `start_online()` on the host once everyone is connected.

```gdscript
extends Node2D

func _gekko_tick(input: GekkoInput) -> void:
    position += Vector2(input.get_axis(&"move_x"), input.get_axis(&"move_y")) * 4
```

## Examples

`examples/2d` and `examples/3d` are small arena games for 2 to 8 players, built from basic shapes. Pick the player count, then play locally or host and join. Online matches connect every player directly through an ENet mesh, set up by `lobby.gd`.

Player 1 uses WASD, player 2 the arrow keys, and every player can use the gamepad with their number.

## Tests

```
godot --headless --path tests/smoke --import
godot --headless --path tests/smoke -s res://local_test.gd
godot --headless --path tests/smoke -s res://desync_test.gd
godot --headless --path tests/smoke -s res://online_test.gd -- --host
godot --headless --path tests/smoke -s res://online_test.gd
```

Run the two online commands in separate terminals.
