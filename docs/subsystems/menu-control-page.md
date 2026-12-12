# Menu control pages

TU 374 covers 47 functions at 0x2f6050 through 0x2fcc1e. The file path comes from the AddControl assertion at 0x2f6328. The class declaration in `unk/menu-page.h` uses the address of the vtable header at 0x14a7e40. Its address point at +0x10 has 22 slots. The original derived class name remains unknown.

## Focus and storage

* AddControl starts a page's slice of a shared pool on the first insertion. The pointer array at 0x158c220 has 0x1120 bytes. The counter at 0x158d340 advances for every insertion. No bounds check appears in the insertion path.
* The derived control count at +0xac reuses base class tail padding. The child pointer array is at +0xb0. The destructor deletes each non-null child through slot +0x28 and clears the array. Only 0x2fcb30 resets the shared counter here.
* An active page scans child byte +8 for focus. An inactive one uses the signed index at +0xd8. See 0x2f6c20. The navigation loop at 0x2f65e0 uses the signed short at control settings +0x60. Horizontal movement prioritizes distance from the desired column, then the absolute difference in y. Vertical movement wraps and can select a control from another column if virtual slot +0x18 permits it.

## Layout and drawing

* 0x2f7390 assigns temporary rectangles through Control +0xa0. The capacity assertion follows this assignment loop in the image. Three records of stride 0x108 are passed by the host. A negative column flushes the current group, places a spanning control and advances all three origins. The two helpers at 0x2f6fc0 and 0x2f7100 compute offsets and distribute excess vertical space.
* The context prefix is the existing Unk_MenuDrawCtx. The page paths also copy a rectangle at +0x30 and twelve bytes at +0x40. Only the low byte of +0x44 is set by some callers. Field grouping and column capacities are inferred from copies and strides.
* DrawControls draws the selected control last except for page ID 0x84c708cf. The transition at 0x2fbd30 draws the two pages with a separator. A null window queues marker 0x3045. The three arguments prepared at 0x2fc9a5 are preserved in TU 384's single-return hook, whose original parameter types remain unknown.

## Verification

The default build maps all 47 functions, with 5 MATCH, 1 MATCH* and 41 MISMATCH. The Clang 3.8.1 comparison reports 17 MATCH, 9 MATCH* and 21 MISMATCH. Static ABI checks found no contradictions. Both destructor markers refer to one C++ destructor and have explicit symbol mappings. The checker warns about the first consecutive marker. No gameplay or rendering equivalence has been demonstrated. The original ownership of unnamed globals, unused hook parameters and meanings of several masks remain unresolved.

Shared declarations were added to menu-host.h, game-net.h and render.h for menu rendering, network player data and the colour amount setter. The page code relies on external renderer, data-source, host, localization, level and network interfaces. No new database names were assigned.
