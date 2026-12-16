# Physics

GekkoGodot ships [GekkoPhysics](https://github.com/HeatXD/GekkoPhysics), a fixed point physics engine. The same inputs give the same bits on every machine, and the whole world is saved and rolled back with the rest of the game. Godot's own physics still isn't.

It is built for gameplay: characters that walk and jump, boxes to push, trigger areas, raycasts. Bodies never rotate from collisions.

1. [Quick start](#1-quick-start)
2. [Values](#2-values)
3. [Nodes](#3-nodes)
4. [Characters](#4-characters)
5. [Areas](#5-areas)
6. [Queries](#6-queries)
7. [Rollback](#7-rollback)
8. [State size](#8-state-size)
9. [Limits](#9-limits)

## 1. Quick start

1. Add a **GekkoPhysicsWorld2D** (or 3D) to your match scene, next to the GekkoSession.
2. Put bodies under it: **GekkoBody2D** for walls and boxes, **GekkoCharacter2D** for players, **GekkoArea2D** for triggers.
3. Give every body a **GekkoCollider2D** child with a shape.
4. Move characters in `_gekko_tick`. The world steps after every tick.

```
Match
├── GekkoSession
└── GekkoPhysicsWorld2D
    ├── Ground         GekkoBody2D, static
    │   └── GekkoCollider2D
    ├── Crate          GekkoBody2D, dynamic
    │   └── GekkoCollider2D
    ├── Player         GekkoCharacter2D, with a GekkoSync
    │   └── GekkoCollider2D
    └── Goal           GekkoArea2D
        └── GekkoCollider2D
```

`examples/physics` is a small platformer: push the crates into the goal. `examples/physics_3d` uses every 3D shape, compound bodies, trigger, filtered and toggled groups, kinematic bodies and raycasts.

## 2. Values

The simulation never sees a float. Positions, velocities and every other simulated value are whole numbers where **1024 is one unit**: a pixel in 2D, a meter in 3D. They come as `int`, `Vector2i` and `Vector3i`.

| Value | Means |
| --- | --- |
| `1024` | 1 |
| `512` | 0.5 |
| `Vector2i(0, 300 * 1024)` | 300 px/s down, as a 2D velocity |

Make every value exactly. Never turn a float into one: two machines can round it differently.

```gdscript
const SPEED := 240 * GekkoFx.ONE
var fall := GekkoFx.ratio(1500, 60)
var friction := GekkoFx.parse("0.85")
```

`GekkoFx` does exact math in the same scale:

| Call | Does |
| --- | --- |
| `GekkoFx.ONE` | 1024. |
| `ratio(num, den)` | `num / den`, rounded. |
| `parse(text)` | A decimal like `"-1.25"`, read exactly. |
| `mul(a, b)`, `div(a, b)` | Multiply and divide two values. |
| `sqrt(value)` | Square root. |
| `sin(degrees)`, `cos(degrees)` | Degrees are values too: `90 * GekkoFx.ONE`. |
| `length(vector)`, `normalized(vector)` | For `Vector2i` and `Vector3i`. |
| `to_float(value)`, `to_vector(vector)` | Floats for drawing only. |

Adding, subtracting and multiplying by a whole number is plain integer math and already exact.

The inspector shows floats, like a shape's size or a body's mass, for easy editing. A body reads them when it enters the tree, and a collider again when it changes. They turn into values exactly the same way on every machine. Change body values at runtime with the fixed properties, never with floats.

## 3. Nodes

| Node | Is |
| --- | --- |
| `GekkoPhysicsWorld2D`, `3D` | The world. Saved and stepped with the session. |
| `GekkoBody2D`, `3D` | A static, kinematic or dynamic body. |
| `GekkoCharacter2D`, `3D` | A body that walks: `velocity` and `move()`. |
| `GekkoArea2D`, `3D` | A trigger that reports what enters and leaves. |
| `GekkoCollider2D`, `3D` | Gives its parent body or group a shape. A body can have several. |
| `GekkoColliderGroup2D`, `3D` | Groups colliders under a body with their own layer, mask and trigger. |

Shapes: `GekkoCircleShape2D`, `GekkoRectShape2D`, `GekkoCapsuleShape2D`, `GekkoSphereShape3D`, `GekkoBoxShape3D`, `GekkoCapsuleShape3D`. Colliders draw in the editor, and in game with **Debug → Visible Collision Shapes**.

### Colliders

| Property | Does |
| --- | --- |
| `shape` | The shape. Editing it changes the body. |
| `disabled` | Takes the shape out of the world until turned back on. |
| `position`, `rotation` | Where the shape sits on its body. |

Changing a collider, or adding one to a body or group or removing one, rebuilds its shape like Godot's CollisionShape does. Changes made in `_gekko_tick` or an area signal apply at once and are replayed with the tick. Changes made anywhere else, like the inspector, apply before the next tick.

A rollback restores the shapes in the world but not the collider's properties. If a change depends on input, save the properties you change with a GekkoSync on the collider, as with any state.

### Groups

Colliders directly under a body share the body's `collision_layer` and `collision_mask`. To give part of a body other settings, put its colliders under a GekkoColliderGroup2D:

```
Player             GekkoCharacter2D, layer players
├── Collider       GekkoCollider2D, the body
└── Reach          GekkoColliderGroup2D, trigger, mask crates
    └── GekkoCollider2D
```

| Property | Does |
| --- | --- |
| `collision_layer`, `collision_mask` | Like a body's, for the group's colliders only. |
| `trigger` | The group notices what it touches without pushing it. |
| `disabled` | Takes the group out of the world; its colliders draw grey. |
| `position`, `rotation` | Move its colliders on the body. |

Changing `collision_layer`, `collision_mask`, `trigger` or `disabled` mid-match rebuilds no shapes. A group emits `body_entered(body)` and `body_exited(body)` when it starts and stops touching another body. An area's groups are always triggers.

### The world

| Property | Does |
| --- | --- |
| `gravity` | In px/s² (2D) or m/s² (3D). Read once at start. |
| `fixed_gravity` | The same as a value, to change mid-match. |
| `solver_iterations` | More is steadier, slower. |

It takes the tick rate from the GekkoSession next to it. `get_checksum()` and `get_body_count()` help when debugging.

### Bodies

| Property | Does |
| --- | --- |
| `type` | **Static** never moves. **Kinematic** moves by its velocity and pushes without being pushed. **Dynamic** falls, collides and gets pushed. |
| `manual` | Kinematic only: the step doesn't move it, only your code does. Its velocity still pushes. |
| `velocity` | A value per second. Set it in the inspector to start moving. |
| `fixed_position` | Where it is, as a value. Set it to teleport. |
| `mass`, `gravity_scale`, `damping`, `can_sleep`, `friction`, `bounce` | Read once at start. |
| `collision_layer`, `collision_mask` | Use the project's 2D or 3D physics layer names. Can change mid-match. |

Two bodies touch when either mask holds the other's layer. `wake()` and `is_sleeping()` handle bodies at rest.

The node's position follows the body after every tick and every rollback. Don't move a body node by its `position`; set `fixed_position`. A GekkoSmoothing child draws it smoothly as usual.

## 4. Characters

A GekkoCharacter2D is a manual kinematic body. Its `velocity` is saved in the world, so a character script often needs no saved variables at all, only a GekkoSync with its `player`.

```gdscript
extends GekkoCharacter2D

const SPEED := 240 * GekkoFx.ONE
const JUMP := 560 * GekkoFx.ONE
var fall := GekkoFx.ratio(1500, 60)


func _gekko_tick(input: GekkoInput) -> void:
	var motion := velocity
	motion.x = input.get_axis(&"move_x") * SPEED
	motion.y += fall
	if input.is_pressed(&"jump") and is_on_floor():
		motion.y = -JUMP
	velocity = motion
	move()
```

`move()` moves by `velocity` for one tick and slides along what it hits. `velocity` keeps what is left after sliding. Then:

| Call | Gives |
| --- | --- |
| `is_on_floor()`, `is_on_wall()`, `is_on_ceiling()` | What the last move touched. Rolled back too. |
| `get_floor_normal()`, `get_wall_normal()` | As values. |
| `get_hits()` | Every hit of this tick's move: `body`, `group`, `point`, `normal`, `travel`, `remainder`. |

`up_direction`, `floor_max_angle`, `max_slides` and `snap_length` tune it. Moving doesn't push dynamic bodies. Push them from the hits:

```gdscript
for hit in get_hits():
	var crate := hit.body as GekkoBody2D
	if crate and crate.type == GekkoBody2D.DYNAMIC and hit.normal.y == 0:
		crate.velocity = Vector2i(-signi(hit.normal.x) * PUSH, crate.velocity.y)
```

## 5. Areas

A GekkoArea2D emits `body_entered(body)` and `body_exited(body)` while the world steps, in the same order on every machine, also while replaying ticks. Change the game from them like from `_gekko_tick`, and save what they change.

```gdscript
extends GekkoArea2D

var crates := 0


func _on_body_entered(body: Node) -> void:
	crates += 1
```

`get_overlapping_bodies()` lists what is inside now. Areas can be static or kinematic. Set the mask to what they should notice.

## 6. Queries

On the world, with values in and values out:

```gdscript
var hit := world.raycast(from, to, mask, exclude)
if hit:
	print(hit.body, hit.group, hit.point, hit.normal, hit.fraction)

var shape_hit := world.cast_shape(shape, from, to, mask, exclude)
var bodies := world.overlap_shape(shape, position, mask, exclude)
```

`mask` and `exclude` are optional. `group` is the GekkoColliderGroup2D that was hit, or null for a collider directly under the body. `fraction` goes from 0 to 1024 along the way. Areas, trigger groups and disabled groups are skipped.

## 7. Rollback

The world is a state node: its whole state goes into every save, including what characters last touched. After a load, every body node finds its body again and jumps to its position.

Bodies are matched to nodes by their path under the world, so keep names stable. GekkoSpawner works as usual: spawned bodies are created when they enter the tree, and a rollback brings back or removes them with the rest. Set `fixed_position` in `_gekko_spawn`:

```gdscript
func _gekko_spawn(data: Dictionary) -> void:
	fixed_position = data.position
```

## 8. State size

The world adds its bytes to every save; `get_state_bytes()` gives the current size. Measured by `tests/smoke/physics_size_test.gd`:

| What | Bytes |
| --- | --- |
| Empty world | 28 to 29 |
| Static or kinematic body, one collider | 72 to 74 |
| Dynamic body, one collider | 74 to 76 |
| Dynamic body resting on the ground | 104 to 105 |
| Each extra collider | 29 |
| Each group with one collider | 41 |

The default `max_state_bytes` of 65536 fits about 600 resting bodies next to a small game. The world warns once when it passes 75% of `max_state_bytes` and errors when it passes it on its own; the session stops when the whole state doesn't fit. Raise `GekkoSession.max_state_bytes` to the size the message gives.

## 9. Limits

- Positions stay within ±1,048,576 units, speeds within 65,536 units per second, a shape's half size within 1,024 units and its radius within 512. In 2D a long floor is made of several bodies.
- A body uses at most 255 groups, and a body or group at most 256 colliders.
- Body positions come from their node and its parents up to the world. Keep those parents unrotated and unscaled.
- Body rotation is read once, in whole degrees, and never changes.
