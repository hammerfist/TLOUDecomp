# Menu host (TU 380)

The assertion in AddControlClickedHandler at 0x317ea0 identifies menuhost.cpp.
The host at g_158d680 has a page array at +0x3a0 and count at +0x850.
ID lookup at 0x310510 stops at the first null or after 150 pages.
The stack begins at +0x878, with a signed top index at +0xd28.
The popup pointer at +0x858 moves to +0x860 on dismissal (0x3095f0).

Control-click handlers and page event handlers use 24-byte records with
an ID, callback pointer and user pointer. Their counts sit at +0x1660 and
+0x2268. The popup functions reuse the last matching handler. When adding
a handler after a capacity assertion, the popup path continues unconditionally.
AddControlClickedHandler rechecks the count after the trap.

The virtual defaults at 0x31a350 through 0x31a6c0 occur in the data source
table starting at 0x14a8030. Empty methods are single-return functions in
the original. Unused arguments, zero-result types and hidden result objects
remain provisional. The new level.h declaration exposes the existing
game-loading.cpp movie request at 0x791110 to PlayMovie.

CreateControlsFromDc (0x3089b0) builds controls from the page definition.
HandleControlClicked (0x309a00) dispatches 107 non-default IDs, including
redirection through the definition at +0x58 and registered callbacks.
RunState (0x310b00) dispatches 15 states. Events 0, 1, 2 and 3 correspond
to entry, update, draw and exit. Transition drawing and notification queue
processing are included in this unit.

The clock restore wrappers at 0x8092b0 and 0x80b170 forward a Boolean
result. The stores at 0xc335 and 0xc364 install the table at 0x14d65c8
plus 16. Slot +0x38 resolves to 0x6cfb80, which returns false at
0x6d0238 and 0x6d03a1 and true at 0x6d036e.

All 147 functions have source mappings. Object comparisons and compilation
do not establish runtime equivalence. Field names and inferred types remain
provisional.
