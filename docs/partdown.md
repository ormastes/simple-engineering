# Partdown: parts and assemblies as text

A part or an assembly is a list of named steps in the order in which they are carried out. Two spellings are read into the same graph:

- **native SDN** (`*.partdown.sdn`), the reference form, in mm, cm, m, in or ft;
- a **subset of Partdown 2** (`*.part`, `*.asm`), always in millimetres and degrees.

The graph, not the text, is bound, built and compared. Nothing in a file can run a program: values are arithmetic with `+ - * /`, brackets, `abs`, `min`, `max` and `floor`.

## Commands

```
partdown check <file>                 read, bind and check
partdown inspect <file>               parameters, bodies, parts, joints, digests
partdown preview <file> --out x.svg   --view sketch[:name] | views | section-x | section-y, --at <mm>
partdown build <file> --out x.step    .step .stl .3mf .glb .scene.sdn, several --out at once
partdown convert <file> --out x.part  .partdown.sdn, .part or .asm
partdown edit <file> set <name> <value> | rename <old> <new>   [--expect <revision>]
```

`--set name=value` changes a parameter for one run and never the file. `--pose joint=degrees` turns a revolute joint. `--json` makes `check` and `inspect` answer in JSON. Exit code 0 is done, 1 is a refused design or request, 2 is a wrong command line.

An output is written only when every requested output is ready. An output that would replace an input of the design is refused, by content, so a link or another spelling of its path does not help.

## What is supported

The evidence column says where the meaning of the Partdown 2 spelling comes from. No official description of the language was found. *Observed* means that a public specimen or the PartUp reference (Apache-2.0, commit `45b5e361`) shows it; *inferred* means that this program had to choose. No text or code was copied from PartUp.

| Construct | Here | Evidence |
|---|---|---|
| `param` with type, value, `in a..b`, label | yes; both ends belong to the range | observed |
| `let` | yes | observed |
| planes `xy`, `xz`, `yz` with an offset | X-Y with normal +Z, X-Z with normal -Y, Y-Z with normal +X; the offset follows the normal | observed |
| `rect`, full sides about `center`; `circle` with `d` or `r` | yes; the first two sides are positional, the centre defaults to the origin | observed |
| `extrude` along the normal | yes, one for each part, from a sketch with one shape | observed |
| `hole` through the body | from `.end`, or `.top` on XY; `at` is in sketch axes | observed; the axes of a bottom face are only inferred, so holes from there are refused |
| `place` (frame) with origin, z, x | yes; without x, global X is used, or global Y when z is within 0.9 of X | default inferred |
| `use` of a part with parameters | yes, relative paths inside the folder of the assembly | observed |
| `fixed`, `revolute` with `at` and `limit` | yes; the first end is the parent, limits include their ends | observed |
| `same_way: true` | the Z axes agree | observed |
| `same_way` left out | the child faces the parent: X agrees, Z opposes | inferred |
| `material` | a label; no density or strength is looked up | - |
| `color`, `made`, `mass`, `check`, `tolerance` and similar | a warning; the shape is not affected, and a conversion is refused | - |
| every other feature: polygons, slots, fillets, chamfers, booleans, blind holes, patterns, mirrors, sliding joints, nested assemblies | refused by name and line | - |

## Exactness

- Values are exact fractions. A length that is no whole number of nanometres is an error; `--quantize nearest-nm` rounds it and says so.
- A step sees only the steps before it. Unknown, later, circular and duplicate names are different errors.
- STEP (AP242) uses planes, cylinders, lines and circles and approximates nothing. Holes that touch each other or the outline are refused.
- STL, 3MF, GLB and the viewer scene are meshes. `--tolerance` (0.05 mm) limits how far a chord may be from its circle; `build` prints the largest distance.
- STEP, STL and 3MF are Z up in millimetres. GLB is Y up in metres. The scene is Y up in millimetres.
- STEP does not carry parameters, history, joints, limits, material or colour. Placed parts keep one shared shape and a transform for each use.

## Edits

The text is the only editable copy. `edit` replaces the characters of one value and leaves every other byte, comment and line end. It reads the result back and refuses it if any other step changed. `rename` follows references and refuses when the name has a second meaning. A caller that states `--expect <revision>` is refused if the file has changed since.

## How it was checked

CI builds the program natively on Linux and runs the specs in `test/01_unit/partdown` and `test/03_system/partdown_spec.spl`.

By hand on macOS arm64, 2026-12-29, not part of CI: Open CASCADE 8.0.1 read the STEP files of four fixtures (a plate at width 72, an inch block on XZ, a disc on YZ, a two-part assembly) as valid solids in millimetres. Volumes agreed with the closed form to a millionth of a mm³, and boxes and placements were as expected. trimesh 5.2.6 found the STL, 3MF and GLB meshes watertight with outward normals. ezdxf 1.4.5 found no errors in the three drawings.

Not checked: other CAD programs, printers and slicers, Windows, and an installed package.

## Speed

A new process for each command, on an Apple M5 Max with macOS, 2026-12-30, from a native build of this repository. The parts are generated: one parameter, `let` steps that use earlier names, one plate.

| Command | Median | 95th percentile | Memory | Runs |
|---|---|---|---|---|
| `check`, 100 steps | 8 ms | 9 ms | 5 MiB | 40 |
| `check`, 1,000 steps | 66 ms | 75 ms | 18 MiB | 40 |
| `check`, 10,000 steps | 0.73 s | - | 163 MiB | 3 |
| `build` of the plate with a new width, STEP and scene | 6 ms | 6 ms | 4 MiB | 40 |

Labels and comments in other scripts take the same time. The design asks for 50 ms at 1,000 steps, which is not met. It asks for 120 ms for an edit of the plate, and a full rebuild takes 6 ms, so there is no cache of partial results. The design's reference is an installed package on Linux x86-64; that was not measured.

## Limits

Files up to 1 MiB, 20,000 steps, 256 parts and 32 levels in one expression, 128 parts in an assembly, 20,000 points in a face.
