# Fortress Scout

A browser-only Minecraft Java Nether Fortress layout explorer. It uses Cubiomes to locate viable fortress attempts and generate each fortress's internal piece list, then ranks layouts with a transparent heuristic.

## Deploy

1. In this repository, open **Settings → Pages**.
2. Under **Build and deployment**, set **Source** to **GitHub Actions**.
3. Open **Actions** and run **Build and deploy Fortress Scout**, or push another commit to `main`.
4. When the deployment succeeds, open the Pages URL shown in the workflow's deployment environment.

The workflow fetches Cubiomes and compiles the C analysis binding to WebAssembly using Emscripten. The page itself runs the analysis locally; the seed is not sent to a server.

## Current scope and accuracy

- Targets the 26.2 generation family. Nether Fortress placement and piece layout are generated using Cubiomes' 1.21 Winter Drop generator profile; the 26.2 changes do not alter Nether Fortress generation.
- Reports fortress coordinates, piece counts, bridge/corridor/crossing counts, spawner-bridge count, footprint, and a sortable layout score.
- The score is a heuristic for comparing layouts, **not** a predicted Wither Skeleton spawn rate or a block-level spawn simulation.
- Confirm candidate fortresses in-game before committing to a farm design.

## Credits and licensing

Cubiomes is by Cubitect and is MIT-licensed: https://github.com/Cubitect/cubiomes
