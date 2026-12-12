# Menu helpers in TU 386

The unit has no known original source path. The callers in control-clip.cpp
and the dependencies on the TU 382 menu renderer identify the subsystem.

* 0x32c590 clamps unsigned components to 999 and 9 before packing in base
  1000. The inverse at 0x32c5c0 accepts any unsigned input. It has no known
  direct callers.
* 0x32c5e0 returns a nontrivial Unk_MenuSize through the caller's storage.
  A texture replaces the current selection only when both dimensions grow.
  Each nonzero dimension below 32 triggers proportional scaling in X then Y order.
* 0x334980 submits twelve indexed quads. The bit mask selects individual
  corners to reflect about x = 12. The variant at 0x334ce0 adds two quads.
  Vertex fields at +0x14 and +0x30 remain unwritten in these helpers.
  The original point and index arrays are external data dependencies.
* 0x334ef0 uses a negative half-width twice to inset the border and fill.
  The precise meaning of the border parameter at +0x24 remains unknown.

The 54-entry table at 0x10cc130 selects layout sizes in 0x32c7a0.
Text flags, measured overflow, the optional texture and clip rectangle are
retained for 0x32d100. Its drawing paths use two tables at 0x10cc2e0 and
0x10cc300, plus separate branches for text and indexed atlas images.
Atlas coordinates, animation and network dependencies are provisional.
Only the unpacker matched the original bytes. Compilation does not establish
runtime equivalence.
