---
name: srvrui-widget
description: Change or verify a SrvrUI widget, renderer, theme, font, or SDL3 host adapter using the pure core, standalone tests, and matched SrvrOS checks.
---

Use [the host guide](../../../docs/host-showcase.md) for standalone CMake and
SDL3 runs, and [the test inventory](../../../tests/README.md) to choose focused
coverage. Start with the core-only CMake build for a pure widget or renderer
change. Enable SDL3 for adapter and showcase work.

State, layout and clips are caller-owned. Keep native resources and services
in `adapters/` or SrvrOS. Compare a full render with clipped repaint when
geometry, density or drawing changes. Exercise focus and cancellation when
interaction changes. Check [logical geometry and backing density](../../../docs/render-density.md)
for 1x and 2x behavior.

Changes consumed by SrvrOS also need the matching integration checks described
in [AGENTS.md](../../../AGENTS.md). Publish the toolkit commit before updating
the OS pin. Report host and guest results for the revisions actually tested.
