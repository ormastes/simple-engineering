# Release notes

## 0.1.0-pre.3

The geometry program for Windows x86-64.

| File | What it is |
|---|---|
| `simple-engineering-…-linux-x86_64.tar.gz` | the command-line workbench for Linux |
| `simple-engineering-…-windows-x86_64.zip` | the same for Windows; tried on Windows Server 2025 only, not signed |
| `partdown-geometry-…-linux-x86_64.tar.gz` | optional: fillets, bevels, STEP import, a second measurement, drawings of assemblies |
| `partdown-geometry-…-windows-x86_64.zip` | the same for Windows; tried on Windows Server 2025 only, not signed |
| `open-cascade-…-source.tar.gz` | the source of the LGPL libraries in both; not needed to use them |

New since 0.1.0-pre.2:

- `fillet`, `bevel` and `import` steps, `check --geometry`, and drawings of whole assemblies work on Windows too, with the geometry program.
- `check` takes about 16% less time.
- `partdown view` and the window, which has to be built from source, draw through DrawIR, Engine2D and Engine3D of the Simple library.

Known limits: the drawing window is not in these packages. `check` of 1,000 steps takes about 0.1 to 0.2 s, not the 0.05 s aimed for. Nothing has been checked on a real machine tool or printer: check a part in your CAD program before you make it.

## 0.1.0-pre.2

The first package for Windows x86-64, and the geometry program for Linux x86-64.

| File | What it is |
|---|---|
| `simple-engineering-…-linux-x86_64.tar.gz` | the command-line workbench for Linux |
| `simple-engineering-…-windows-x86_64.zip` | the same for Windows; tried on Windows Server 2025 only, not signed |
| `partdown-geometry-…-linux-x86_64.tar.gz` | optional: fillets, bevels, STEP import, a second measurement, drawings of assemblies |
| `open-cascade-…-source.tar.gz` | the source of the LGPL libraries in that program; not needed to use it |

New since 0.1.0-pre.1:

- `fillet`, `bevel` and `import` steps, `check --geometry`, and drawings and sections of whole assemblies, all with the geometry program. There is none for Windows yet; there these steps are refused.
- Outlines with arcs, and a constraint that puts two corners, or a corner and the origin, in one place.

Known limits: the drawing window is not in these packages. `check` of 1,000 steps takes about 0.1 to 0.2 s, not the 0.05 s aimed for. Nothing has been checked on a real machine tool or printer: check a part in your CAD program before you make it.
