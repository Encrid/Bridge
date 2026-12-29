# src/bridge/bridge_ticks.h

This header gives `BRIDGE_TICKS()`, by how much a world moves its tick: `docs/intern/storage/storage_age.c.md`.
It also gives `BRIDGE_PUBLISHES()`, by how much a publish moves the count `published` of a module: `docs/intern/block/block_publish.c.md`.
Each is 1. Only a test build can set another number: `docs/intern/bridge/bridge_ticks.c.md`.
