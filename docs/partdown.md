# Partdown: parts and assemblies as text

A part or an assembly is a list of named steps in the order in which they are carried out. Two spellings are read into the same graph:

- **native SDN** (`*.partdown.sdn`), the reference form, in mm, cm, m, in or ft;
- a **subset of Partdown 2** (`*.part`, `*.asm`), always in millimetres and degrees.

The graph, not the text, is bound, built and compared. Nothing in a file can run a program: values are arithmetic with `+ - * /`, brackets, `abs`, `min`, `max` and `floor`.

## Commands

```
partdown check <file>                 read, bind and check; --geometry also checks the body in the geometry program
partdown inspect <file>               parameters, bodies, parts, joints, digests
partdown preview <file> --out x.svg   --view sketch[:name] | views | section-x | section-y, --at <mm>
partdown scene <file>                 scene SDN on stdout for viewers, only consume on exit 0
partdown build <file> --out x.step    .step .stl .3mf .glb .scene.sdn, several --out at once
partdown convert <file> --out x.part  .partdown.sdn, .part or .asm
partdown edit <file> set <name> <value> | rename <old> <new>   [--expect <revision>]
partdown view <file>                  source, sketch and part linked; see below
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
| `corner: {at: [x, y]}`, three or more in a sketch | one closed outline through the corners in their order, counterclockwise; it may go in and out but not cross itself. `through: [x, y]` beside `at` makes the edge to the next corner an arc that runs through that point; at most 40 arcs. The body is exact in STEP; its three views and sections need the geometry program | own to the SDN form: writing `.part` source is refused |
| `constraints:` of a sketch: `horizontal: {a, b}`, `vertical: {a, b}`, `coincident: {a, b}`, `distance: {a, b, value}` | hold two corners level, upright, in one place (a corner on `origin`) or a distance apart; they move the ends of an arc, not the point it runs through; a value may use parameters. `origin` names the origin of the sketch, so no corner can be called that. The written places are where solving starts. Level, upright and straight distances are exact; a slanted distance is within 2 nm. A contradiction is `PD-CONSTRAINT` on its line, a constraint that adds nothing is the warning `PD-REDUNDANT`, and what is left free is reported. At most 50 corners and 100 constraints | own to the SDN form: writing `.part` source is refused |
| `extrude` along the normal | yes, one for each part, from a sketch with one shape | observed |
| `hole` through the body | from `.end`, or `.top` on XY; `at` is in sketch axes | observed; the axes of a bottom face are only inferred, so holes from there are refused |
| `place` (frame) with origin, z, x | yes; without x, global X is used, or global Y when z is within 0.9 of X | default inferred |
| `use` of a part with parameters | yes, relative paths inside the folder of the assembly | observed |
| `fixed`, `revolute` with `at` and `limit` | yes; the first end is the parent, limits include their ends | observed |
| `same_way: true` | the Z axes agree | observed |
| `same_way` left out | the child faces the parent: X agrees, Z opposes | inferred |
| `material` | a label; no density or strength is looked up | - |
| `color`, `made`, `mass`, `check`, `tolerance` and similar | a warning; the shape is not affected, and a conversion is refused | - |
| `chamfer: {corners: "blank", size: 3}`, once for each part | 45 degrees on the four upright corners of a rectangular body; the sides keep their names, the new faces are `<step>.side0` to `side3` | own to the SDN form: no Partdown 2 spelling was seen, so writing `.part` source is refused |
| `fillet: {face, with, size}`, `bevel: {face, with, size}` | round or 45 degree edges: the outer rim of `face`, or with `with` the edges both faces share. They come after the holes. Old faces keep their names, new ones are `<step>.face1` and so on. **Needs the geometry program**, see below | own to the SDN form: writing `.part` source is refused |
| `import: {file: "x.step"}` | one solid from a STEP file inside the folder of the design, at most 64 MiB, as the only body; its faces are `<step>.face1` and so on, in the order of the file. **Needs the geometry program** | own to the SDN form |
| every other feature: arcs, slots, booleans, blind holes, patterns, mirrors, sliding joints, nested assemblies | refused by name and line | - |

## Opening a source in Simple 3D

Set `SIMPLE_PARTDOWN` to the absolute path of the trusted `simple-engineering` executable. With a Simple build that includes [model3d Partdown input](https://github.com/ormastes/simple/pull/22833), run `simple model3d inspect examples/gauge.part` or `simple model3d view examples/gauge.part`. The viewer asks the workbench for a scene. For output reaching the 16 MiB capture limit, use `partdown build` with a `.scene.sdn` output file and open that file instead.

In the Engineering workbench, `partdown view examples/gauge.part --do "in pan-left pan-up" --out detail.ppm` produces a close-up without changing the source.

## Exactness

- Values are exact fractions. A length that is no whole number of nanometres is an error; `--quantize nearest-nm` rounds it and says so.
- A step sees only the steps before it. Unknown, later, circular and duplicate names are different errors.
- STEP (AP242) uses planes, cylinders, lines and circles and approximates nothing. Holes that touch each other or the outline are refused.
- STL, 3MF, GLB and the viewer scene are meshes. `--tolerance` (0.05 mm) limits how far a chord may be from its circle; `build` prints the largest distance.
- STEP, STL and 3MF are Z up in millimetres. GLB is Y up in metres. The scene is Y up in millimetres.
- STEP does not carry parameters, history, joints, limits, material or colour. Placed parts keep one shared shape and a transform for each use.

## The geometry program

`fillet`, `bevel`, `import`, `check --geometry` and body drawings of assemblies or XZ/YZ parts need `partdown-geometry`, a separate optional program built on Open CASCADE. Three views of outlines with hidden edges also use it. Local sketch previews work without it. For Linux x86-64 it is a file of its own in the [pre-releases](https://github.com/ormastes/simple-engineering/releases) from 0.1.0-pre.2 on, and for Windows x86-64 from 0.1.0-pre.3 on, with a README that tells how to use it. Or build it once (git, cmake, clang and, on Linux, lld; on Windows in Git Bash with ninja and llvm-mingw; a few minutes and about 60 MB):

```sh
sh scripts/build_geometry.shs build/geometry-work ~/.local/partdown-geometry
export PARTDOWN_GEOMETRY=~/.local/partdown-geometry/bin/partdown-geometry   # or put it on PATH
```

- Without it, `check` says that the body was not built, `build` is refused, and the linked view shows the body before these steps and says so. No output passes the unfinished body off as the part.
- Each job is one process with a limit of two minutes. Once the window has a frame, it updates the status line before starting an uncached external build. It reuses the displayed pixels and keeps the revision visible. Esc stops a job that takes longer than half a second; the text and the last picture stay, and R tries again. A crash, a time-out or an unreadable answer is a refusal that writes nothing.
- Every step must give one valid solid. An edge that runs into another feature is refused: Open CASCADE can return a solid there that is valid and still wrong. In one such case it was 0.9 mm³ too large.
- `check --geometry` also measures bodies that need no such step and refuses if the two programs disagree by more than one part in 10⁹.
- The STEP file is read back and compared before it is taken. The same part gives the same file.
- Parts with these steps can be used in assemblies: their STEP files are taken over whole into the file of the assembly, and equal parts are made once.
- It also draws what the workbench cannot: three views and sections of such parts and of whole assemblies, and three views of outlines with hidden edges. These drawings carry the overall sizes only. Curves other than lines and circles are drawn as short lines at most 0.01 mm off, and the borders between tangent faces are left out. In a section of an assembly every second body is hatched the other way.

The libraries are unchanged Open CASCADE Technology 8.0.2 under the LGPL 2.1 with its exception, as separate shared libraries that you can replace. Their licence texts are installed beside the program. A pre-release has them only in the file of the geometry program, with their source in another file beside it.

`scripts/check_geometry.shs <workbench> <program>` tries all of this and compares volumes with closed forms.

## Edits

The text is the only editable copy. `edit` replaces the characters of one value and leaves every other byte, comment and line end. It reads the result back and refuses it if any other step changed. `rename` follows references and refuses when the name has a second meaning. A caller that states `--expect <revision>` is refused if the file has changed since.

## Source, sketch and part in one window

![The plate with its right side selected](images/partdown_linked_view.png)

`src/window/main.spl` is a program of its own for one file. For a part it shows the text, the sketch with its dimensions and the body, all of the same revision. For an assembly it shows the text, the joints that turn and the placed parts.

The picture is a list of DrawIR commands that carry the names of the edges and values. Engine2D paints them, and Engine3D draws the shaded body as one image among them. Both are used through their software renderers, so no graphics driver is needed. The full DrawIR executor of the library is not used: compiling it was stopped at 24 GB of memory. The part of it that is needed here is in `src/engineering/partdown/canvas.spl`. After checking corner handles, a sketch click replays the edge strokes into one pixel in Engine2D. The last painted edge wins. A miss still selects the nearest curve within seven pixels. A test compares the drawn body with what a click finds.

| Do | What happens |
|---|---|
| click a face, an edge, a hole, a line or a value | the face, the edge that makes it and the lines behind both are marked |
| drag an edge or a circle | the one length parameter that moves it follows, in steps of 0.5 mm or 1/16 inch and inside its range; letting go is one change in the text |
| Enter, a value, Enter | changes the selected parameter, the diameter of a hole, the height of the body, the size of a chamfer, fillet or bevel or the angle of a joint; `at=[pitch, 4]` names another value of the same step |
| B, O or P, then clicks in the sketch | draws a rectangle, a circle or an outline through corners, on a grid of 0.5 mm or 1/16 inch. A circle on the body is a hole. Anything else replaces the outline of the sketch; a part without one gets a sketch and a body. Each shape is one change |
| drag a corner | moves it, when its place is written as two numbers |
| L, U, N or D on a selected edge or corner | holds its ends level, upright, in one place or at a distance; N is for one corner, which it puts on the origin; D asks for the value. Two corners selected one after the other are taken as the pair, one corner alone is tied to the origin. The same key again takes L, U or N away, D with nothing typed takes the distance away. Drawing another outline drops the constraints of the old one |
| E on a selected edge, a depth, Enter | makes it an arc that stands out by that much in its middle, or goes in with a minus; nothing typed or 0 makes it straight again |
| M on a selected face, then click others | the distance or angle to each, or the diameter of a round face; M on the same face ends it |
| Ctrl+Z, Ctrl+Y, Ctrl+S (or Cmd) | undo, redo, save |
| Shift+arrow keys on the part | move the image by one tenth of the pane at the orbit center. Ordinary arrows turn the part. F recenters the part and resets zoom. Panning leaves dimensions and export coordinates unchanged |
| drag, wheel, 1-7, F, X Y Z, [ ], C, H, I, A, W on the part | turn, zoom, standard views, fit, section, move it, no section, hide, isolate, show all, wider selection |

On a graphical Ubuntu 24.04 x86-64 host, download and unzip the `partdown-window-linux` artifact from a trusted Engineering CI run. It includes the window, the SDK display provider and a sample part. The command-line release archives remain separate.

```sh
sha256sum -c partdown-window-linux.tar.gz.sha256
tar -xzf partdown-window-linux.tar.gz
cd partdown-window-linux
SIMPLE_SPL_WINIT_PATH="$PWD/libspl_winit.so" ./partdown-window examples/gauge.partdown.sdn --timings
```

To measure drag feedback, run `partdown-window examples/gauge.partdown.sdn --timings`. After the first frame, drag a sketch edge or corner three pixels. The window submits a status line over the retained frame before computing the new geometry. One `drag_ack` record per gesture reports whether submission succeeded and the elapsed nanoseconds from handling the threshold event through the presentation call. Compare successful submissions with 16,666,667 ns. A failed submission is a missed acknowledgment. This excludes time in the event queue and display scanout.

Measurements come from the exact planes and axes, not from the triangles.

An edge that no parameter moves, or that several move, is not dragged; the window says which. A change that cannot be built is refused and changes nothing. A file saved by another editor shows up within a second, and so does the file of a part in an assembly. If that text cannot be built, the last good picture stays, marked in red with its revision and the reason. A save is refused when another program saved the file in between, and closing with unsaved changes asks once.

```
simple compile src/window/main.spl --format=native -o build/partdown-window
SIMPLE_SPL_WINIT_PATH=<libspl_winit of the SDK> build/partdown-window part.partdown.sdn
```

`partdown view <file> --do "click:1350,500 set:width=72 undo" --out view.ppm` does the same without a window, in a picture of `--size` 1440x860. Its steps are `click:x,y`, `drag:x,y,x,y`, `select:name`, `line:n`, `set:name=value`, `undo`, `redo`, `save`, `reload`, `measure`, `draw:box`, `draw:circle`, `draw:corners`, `finish`, `horizontal`, `vertical`, `coincident`, `distance:<value>`, `bend:<depth>`, `pan-left`, `pan-right`, `pan-up`, `pan-down` and the words of `simple model3d view`.

`partdown new <file.partdown.sdn>` writes an empty part to draw in. Shapes are drawn only in the SDN form. Sketch drawings stay in the sketch plane. Body views and sections use world coordinates. For an XZ or YZ sketch, install the geometry program to produce these body drawings. A section at `--at -19` means −19 mm on the selected world axis, including for inch designs. XY outlines with hidden edges also need the geometry program for three views.

Not there yet: constraints between arcs or on their radius, and chamfered corners of an outline with arcs.

## How it was checked

CI builds the program natively on Linux and on Windows Server 2025 and runs the specs in `test/01_unit/partdown` and `test/03_system/partdown_spec.spl`.

By hand on macOS arm64, 2026-12-29, not part of CI: Open CASCADE 8.0.1 read the STEP files of four fixtures (a plate at width 72, an inch block on XZ, a disc on YZ, a two-part assembly) as valid solids in millimetres. Volumes agreed with the closed form to a millionth of a mm³, and boxes and placements were as expected. trimesh 5.2.6 found the STL, 3MF and GLB meshes watertight with outward normals. ezdxf 1.4.5 found no errors in the three drawings.

By hand on macOS arm64, 2026-12-31: Foxtrot (Formlabs, commit 69fb376), a STEP reader with its own geometry code and without Open CASCADE, read the plate at width 72, the plate with cut corners, the outline with arcs and the two-part assembly. All became closed meshes. Their volumes are at most 0.008 % above the closed forms, as its circles are polygons, and the lever stands where this program's own mesh has it.

On macOS arm64, 2026-12-30, Open CASCADE 8.0.2 read a drawn L-shaped part with a hole and the plate with cut corners as valid solids, with the same volumes and boxes.

The window opened on the plate on macOS arm64, 2026-12-30, and followed a change that another program saved. With the drawing by Engine2D and Engine3D it was opened again on 2026-12-31 and ran without an error, but the screen was off or locked, so only its pictures written to files have been looked at. Its clicks, drags and keys are tested without a window; nobody has used it by hand yet, and it was not opened on Linux.

Each build also unpacks the Linux package in a clean Ubuntu 24.04 without network and runs `check`, `build`, `preview` and `new` there. The Windows package is unpacked on the machine that built it and does the same with only the folders of Windows on the path. Not checked: other CAD programs, printers and slicers, other versions of Windows, and the window on Windows.

## Speed

A new process for each command, on an Apple M5 Max with macOS, 2026-12-30, from a native build of this repository. The parts are generated: one parameter, `let` steps that use earlier names, one plate.

| Command | Median | 95th percentile | Memory | Runs |
|---|---|---|---|---|
| `check`, 100 steps | 8 ms | 9 ms | 5 MiB | 40 |
| `check`, 1,000 steps | 66 ms | 75 ms | 18 MiB | 40 |
| `check`, 10,000 steps | 0.73 s | - | 163 MiB | 3 |
| `build` of the plate with a new width, STEP and scene | 6 ms | 6 ms | 4 MiB | 40 |

In the linked view, one step of a drag recomputes sketch and body in about 1 ms, and drawing 1440x860 points takes 51 ms for the plate and 98 ms for the plate with the lever (mean of ten, 2026-12-31, on the same machine). That is inside the 120 ms for an edit, but not within one frame of a 60 Hz screen. CI prints the times of `check` on its shared Linux x86-64 machine for comparison.

The native suite also reports `WARM` times for strict decoding and binding of 1,000 steps in one process. Each profile discards one warm-up and reports p50 and p95 for decoding, binding and their combined duration from 40 paired samples. Compare ASCII with ASCII distinct for the effect of alternating operand order. Compare ASCII distinct with mixed for the effect of changing one label to UTF-8. These measurements exclude disk access, command reporting and rendering. The reader reuses the last successfully parsed let expression within a document, while binding each step separately.

Labels and comments in other scripts take the same time. The table is older than the present word scanner. With it, `check` at 1,000 steps takes 80 ms instead of 94 ms (medians, both measured side by side on 2026-12-30 with other work running). The design asks for 50 ms at 1,000 steps, which is not met. It asks for 120 ms for an edit of the plate, and a full rebuild takes 6 ms, so there is no cache of partial results. The design's reference is an installed package on a named Linux x86-64 machine. Each build measures its package on a shared build machine with `scripts/measure_package.shs`. This is 2026-12-30, Intel Xeon Platinum 8370C, 4 processors, Linux 7.0, 40 runs each. "First" is one run after the file cache was dropped.

| Command | First | Median | 95th percentile | Memory |
|---|---|---|---|---|
| `check`, 100 steps | 24 ms | 14 ms | 14 ms | 5 MiB |
| `check`, 1,000 steps | 150 ms | 137 ms | 144 ms | 22 MiB |
| `build` of the plate with a new width, STEP and scene | 19 ms | 8 ms | 8 ms | 5 MiB |
| The same with a fillet and two bevels, in the geometry program | 206 ms | 98 ms | 99 ms | 39 MiB |
| `check --geometry` of the plate | 138 ms | 42 ms | 43 ms | 36 MiB |
| The geometry program alone, `version` | 75 ms | 17 ms | 18 ms | 25 MiB |

The word scanner, whole numbers and the lookup of step lines were made faster after these measurements. On one shared Linux build machine on 2026-12-31, old and new programs in turn, three times 40 runs each, `check` at 1,000 steps takes 96 ms instead of 114 ms (middle of the three medians) and 17 % fewer instructions. The 50 ms are still not met.

Such a machine is not a fixed reference. Most of the time of `check` goes to the bookkeeping of the Simple runtime for arrays and allocations, not to one function of this program.

## Limits

Files up to 1 MiB, 20,000 steps, 256 parts and 32 levels in one expression, 128 parts in an assembly, 20,000 points in a face.
