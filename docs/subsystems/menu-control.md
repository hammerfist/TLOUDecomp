# Menu controls (TU 388)

The path in the assertions identifies `t1ps4/src/game/menu/menucontrol.cpp`.
All 440 functions compile and map to symbols. The default compiler reports
62 MATCH, 4 MATCH* and 374 MISMATCH. These are source reconstructions.

## Layout and dispatch

* The Control constructor at 0x338150 initializes the two transforms and
  progress at +0x20, +0x48 and +0x70. The +0x20 object has the layout of
  `Unk_MenuColorAnim`. The control vtable has 19 common entries. Slots +0,
  +8 and +0x10 return colour transforms by hidden pointer.
* The complete and deleting destructors share the release at source slot
  +0x18. All 44 additional pairs with the same normalized instructions
  restore the Control vtable. Empty derived destructor bodies rely on the
  compiler to emit this base cleanup. Paired markers trigger a dangling
  marker warning in the linter even though the build maps both symbols.
* The 0x14ad830 family has five additional virtual slots. Its two colour
  animations start at +0xb0 and +0x10c. The constructor initializes both
  selection indices at +0x168 and +0x16c from a clamped data-source value.
* The list variants at 0x14adce8 and 0x14ade60 share bounds calculations,
  row counts and selection masks. Their setting blocks use separate guards.
  Reset at 0x3380e0 leaves the execution-list guard untouched.
* The dropdown constructor allocates a 0x20-byte source wrapper and a
  0x1e0-byte list. Its wrapper forwards selected source methods to +0x10
  while retaining an independent index at +0x18.

## Selection and remaining uncertainty

The shared declarations in `unk/game-menu.h` and `unk/menu-control.h` are
partial. The selection update at 0x33cf80 and both list renderers are
implemented. Tests cover scrolling, row clipping and focus transitions.
The caption and second image rectangles at 0x35f7d0 default to zero on
empty paths where the original left coordinates uninitialized.
The wrapper slot +0x68 forwards through the same offset, with argument and
return types still unresolved. The declaration of 0xb3cba0 in
`unk/render.h` follows the device implementation. The data source, host,
renderer and layout code use shared declarations across files.

A standalone native check exercised selected source snippets for clamping,
alignment, channel order, sorting, list constants and untouched padding.
It did not execute original game code or establish behavioural equivalence.

## Scrolling control in TU 387

The constructor at 0x3350c0 installs the 24-slot table at 0x14ad620.
Only the menucontrol.h accessors provide a file path. The source remains
in `src/unsorted/tu_0387.cpp`. Fields +0x188 and +0x18c retain the previous
selection and scroll offset. The draw method measures intervening rows,
centres the current row, fills space above and below, then applies two
independent edge fades over 40 pixels. It clears the clip enable flag on exit
from the list path. The bit 0x40000000 enables the icon and text layout.

Both builders use the TU 376 layout view of the shared TU 388 cache.
The capacity of the temporary row array is inferred from stack spacing.
The extra 28 bytes following the common draw context, the purpose of the
constructor flag at +0x184 and the caller of 0x336a60 remain unresolved.
The base update at 0x33cf80 is implemented in TU 388.
All 17 functions compile. Three short virtual methods match exactly.
The remaining comparisons report three MATCH* and eleven MISMATCH.
