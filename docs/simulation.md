# Simulation scenes: `sim`

`sim` reads a scene as SDN text (`.sim.sdn`), integrates it and writes the
measured channels as JSON.

```sh
simple-engineering sim capabilities
simple-engineering sim check test/fixtures/simulation/fixture_rig.sim.sdn --profile preview
simple-engineering sim run test/fixtures/simulation/fixture_rig.sim.sdn --out rig.json
```

The profile is `reference` unless `--profile` names another. `--out` makes a new
file and refuses one that exists; without it the result goes to the terminal.

| Step | Meaning |
|---|---|
| `body` | `static`, `kinematic` or `dynamic`, a box or a sphere, and a start position. A dynamic body has a mass and moves along one axis. |
| `force` | Newtons at the centre of mass, along that axis, for `start <= t < end` |
| `joint: {torsion}` | One turning axis to the world: `I a + k angle = torque` in kg m², N m/rad and N m |
| `torque` | On a torsion joint, for `start <= t < end` |
| `move` | Offsets of a kinematic body at given times, linear between them; the last one holds |
| `measure` | `position` of a body in metres or `angle` of a torsion joint in radians |

Steps of time are cut at the edges of loads and at motion keys. A body under a
constant force is then exact up to rounding. A spring depends on the profile:
its largest error for the test rig is 0.00013 rad with `velocity_verlet` at
0.01 s and 0.069 rad with `symplectic_euler` at 0.1 s.

A step may be at most `1 / omega` long, `omega = sqrt(k / I)`. Cuts make steps
unequal, and that can feed energy into a spring. A run in which a spring swings
more than twice as far about its rest angle as its start and torques allow is
refused. Smaller errors are not: compare two values of `dt`.

## Limits

- At most 200 scene steps, 2000 time steps before the cuts and 12000 samples
  in one result, all measurements together.
- No body touches or moves another. The shapes are checked and not used.
- A profile that turns on physics this build does not have is refused
  (`SIM-CAPABILITY`), also when nothing would be measured with it. A measurement
  of a family that is off is in the result as `disabled`.
- Scenes are in SI units and Partdown parts in mm (or cm, m, in, ft) and degrees.
  A scene cannot use a part yet, so nothing converts between them.
- `up_axis` is checked and not used: gravity is the vector the scene gives. The
  `PhysicsWorld3D` of the SDK has y up by default.
- Partdown's `revolute` joint places a part at an angle. `torsion` here is a
  moving spring axis; they do not refer to each other.
