# Picross Rust core

The Rust engine is the first stage of the C-to-Rust migration.

- `no_std`: no operating-system or allocator dependency.
- Fixed-size buffers for the existing 5, 10, 15 and 20 cell boards.
- Ports clue calculation, line solving, grid solving and deterministic puzzle generation.
- The current GBA hardware frontend remains in C for now. This keeps the playable ROM intact while the Rust core is validated independently.

Run tests from this directory:

```sh
cargo fmt --check
cargo test --all-targets
cargo test --release --all-targets
```

Next: integrate the Rust core into the GBA build, then migrate display, input and SRAM code.
