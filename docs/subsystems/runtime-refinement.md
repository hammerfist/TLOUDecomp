# Cross-subsystem behavior checks

This pass compares the reconstructed source with reference functions in isolation.
The test harness supplies deterministic inputs and call results. It observes
returns, call arguments, memory writes and termination. A full pass describes
the paths and inputs measured in that run. It does not establish that the game
can start or that the platform runtime has been rebuilt.

## Shared-header changes

The following provisional headers live under `src/include/unk`. The changes
preserve existing object offsets. Both compiler builds must be regenerated to
pick up the declarations in every translation unit.

| Header | Change and reason |
| --- | --- |
| `audio-14.h`, `game-tasks.h` | Propagate the float result from the tension wrapper through XMM0. Keep the adjacent state byte as a byte. |
| `audio-729.h` | Match the signed argument and full integer result seen at the two callers of `sub_0d11020`. |
| `bound-frame.h` | Align the parent locator at +0x20. Making the preceding gap implicit prevents member assignment from overwriting unrelated bytes. |
| `camera.h` | Retain the observed +0x308 teardown store in the optimized build. |
| `draw-stats.h`, `render.h` | Copy the statistics byte directly. Preserve the cached context word at +0xe8fc. Pass the raw package flag through the job record to both material builders. The two job bodies load the entire byte, including when a synthetic input is outside the usual 0 or 1 range. Match the bool results from two device functions and check HUD layout sizes. |
| `game-frame-state.h` | Clear the receiver pointer and ID separately. Retain the byte values of the two flags. |
| `game-net-events-418.h` | Use the low-byte result of `sub_07e6480`. |
| `game-object.h` | Correct return types on the game object and character slots. Slots +0x238, +0x248, +0x2a0, +0x3c0, +0x710, +0x770 and +0x778 are side effects only. Slot +0x650 carries a pointer. Slots +0x798 and +0x898 carry bools. Initialize the particle spawner field at +0x154. |
| `gl-2440.h`, `gl-860.h`, `net-tu400.h` | Preserve nonzero byte tests for batch reset, active channels, separate settings, active slots and occupancy. |
| `nav.h` | Check the platform signature offset at +0x438 at compile time. |
| `player-nav-character.h`, `player-push-object.h` | Match the low-byte return conventions for the navigation predicate and the push controller. |
| `player-wall-shimmy.h` | Read the global pointer through its slot instead of treating the slot as inline array storage. |
| `state-script.h` | Stop requiring a reference result from the signal assignment routine. |

## Selected source checks

- The camera history copy preserves two alignment gaps. Test both history slots.
- The draw replay queue checks incoming packet size in bytes and advances the
  destination in words. Exercise both sides of the capacity test.
- The controller conversion uses the observed single-precision scale.
  Compare all 256 possible input bytes.
- The horizontal cover limits rotate about Y and the vertical limits rotate
  about X. The original forward vector also carries Y in its last lane.
- The mesh integer target and animation cache constructors leave some storage
  untouched. Tests begin with nonzero memory to expose unintended clears.

## Harness scope

The emulator checks known data aliases using instruction references and the
object's size and section. An initialized array requires a complete content
check. Constructor aliases require the correct overload and original call
targets. Empty process state methods are identified by their slots and their
single return instruction, then checked as part of the complete table.

The emulator models a small number of observed output writes and register
widths. A virtual timestamp is deterministic within a seed and records read
order. Vector checks cover operand overlap, high lanes, scalar broadcasts,
condition flags and mask selection. These additions affect the comparison
tools only. Unsupported instructions, invalid inputs, timeouts and unvisited
paths should remain visible in reports. No automatic verification promotion
is implied by these checks.
