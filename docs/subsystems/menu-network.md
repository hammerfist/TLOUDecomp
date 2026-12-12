# Network menu (TU 435)

The assertion sites in SetBanPopup (0x409e30), GetFriendIconTexture
(0x40e450), GetFriendIconImage (0x40e580), GetValidNetTip (0x40e940)
and GetMenuInfo_PsnStoreUpgrade (0x4107f0) identify net-menu.cpp. The
reconstruction keeps these five names. Other original names are unknown.

## Dispatch and results

The constructor helper at 0x409f90 clears 0xa0 bytes, writes arguments
at +0x98, +0x9c and +0xa0, and finds the handler in g_151f840. Each
24-byte table entry holds a key, callback and label. A null callback
ends the search. The event stores the matching entry at +0x90 and
copies its label to +0x50. The dispatcher at 0x40a020 permits keys
22, 60 and 87 and label 0x419b3108 outside network games.

Observed event numbers and common uses follow. Individual handlers may
set several outputs or fall through into another case.

| Event | Observed use |
| --- | --- |
| 1, 2 | Text pointer at +0x48, often from a localized key |
| 4 | Image parameters at +0x10 |
| 5, 6, 10 | Read selection, get last index, write selection via +8 |
| 11 | Integer result at +0x40 selected by the key at +0x54 |
| 21 | Packed color at +0x44 |
| 23 | Activate using the selection at +0x64 |

SetBanPopup combines the localized report reason and formatted time in
g_15dda00. The callback at 0x410f60 returns this text for event 1.
The rules title and description at 0x410d30 and 0x410fe0 share a
selection timestamp and use delays of 150 and 240 ticks respectively.

## Tips and icons

GetValidNetTip looks up 0x7f306129, shuffles 16-bit ordering fields
once when both leading entries have zero order, and filters by player
progress and game type. The frame helper at 0x40e750 uses a 300 Hz
clock. It advances the saved indices only after the next icon resolves.
The returned frame still comes from the tip selected on entry.

GetFriendIconTexture sets the pending flag for a cache miss. Its
fallback at 0x40e517 does a texture lookup but returns null even when
the lookup succeeds. This follows the cleared RBX at 0x40e560.

All 78 functions compiled and mapped to object symbols. These results
do not establish runtime equivalence. Event names, field meanings,
external signatures and partial record layouts are inferred. Checks
were offline. No network service or store was contacted.
