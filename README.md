# simple-engineering

CAD/CAE, electronic design, factory and simulation applications for the [Simple](https://github.com/ormastes/simple) language.

**Status: early.** Commands in a script create drawings, plate parts, assemblies, simulated machining and a hashed release bundle. Parts written as text also have a linked view of text, sketch and solid; there is no other graphical editor. The command line is packed for Linux x86-64 and, from 0.1.0-pre.2 on, for Windows x86-64 as a [pre-release](https://github.com/ormastes/simple-engineering/releases); the window has to be built from source. No output can run a machine.

**Evidence level: unit and script tests, and a few checks by hand** (listed in [docs/partdown.md](docs/partdown.md)). CI builds the program and every spec natively with a released Simple compiler on Linux x86-64 and on Windows x86-64 and runs them. CI also runs the packed program in a clean Ubuntu 24.04 container. Nothing has been checked on a real machine tool or printer.

## What works

| Area | What it does | Limits |
|---|---|---|
| Document | Exact lengths in whole nanometres, stable IDs, revisioned commands, undo and redo, versioned and hash-sealed native file | |
| Drafting | Lines, polylines, circles, arcs, texts, linear dimensions, line hatches, layers, static blocks with attributes, one layout, PDF plot; `snap` finds the nearest endpoint, midpoint, centre or intersection | Texts in PDF are ASCII; a hatch has one set of continuous lines and copies its boundary, so it does not follow later edits; text, dimensions and hatches are not snapped to |
| DXF | Writes and reads AC1015 ASCII for the entities above; reports what an import loses, with its line number, and will not overwrite the source of an import with reported losses | Other entities, solid, dashed and crossed hatches and hatch boundaries with arcs (except a full circle) are not kept. Header variables, block records, text styles, views, plot settings, plot style handles, the stored measured value of a dimension, and the seed points and path flags of a hatch are dropped without a report. Not checked against another CAD program; the hatch group layout was taken from secondary sources |
| Sketch | Distance, horizontal, vertical and coincident constraints; degrees of freedom and conflicts | |
| Part | One plate with through holes and rounded pockets, driven by parameters; volume, mass and box | Closed-form plate model, not a solid model |
| Assembly | Planar and concentric mates between plates, BOM | |
| Part drawings | Top, front and right view, and full sections at an X or Y position with the cut material hatched; both follow the part | Views need a rectangular outline; a `partdown` part with another one, with fillets or bevels, or an assembly is drawn with the optional [geometry program](docs/partdown.md#the-geometry-program). A section shows only what the plane cuts: no edges behind it and no cutting line in the other views |
| Partdown | A text format for parts and assemblies: parameters with ranges, one extruded rectangle, disc or outline through corners on XY, XZ or YZ with through holes, frames, fixed and revolute joints. Two spellings, native SDN and a subset of Partdown 2, are read, written and edited as one graph. Writes exact STEP AP242, STL, 3MF, GLB, SVG and DXF | Every other feature is refused by name and line, never skipped. See [docs/partdown.md](docs/partdown.md) |
| Simulation | `sim` runs a text scene: timed forces on bodies that move along one axis, torsion springs, prescribed motion, mass and inertia from a `partdown` part; position and angle over time as JSON | No contact and no coupling; a scene that turns on other physics is refused. See [docs/simulation.md](docs/simulation.md) |
| CAM | Facing, pocket, profile and drilling on one virtual three-axis mill; height-map replay; refuses tool or holder collision, travel violation, moves below the stock without `through=`, stale geometry and unsupported commands | Simulation only; see below |
| Release | Dependency graph, manifest with SHA-256 hashes, review bound to those hashes, offline bundle; a part change makes only its own artifacts stale and blocks the release | The review names a person but does not authenticate them |
| Surfaces | Non-rational B-spline curve and surface evaluation; position, normal and curvature gap at a seam | Sampled maxima, no trimming or editing |

`capabilities` prints the same list from the program.

### CAM limits

- The program text starts with `SIMULATION ONLY - NOT A MACHINE PROGRAM`, uses words no controller knows and is written only to `*.simulation.txt`. There is no G-code writer.
- Moves are level or vertical. A pocket needs a tool of exactly twice its corner radius; a profile needs a rectangular outline; a drill needs the diameter of its hole.
- The replay judges cells by their centre. Cells on a feature boundary are counted but not judged, so a gouge, leftover or stock contact smaller than a cell can go unseen. Fixture contact is computed exactly from boxes. Tool changes, spindle, feeds and forces are not modelled.
- A cut or rapid move below the bottom of the stock is refused, beside the stock too. A drill or profile operation may state `through=<depth>`; it then goes that far below the stock and no further, and fixtures and travel are still checked there.
- A bundle check proves that the files agree with each other, not who made them.

## What is unavailable

| Capability | Reason |
|---|---|
| Booleans and general B-rep solids | Not built. Fillets and bevels on `partdown` parts need the optional [geometry program](docs/partdown.md#the-geometry-program) |
| STEP import into scripts, and STEP export of plate parts and scripts | Not built. `partdown` writes STEP for its own parts and, with the geometry program, takes one solid from a STEP file |
| DWG | Needs a licensed DWG library; use DXF |
| Graphical editor for drawings, selection, grips | Not built; `snap` is a query only. Parts as text have the linked view |
| Machine programs | Deliberately absent |
| PCB, RTL, CAE solvers, factory and vehicle workflows | Planned, no code here |

The commands for the missing solid operations exist only to refuse with that reason.

## Run it

`use std.X` resolves only under a `src/lib` next to the source, so link the library of an [ormastes/simple](https://github.com/ormastes/simple) checkout first. Never commit `src/lib`; CI refuses it. It is not in `.gitignore` because the released compiler skips ignored files and would then find no `std` module.

```sh
ln -s /path/to/simple/src/lib src/lib        # Windows: cmd /c mklink /J src\lib C:\path\to\simple\src\lib
export SIMPLE_HOME=/path/to/simple           # lets `simple test` find its runner

simple run src/main.spl capabilities
simple run src/main.spl replay test/fixtures/fixture_plate.cmds test/fixtures/release.cmds
simple test test/01_unit/cam/cam_spec.spl    # one spec file at a time
```

Several scripts run as one session. A line starting with `refuse` must fail. The examples write to `build/`; a script may name any path, so run only scripts you trust. On Windows remove the link with `rmdir src\lib`, never with a recursive delete, which would empty the SDK.

Interpreted, several specs need more than 16 GB with the released compiler. It builds them natively after a small conversion that keeps every assertion:

```sh
sh scripts/native_specs.shs native_specs $(find test -name '*_spec.spl')
simple compile src/native_specs/main.spl --format=native -o build/specs && ./build/specs
rm -r src/native_specs
```

## From an input file to a drawing

```sh
simple run src/main.spl workflow <input> <output folder> <change command>

simple run src/main.spl workflow test/fixtures/bracket.cmds build/bracket set W 150
simple run src/main.spl workflow build/bracket/document.sdn build/bracket set W 160
simple run src/main.spl workflow test/fixtures/gusset_inch.dxf build/gusset "stretch window=5,-1;7,5 by=2,0"
```

It loads the input, applies one change, rebuilds the drawings and the parts list, writes the revision to a staged `document.sdn`, opens that file, and writes `drawing.dxf`, `drawing.pdf` and `parts.txt` from what it opened. `parts.txt` starts with the revision and the first 12 digits of the design hash; the PDF title shows the same digits.

- The input is a command script, a `document.sdn` or a DXF file. A script or document needs a layout. A DXF file must state its unit and hold a paper layout with one view; what an import loses is printed. Commands in the script run as written, so a script that saves files still does.
- The change is one `set`, `constrain` or `stretch` command. A DXF file has no parameters or constraints, so there `stretch` is the way to change a size, and it writes no parts list.
- A conflicting constraint or an impossible size ends with exit code 1, names the reason and the revision that is kept, and writes nothing.
- Only files of an earlier run for a document of the same name are replaced; running the original script again therefore replaces later revisions in that folder. The files are replaced one after another, `document.sdn` first: after a crash in between, the others may show an older design hash.
- The scale and the unit of the DXF example are checked by a second reader inside the spec, not by another CAD program. The DXF fixture was written by hand for this repository.

## Parts as text

```sh
simple run src/main.spl partdown check test/fixtures/partdown/gauge.part
simple run src/main.spl partdown preview test/fixtures/partdown/gauge.part --out build/sketch.svg
simple run src/main.spl partdown view test/fixtures/partdown/gauge.partdown.sdn --do "select:blank.side1" --out build/view.ppm
simple run src/main.spl partdown build test/fixtures/partdown/gauge.part --set width=72 --out build/gauge.step --out build/gauge.scene.sdn
simple model3d render build/gauge.scene.sdn --out build/gauge.ppm   # needs an SDK whose model3d reads meshes
```

The format, its limits and the evidence behind each construct are in [docs/partdown.md](docs/partdown.md).

## Layout

| Path | Holds |
|---|---|
| `src/main.spl` | The one CLI entry |
| `src/engineering/core` | Units, document model, session, storage; shared by all workspaces |
| `src/engineering/app` | Command parsing, replay, workflow, capability list |
| `src/engineering/drafting`, `mech`, `surface`, `cam` | The workspaces |
| `src/engineering/partdown` | Text format for parts and assemblies, exact bodies and exports |
| `src/engineering/simulation` | Scene reader, integrator and the `sim` command |
| `src/engineering/release` | Derived artifacts, review and bundle |
| `test/fixtures` | Original scripts and one DXF file written for this repository |

## Boundaries

Shared interfaces (`GeometryPortV1`, `SimulationPortV1`, `DevicePortV1`, `WorkflowPortV1`) belong to the SDK in [ormastes/simple](https://github.com/ormastes/simple). Orders, stock and accounting belong to [simple-erp](https://github.com/ormastes/simple-erp). RTL and FPGA work belongs to [simple-riscv](https://github.com/ormastes/simple-riscv).

Later stages are in the [engineering, factory and physical emulation plan](https://github.com/ormastes/simply/blob/main/doc/plan/engineering_factory_and_physical_emulation_plan.md).

## License

Apache-2.0, the same as ormastes/simple. See [LICENSE](LICENSE).
