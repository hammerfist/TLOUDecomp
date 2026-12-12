# Menu rendering and gallery textures

TU 382 contains 58 functions at 0x31aff0 through 0x31e10e. The only path
evidence comes from an inline HUD queue assertion. The translation unit stays
in `src/unsorted/tu_0382.cpp`.

* The renderer at host +0x10 owns a 0x1740-byte treasure scene at renderer +0x60.
  Its constructor sets the vtable address point to 0x14a7f10. TU 375 keeps the
  class definition local, so `unk/game-menu.h` binds its methods by linkage name.
  The line-state call at 0x31b332 uses TU 1359 via `unk/render.h`.
* The 26 material slots at +0x68 are indexed by the drawing paths. The logo
  lookup first uses the category 1 language code and then the default variant.
  On unload, 0x31b6a8 leaves +0x130 alone. The extra slot at +0x100 depends on
  a third level but is looked up in the second level's material table. The
  individual material names remain external references into the original image.
* 0x31df40 refreshes a ten-update countdown. On expiry 0x31bb80 clears the
  256-byte pending path at +0x288, compares against the active path at +0x188,
  and releases a valid old texture. Index 8 needs a valid texture and state 3.
  Index 9 bypasses the material lookup.
* Text and parameter layout use TU 386. The size at +0x3c is returned through a
  hidden return pointer by both 0x31ce40 and 0x31cf30. This accounts for their
  ABI argument count warnings. The 0x31d650 warning concerns the saved fourth
  argument in RAX, forwarded on the successful tail path. Its return is inferred
  void. Unused argument types on wrappers without direct callers are uncertain.
* 0x31d020 splits a quad into three strips and eight corner pieces before
  interpolating attributes. 0x31daa0 supplies twelve points to 0x31d7d0,
  whose texture coordinate advances by accumulated path length. Vertex fields
  not initialized in the image are intentionally left unwritten.

The layout, material, and rendering interfaces are provisional. Compilation and
object comparisons do not verify live drawing or asset loading.


## TU 384 menu quad helpers

No path is recorded for the 16 functions in 0x3266f0..0x32a8e6. TU 382
calls 0x3266f0 with a two-word temporary and 0x326700 with that context.
The latter saves, sets and restores the global colour amount. Both 0x328420
and 0x32a270 consist solely of a return instruction.

The vertices use the existing Unk_HudVertex layout. At 0x3290d0 position
and UV use weighted sums, while the first colour uses differences and a
final alpha scale. At 0x328c50 the four jump targets form two vertical
and two horizontal gradients. The material index is a stack argument.
The first float register is ignored at 0x327fb0. The final two opacity
factors at 0x329220 are read from the stack.

At 0x326c30 the renderer clips against five horizontal bands. It reverses
the interpolation and opacity endpoints for mirrored quads. The seven
panels at 0x329490 reuse the colour and UV logic from 0x329220.
Unused arguments, original types and live rendering remain unverified.
