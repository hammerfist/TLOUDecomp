# Multiplayer menu preview (TU 389)

The original file path is unknown. The menu role is inferred from host access, camera requests, and the animation overlay selected at 0x3732ef. The singleton at 0x15965c0 is initialized at 0x373d40 and reset at 0x3729b0.

At 0x370eb0 the preview selects up to three other trackers with matching +0x214 values and copies 40 bytes per slot. The option at +0xcc instead selects custom records. The slots at +0x1588 have separate presence flags at +0x1580. A process handle at +0x14c0 drives the loading cloth, with animation phase updated at 0x3733dd. The camera follows the locator at +0x14e0. The four targets beginning at +0x1478 are smoothed independently, with angular wrap for the last component.

The menu state machine at 0x373210 reaches external player, camera, animation and process interfaces. Calls at 0x371430 use the existing item display interfaces. The two separate forwards at 0x370df0 and 0x371380 are outside this reconstruction. The original prototypes of the two single-return entries are unresolved. Compilation and assembly review do not establish runtime equivalence.
