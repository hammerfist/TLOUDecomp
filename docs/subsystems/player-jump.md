# Player jump state and selection (TU 572)

The assertion in KickProbes at 0x59ff15 identifies `player-jump.cpp`.
Registration at 0x5a174b identifies the Player Jump state. The state record is
at 0x15f7c18 and its virtual address point is 0x14c3a50. The 0x20-byte state
keeps two flags at +0x18 and +0x19. The update switch at 0x5a12c9 has seven
entries. Case 3 refreshes the player's edge and bound frame on both sides
of the controller update. Only the first refresh notifies the edge controller.

The factory at 0x59e3f0 allocates 0x18c0 bytes. The controller embeds 11
groups of 32 jump pointers at +0x640, parallel keys at +0x1140, counts at
+0x16c0 and a second registry at +0x16f0. Insertion follows existing equal keys.
Selection visits enabled candidates in descending order and stops below a
requested minimum key. Probe dispatch caches the count before virtual calls.
The jump motion clock uses 300 ticks per second. The position sample at
0x59dd60 clamps only vertical motion when the duration has elapsed.

The type names, group meanings and external call prototypes are provisional.
The existing declaration of 0x4a5c90 discards its result. The jump caller
tests AL at 0x5a0f48, so the jump header provides a typed alias for the
same symbol. Vector arguments are passed by hidden reference and non-static
members receive an implicit receiver. Factory typedefs denote function pointers.
Some controller and filter vtables remain external symbols.

Both compilers mapped 131 functions. Local tests exercised the insertion
order of all 352 group slots and sampled motion at 601 time points with a
synthetic clock. These checks do not establish original runtime equivalence.
