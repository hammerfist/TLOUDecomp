# codex-third reconstruction log

## 2026-12-10

### TU 9

- Added ten offset-based accessors at `0x14610`, `0x14620`, and `0x14680`–`0x146f0` in `src/unsorted/tu_0009.cpp`.
- Build result: 4 `MATCH`, 6 `MISMATCH`; all ten compile and are recorded as `reconstructed` / `compiles`.
- TU 9 has no evidenced source path. Its `common` module assignment is low-confidence neighbour interpolation. Names remain address placeholders and the type fields are named by offset.
- The other eight TU 9 functions inspected were more complex; they were released without source changes.

### TU 10, dialogue manager

- Added imported-symbol callbacks at `0x14750`, `0x14820`, and `0x14880`, the constant-return method at `0x14d30`, the byte reset at `0x14f80`, and twelve tiny methods at `0x18000`–`0x180b0` in `src/shared/common/audio/dialog-manager.cpp`.
- Added the offset-based global layout `Unk_001565d98` and its globals to `src/include/unk/common-audio.h`.
- `OnSymbolImported` is supported by the function's own assert string. It is address-qualified in the recorded name because the same short name already exists at `0x8c4350`.
- Build result: 13 `MATCH`, 4 `MISMATCH`; all 17 compile and are recorded as `reconstructed` / `compiles`.
- The four mismatches are `0x14750`, `0x14820`, `0x14880`, and `0x14f80`. The dialog registration and relocation logic has not been behaviorally tested. Roles and exact prototypes of the tiny vtable methods remain unresolved; their current signatures use the vtable receiver evidence and observed return registers.

### Checks and next work

- `python tools/tlou.py check`: 0 errors; warnings remain elsewhere in the shared working tree.
- Next: continue TU 10 from the remaining unclaimed small vtable methods, then revisit larger process and initialization methods when their dependencies are clearer.
- Initial implementation commit: `294d37f528e305f3ff3fcfa2b8af40043c64c165` (`Reconstruct dialog manager callbacks and TU 9 accessors`).
