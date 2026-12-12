# Menu data sources

TU 383 covers 377 functions from 0x31e110 through 0x3266e4.
The assert at 0x31ea43 supplies the path and the name UpdateFade.
The two menu1 passes compiled all 377 functions. The original database
names for SetValueData and OnValueChanged were retained. The final build
reported 142 MATCH, 64 MATCH* and 171 MISMATCH. The latter two groups
have no confirmed byte match.

## Layout and dispatch

Adjacent address points 0x14a81e8 and 0x14a83a0 establish a stride of 0x1b8.
The +0x10 and +0x18 destructor pairs contain an immediate return and an
operator delete tail call. The virtual range checks at 0x31e3c0 and 0x31e3f0
use signed limits from +0x48 and +0x50. Slot +0x70 returns an image descriptor
through a hidden output pointer, leaving bytes 4 through 7 untouched.
Concrete derived class names and unused arguments remain unresolved.

The static formatters at 0x31e190 and 0x31e250 write distinct 1024-byte buffers.
The list at 0x1590a78 has a group index, an item index, 64 pointers and a
count at +0x208. The setter clamps the stored index but tests the requested
index when choosing the id written to 0x1518510. The refresh at 0x324880
considers the first 64 rows. The count helper at 0x324aa0 considers all rows.

## Cross-TU dependencies

The stat reader at 0x4f4990 returns a success byte at 0x4f49c9.
The branch at 0x320ccc checks it. The game-player.h return type was corrected
to bool, and all 70 affected translation units compiled. Other shared header
changes add declarations for menu, chapter, save, audio, rendering, network,
loading and libc calls. game-chapters.h mirrors the task.cpp local definitions
until the owning TU can consolidate them. TU 27's two-register result at
0x33f90 and the menu class layouts are provisional. External callbacks and
gameplay state have not been tested end to end.

## Chapter and option menus (TU 383)

The chapter scans at 0x321350 and 0x321c00 share a 24-byte row layout.
Their 28-byte area definitions hold the first chapter and four collection
targets. The area count and last chapter index have different clamping
rules. The visibility switch at 0x323890 reduces the signed chapter values
at group offset +0x14 and the stop chapter to their minimum. Case 26
preserves the prior visibility flag on the false path.

The menu at 0x322320 advances the display ordinal before filtering rows.
A value change at 0x323160 resolves the previous preview process from the
third integer register and looks up the replacement from the second.
The explicit assert remains live if the previous handle is invalid.
The second pass added declarations to game-chapters.h, menu-data.h,
menu-host.h, game-net.h, sce-net.h, save.h and level.h. The task collection
layout mirrors TU 850. The network manager types remain opaque.

## Team scoreboard and leaderboard (TU 385)

The factory at 0x3187d0 allocates 0x120 and 0x28 bytes for the two sources.
The first has twelve 20-byte rows starting at +0x18. Row kinds 0, 2 and 1
represent a team header, player and total respectively. The alternate path
at 0x32aa8b divides eight player slots among teams before adding those rows.
The second source displays a header and ten entries per page. Its two parallel
record arrays have 128-byte and 64-byte strides. A page delta is consumed
before refreshing the board. The descriptor at slot +0x110 preserves the
unwritten word at +4, just as slot +0x70 does.

These roles are inferred. Class names, column key names and the original
file path remain unknown. The menu8 pass added declarations in menu-data.h
and game-net.h. The network callbacks and game state have not been tested
in a running game.
