# src/platform/: SDK runtime code

`ps4/crt/` holds the statically linked PS4 SDK C runtime pieces that sit inside the game image: the ELF
entry point (crt0, TU 689, 0x6d1e10) and `_init`/`_fini`. This is SDK code, not game code.
Background: `docs/subsystems/startup.md` section 1, `docs/platform/`.

## Rules

* Reconstruct only what is needed to document the boot path and the interface; names come from NID hashes
  of the imports they call (`nid-hash`) or from exact structure (`sdk-known`).
* Never copy, paraphrase or include Sony SDK headers or sources. Declare imported functions in
  `include/unk/sce-*.h` (or `include/compat/` for standard libc) with signatures derived from the code.
* Other SDK and third-party code (Gnm, Gnmx, GpuAddress, Havok, Scream, FIOS2, zlib, crypto, ICE, pffft) is
  **not** reconstructed here or anywhere: see `docs/subsystems/overview.md` section 3. Ask the lead before
  adding a new directory under `platform/`.
* System-library import stubs and NIDs: `tlou.py nids`, `docs/platform/imports.md`.
