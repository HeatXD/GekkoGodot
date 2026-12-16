# GekkoNet for Godot

Rollback netcode for Godot 4.8, built on [GekkoNet](https://github.com/HeatXD/GekkoNet).

For physics, use the built-in [GekkoPhysics](https://github.com/HeatXD/GekkoGodot/blob/main/docs/physics.md) nodes: deterministic and rolled back with the rest of the game. Godot's own physics isn't.

## Download

Every change to the plugin on `main` builds a release for Windows, Linux and macOS. Get `GekkoGodot-Release.zip` from the [latest release](https://github.com/HeatXD/GekkoGodot/releases/latest) and copy `addons/gekkonet` into your project. A Godot Asset Library release is coming in the future.

## Docs

[GekkoGodot for dummies](https://github.com/HeatXD/GekkoGodot/blob/main/docs/gekkogodot-for-dummies.md) covers every feature: setup, sessions, sync, online play, spectators, replays and debugging. [Physics](https://github.com/HeatXD/GekkoGodot/blob/main/docs/physics.md) covers GekkoPhysics. [Testing](https://github.com/HeatXD/GekkoGodot/blob/main/docs/testing.md) covers the test suite.

## Building

```
git submodule update --init --recursive
scons target=template_debug
scons target=template_release
```

The library lands in `addons/gekkonet/bin/` and is copied into every project under `examples/` and `tests/`.

## Examples

Open any folder in Godot and press play. Pick the player count, then play locally or host and join.

### Pong, 2 to 4 players

`examples/2d` is the GekkoGame pong from GekkoNet, rebuilt in Godot. Players use WASD, the arrow keys, IJKL and the numpad.

![Four player pong](https://raw.githubusercontent.com/HeatXD/GekkoGodot/main/docs/pong.png)

### Arena, 2 to 8 players

`examples/3d` is a small arena game built from basic shapes. Push the others off the platform. Player 1 uses WASD, player 2 the arrow keys.

![Eight player arena](https://raw.githubusercontent.com/HeatXD/GekkoGodot/main/docs/arena.png)

### Crates, 1 or 2 players

`examples/physics` is a small platformer on GekkoPhysics. Push the crates into the goal. Player 1 uses WASD, player 2 the arrow keys.

### Playground, 1 to 4 players

`examples/physics_3d` shows every GekkoPhysics 3D shape and collider groups. Push the shapes through the gate; the plate opens it. Tab shows the collision shapes. Players 3 and 4 use IJKL and the numpad.

![Four player playground](https://raw.githubusercontent.com/HeatXD/GekkoGodot/main/docs/playground.png)

Every player can also use the gamepad with their number.

## License

GekkoGodot is licensed under the BSD-2-Clause license
[Read about it here](https://opensource.org/license/bsd-2-clause).

### Libraries

| Library | License |
| --- | --- |
| [GekkoNet](https://github.com/HeatXD/GekkoNet) | BSD-2-Clause |
| [GekkoPhysics](https://github.com/HeatXD/GekkoPhysics) | BSD-2-Clause |
| [godot-cpp](https://github.com/godotengine/godot-cpp) | MIT |
| [fpm](https://github.com/MikeLankamp/fpm) | MIT |
| [xxHash](https://github.com/Cyan4973/xxHash) | BSD-2-Clause |
