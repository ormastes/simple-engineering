# simple-engineering

CAD/CAE, electronic design, factory and simulation applications for the [Simple](https://github.com/ormastes/simple) language.

**Status: planned.** This repository holds no application code yet and nothing here can be installed.

## Scope

- CAD documents, assemblies, drawings and bills of material
- PCB and educational RTL design workflows
- Structural, thermal, fluid and acoustic solver workflows
- Factory layout, capacity replay and digital twins
- Vehicle service and weather replay profiles

Shared interfaces (`GeometryPortV1`, `SimulationPortV1`, `DevicePortV1`, `WorkflowPortV1`) belong to the SDK in [ormastes/simple](https://github.com/ormastes/simple). Orders, stock and accounting belong to [simple-erp](https://github.com/ormastes/simple-erp). RTL and FPGA work belongs to [simple-riscv](https://github.com/ormastes/simple-riscv).

## Plan

The first stage is E0: inventory, fixtures and API. See the [engineering, factory and physical emulation plan](https://github.com/ormastes/simply/blob/main/doc/plan/engineering_factory_and_physical_emulation_plan.md).

A `package.sdn` and CI are added with the first application code.

## License

Apache-2.0, the same as ormastes/simple. See [LICENSE](LICENSE).
