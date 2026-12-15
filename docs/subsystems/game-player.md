# game: player, weapons and interactables

Findings for `t1ps4/src/game/player/`, `weapon/`, `interactable/` and `vehicle/` (TUs 350-370, 456-604, 635-690).
Shared declarations: `src/include/unk/game-player.h`, `game-weapon.h`, `game-interactable.h`, `game-vehicle.h`.
One section per reconstructing agent, appended in order of completion. Evidence tags: [V] read from the machine code
(address given), [N] name from image text, [I] inferred.

## play-6: openable.cpp, tu_0351.cpp, tu_0352.cpp, tu_0353.cpp

**OpenableObject** (TU 354, record 0x158b648, vtable 0x14a0930, 0x420 bytes) [V]. +0x410 interact control, +0x418
flags: 0x1 locked [I], 0x2 open; saved per spawner (vf_200 / vf_1f8). The animations come from the spawner's cinematic
action pack (property 0x7dbc3381, login data of type 0xac710202); `vf_40` of the pack is the pack of the other side.
Definition fields: +0x18 character animation, +0x1c object animation, +0x20 already-open animation [I roles].
`vf_698(bool)` returns whether it jumped to the open / closed pose; Active toggles once, then Closed, Opening (until
the animation ends) and Open.

**Unk_OpenableRegion** (0x60 bytes) [V]: centre and radius, mirror point, object position, z axis, cosine of the
limit angle, height limit, two-sided flag (interact definition type 6).

**Interact control** (vtable 0x14a0818): own behaviour only in state Closed (0x5c79b406), else the base's.

**DebrisObject** (TU 352, vtable 0x149fa70), **BreakableWindow** (TU 353, vtable 0x14a0188): layouts in
`game-interactable.h`. TU 351 is the Havok start-up thunk 0x2bb8e0.

Open points:

* Not reconstructed: ItemPickup 0x2c0ea0, 0x2c1090, 0x2c11b0 (TU 355); all 37 functions of TU 358. 0x2bc1a0 (TU 352)
  is an empty library inline emitted there.
* Proposal: `NdInteractControl` slots +0x10 (third argument is a pointer to {float phase, U32 animation id}, not bool),
  +0x70 (object, who, BoundFrame*), +0x88 (object, who) and +0x90 (object) lack their arguments. Until corrected,
  OnInteract, GetApReference, GetAnimationId and EndInteraction are plain members, not overrides.
* Proposal: `Unk_InteractDef` +0x28 is a float (height limit), now `pad_28`.
* Proposal: `ndphys.h` describes 0xe24c70 / 0xe24cf0 misleadingly (rotate a vector by a quaternion / its inverse);
  nd-attachable-object.cpp's local `void sub_08e41b0()` returns float.

## play-7: player-base.cpp, tu_0467.cpp, tu_0469.cpp, tu_0470.cpp

Declarations are in the play-7 blocks of `unk/game-player.h` (PlayerBase, Unk_476f30Ex, Unk_14b7a18); single callees
in game-ai.h, game-net.h, game-object.h, render.h, anim-layer.h, ndlib-util.h, search-map.h and game-weapon.h.
Everything was checked by reading only; nothing was run natively.

* TU 465: class PlayerBase, the base of Player and NetCharacter. Its deleting destructor compiles to a trap because
  the class is abstract for the current compiler.
* TU 467: two accessors of the animation control. TU 469: Unk_476f30, a bound frame following a fixed frame or a
  target spot (+0xd0) of the process +0x100, updated once per frame, with a velocity at +0xc0.
* TU 470: Unk_14b7a18 (vtable 0x14b7a18, 7 slots, 0x340 bytes), used by player-push-object.cpp: a move stick at
  +0x10 (vtable 0x14b7a60), the facing direction +0x320 and the turn angle +0x330.

Open points:

* TU 466 (0x46f190..0x471a06, 24 functions) is not reconstructed. From the registration strings it is the state
  'Player' / 'LedgeDrop' (record g_15dff38, 0x30 bytes, vtable 0x14b72f8) with its move action controller (0x130
  bytes, vtable 0x14b7280, float +0x128). Read so far, roles inferred: 0x46f3b0 finds the edge to drop from,
  0x46f710 / 0x46fb20 start the drop, 0x46ffa0 / 0x470e50 pick the edge with the lowest cost out of at most 512,
  0x470170 / 0x471040 compute that cost, 0x470a20 measures the drop height.
* Proposals for game-object.h: `NdGameObject::vf_268`, `vf_4b8` and `vf_7f8` return pointers, `Character::vf_6c0`
  returns bool, `vf_500` is void.
* Proposals: rebase NetCharacter on PlayerBase; move Unk_14bd870 (player-move-stick.cpp) to `unk/game-player.h`, since
  tu_0470.cpp needs a file-local view of it; merge Unk_476f30Ex into Unk_476f30; tu_0395.cpp declares sub_0380350
  locally with one argument where the function takes three.

## play-10: commonactions.cpp, tu_0475.cpp, tu_0479.cpp

**Common move actions** (TU 480) [V]. `Unk_CommonAction` (vtable 0x14b9270, 0x48 bytes) owns a move component
(+0x30), a finish condition (+0x38) and an update component (+0x40), any of them NULL; move components move the player
on the ground, by the animation delta or through the collision object. Classes in `game-player.h`, section play-10.

The shimmy action in `unk/player-wall-shimmy.h` uses address point 0x14b5bd0 [V].
Its +0x18 and +0x38 slots reuse the common action methods. Its +0x10 and +0x28 slots
point to 0x458320 and 0x458430. The climb action tables at 0x14bf078 and 0x14bf128
use 0x572160 and 0x572d20 for +0x28 and +0x38. Explicit overrides keep those
implementations separate from the empty slots at 0x14baee8.

**Player::Taunt** (TU 475) [N state registration]: state vtable 0x14b8698, record g_15e1848; the controller is
`Unk_14b8740` at player +0x1168.

**Edge searches** (TU 479) [V]: g_15f5110 +0x110 selects how an edge's direction and rotation are derived (0 wall
normal, 1 sub_06eba50 / sub_06ebae0, 2 "spider mode" [N GetGrabQuaternionSpiderMode]). 0x495300 keeps a grab point 0.1
from the ends of a chain of linked edges; 0x496b10 and 0x496e60 pick an edge from a hit list and place a frame on it.

Open points:

* Not reconstructed: TU 474 (68 open functions; states GunMove, GunMoveCarry, GunMoveGrappleNpc, BowMove: records
  0x15e17c0, 0x15e17e0, 0x15e1800, 0x15e1820, vtables 0x14b8228, 0x14b8340, 0x14b8458, 0x14b8570, registered in
  0x489e90); TU 477 0x48fb30, 0x4909c0; TU 478 0x492d20, 0x4938d0, 0x493f10, 0x494120, 0x494130, 0x4942b0, 0x4942c0,
  0x4943a0.
* TU 478 notes [V]: 0x4938d0 switches on request +0x3c (move component: 1 Unk_14b9058 with an apReference, else
  Unk_14b92e0; 2 Unk_14b9098; 3 vtable 0x14b8b30; else Unk_14b9018) and on +0x48 (stance calls on player +0x1088);
  0x492d20 switches on request +0x34 (exit mode; 3 looks for an edge with sub_0496650). `SsAnimate::vf_70` is void in
  the original (0x493f10 is a bare `ret`, both callers ignore the result), declared bool.
* Proposal: the partial views Unk_14b9260, Unk_14b93d0, Unk_14b9008, Unk_14b8d98, Unk_14b8cd8 in `gamelib-player.h`
  duplicate the full classes in `game-player.h`; merge them.
* Proposal: `Unk_MoveAction` has a further slot +0x58 (0x442350) and an inline empty destructor.
* Proposal: `Unk_14ba1a0::sub_04b25e0` takes a `const Unk_Vec4*`, not a bool; the edge argument of sub_0496b10 is an
  `Unk_FeatureEdgeHit*` (+0x20 is written); the last two parameters of the 0x6fa6c0 constructor are bytes, not bool
  (0x4938d0 passes 2).

## play-3: projectile-base.cpp, projectile-bullet-instant.cpp, multi-projectile-bullet-instant.cpp, tu_0683.cpp

TUs 681 (36 functions), 665 (14), 671 (13), 683 (9), all reconstructed by reading; none was run natively.

**ProjectileBase** (0x2b0 bytes, vtable 0x14d3690) [V]. Pure slots +0x180 (per update, false: done) and +0x188 (end of
state Active); +0x190 is CollideProjectile [N]: kind 1 / 2 surface without a process (surface bit 0x4000), 3 process,
5 player, 6 character; kinds 0 and 4 have no caller in these TUs. State record 0x16101e0. The impact either queues a
ray against the render meshes (callback 0x6b8390 spawns decal and effects) or calls 0x6b6ec0 (sound, effect, explosion)
at once. 0x6b9f80 computes the damage of a hit, 0x6b97f0 posts 0xf018cf8c to characters near the path.

**ProjectileBulletInstant** (TU 665, 0x4e0 bytes, vtable 0x14cd8d0) [V]: ray job at +0x400, copy of the 0x90-byte spawn
data at +0x370. The owner's spawn flag 0x8000 takes the hits of the delay compensation instead of a ray. A character
halves the remaining damage share; the bullet stops below 0.3 or at a character unless spawn flag 0x2000 is set.

**MultiProjectileBulletInstant** (TU 671, 0x480 bytes, vtable 0x14cfb88) [V]: one ray per pellet, hits collected by
process (25 targets, 24 points each), one attack per process. Original bugs kept and marked in the source: the shooter
is not tested in 0x69de60; the chosen target (spawn flag 4) has no room after 25 others and no hit count.

**FireExtinguisher** (TU 683, 0x420 bytes, vtable 0x14d3f58) [V]: bursts once on an attack with damage.

Open points:

* Unresolved: joint SIDs 0xe2b046b4, 0x3c9e3b58, 0xcde4b742; state SID 0x5ec9a3e7; slot +0x470 of the process hit;
  bit 5 of byte +0x46 of the ray job. 0x6886f0, 0x6b97e0 and 0x69f3e0 have no known caller.
* Proposals: merge `Unk_TracerSpawn` / `Unk_TracerSettings` (tracer.cpp) with `Unk_BulletSpawn` /
  `Unk_BulletSettingsExt`, the latter with `Unk_BulletSettings`, and `Unk_BulletAttack` with `Unk_NetAttack`; move the
  mesh-ray hit of projectile-base.cpp to `render.h`. `sub_06b6d70` leaves an `Unk_ParticleRef` in rax:edx but is
  declared void. `NdSimpleObject::field_40c` belongs to the subclasses.

## play-9: player-targeting.cpp, player-fire.cpp, grenade-magnet.cpp, tu_0497.cpp, tu_0498.cpp

* **`Unk_TargetManager`** (0x43a0 bytes, two at `g_15e1f70`, one per screen) [V]. The original class name is
  unknown; a message calls it "User target manager". It holds up to 0x80 records of 0x90 bytes
  (`Unk_TargetRecord`), a wait counter per record, up to 0x800 ray targets and the ray-cast job at +0x50.
  `+0x130` points to a filter object (vtable `0x14ba2d8`, 3 slots; slot +0x10: no record, or state 0).
* Frame order [V]: `0x4b58f0` adds and removes records (`0x4b50e0`) and fires one ray per valid spot;
  `0x4b44b0` reads the hits. A record is handled when its wait counter is 0 or less; `0x4b4f40` brings a fifth of
  the records forward. Record flags: 1 on screen, 2 valid, 4 has a position, 8 no visible spot, 0x10 only blocked rays.
* `0x4b8170` examines the target under the reticle; `0x4b8d20` passes the flags at +0x4350 to the HUD.
* Aiming profile [V]: `0x4b3b10` picks a script list by `g_15198f8.sub_00727f0()` (values 0 to 5, difficulty [I])
  and by network game; the entry is copied to a 0x168-byte buffer per player.
* Original bugs kept: `0x4b7320` leaves z out of the dot product; `0x4b7c90` keeps the first call's maximum
  distance in a static; `0x4b92d0` reads its target without a NULL test; `0x4b6f10` passes 32-bit counts to `%lld`.
* Open: why `0x4b5ee0` adds the result of `0x7fb320` to the target position; most fields of `Unk_AimProfile`.
* Proposals: `sub_00a3fb0` returns bool but is declared void in `game-ai.h`; delete the second overload of
  `sub_04b4140` in `game-player.h`; move the layout of `Unk_AimSettings` to a shared header.

## play-4: projectile-process.cpp, projectile-throwable.cpp

Declarations: the play-4 section of `unk/game-weapon.h`; callees in the play-4 blocks of ndphys.h, game-net.h,
game-object.h, sce-net.h and state-script.h. All 53 + 20 functions were run natively side by side with the original
code on random inputs (callees replaced by logging stubs; calls, arguments and memory compared).

* **ProjectileProcess** (TU 661, record 0x160e510, vtable 0x14cc248, 0xd00 bytes): flies on a closed parabola until
  the first collision, then integrates per update. One sphere job with three probes, read one update after it was
  started: the sphere itself, a 0.4 sphere for stick-to targets (slot +0x6a8), a mask-4 crossing [I: water]. State
  NetMove follows the snapshot history at +0x730. At most 48 limited projectiles live; a new one kills the oldest.
* **ProjectileThrowable** (TU 682, record 0x1610218, vtable 0x14d3880, 0xde0 bytes): steers at a target (+0xd40) by
  recomputing the launch velocity; vf_670 is the impact (attack, explosion, break, or hand-over to the physics body),
  sub_06bac70 follows the body with a rigid-body tracker, vf_6c0 explodes. At rest it becomes a 'WeaponPickup'.
* The image is patched at 0x6bc859: a call to 0xc21bd0 (stub over the start of another function) replaces two
  instructions. As shipped, +0x40 of the attack point gets the body's handle id, not its Havok body.

Open points:

* TU 676 (`projectile-grenade.cpp`, 65 functions) is not started. Known from the tables: ProjectileGrenade (record
  0x160fb70, vtable 0x14d0d50, 0xfc0 bytes), AttachedGrenade (0x160fc20, 0x14d1450, 0xfe0) and NetGrenade (0x160fcd0,
  0x14d1b50, 0x1580); their Active states have the vtables 0x14d2250, 0x14d2298, 0x14d22e0.
* Unresolved: the class of `*g_156a488` (slot +0x50 is called), the base of the debug object 0x14cc9a0 (TU 53), the
  spawn data type of WeaponPickup (local overlay), the bytes at spawn +0x178.
* Proposals: `sub_09373f0` layers are 64 bits wide; `Unk_NetSimpleSnapshot::vf_20` has a second argument;
  `Unk_NetWeaponDef` needs a U32 at +0x10 and `Unk_Havok` a vector at +0x5c0; merge Unk_BulletSettings with
  Unk_BulletSettingsExt and Unk_NetAttack with Unk_BulletAttack.

## play-2: src/t1ps4/game/weapon/processweapon.cpp

TU 662 (77 functions). Reconstructed by reading: the first 28, 0x67b840 .. 0x6800c0; none was run natively. Open:
0x680620 .. 0x685bb0 (49 functions: continuous fire, fire sound, noise, ammo and reload, `ProjectileEmission`, drop
tables, the states' other functions, type registration).

**ProcessWeapon** (0x9c0 bytes, vtable 0x14cc9e8, 244 slots, parent ProcessWeaponBase) [V]. Its first members lie in the
tail of the parent: rounds in the clip at +0x75c. Other members: muzzle frame +0x810, `m_magazineJoint` +0x870 [N],
`m_pFlameBalls` +0x8b0 [N], flags +0x8e0, pending shot +0x8f0 (0xa0 bytes), special ammo +0x9b0. New slots +0x768 ..
+0x798; +0x788 is `ProjectileEmission` [N].

**A shot** [V calls; roles I]: slot +0x6d0 stores it, vf_350 (0x67fa90) emits it after the animation with 0x6800c0:
effects, light and sound (0x67e130), then slot +0x788. Fired by the camera (flag 1), it starts 0.3 behind the point
of the camera's line next to the muzzle.

**Flame weapons**: `Unk_FlameBalls` (0x260 bytes) sweeps spheres along the flame and casts rays to what they touched;
0x67bc30 turns the rays of the previous update into attack events (network games: at most one round per 0.1 s).

Open points:

* ProcessWeaponBase's slots +0x6a8, +0x6c8 .. +0x6f0 and +0x708 .. +0x720 need the types listed in the play-2 block of
  `unk/game-weapon.h`. Until then ProcessWeapon does not override them there, and two calls go through the raw slot.
* 0x67cac0 has no callers. 0x7d5330 returns the linear velocity of the body (declaration corrected by render-1).
* Proposals: merge `Unk_FaArtDef` / `Unk_WeaponDef78`, `Unk_FaGameplayDef` / `Unk_WeaponFirearmInfo`,
  `Unk_ProjectileDef` / `Unk_BulletSettings`, and the attack views `Unk_BlastAttack` / `Unk_BulletAttack`.

## play-8: player-inventory.cpp

TU 464 (0x459950..0x4678d5, 161 functions); 129 are reconstructed. They were compared with the disassembly by reading
only; none was run natively.

**Objects**
- `Unk_14b6400` (0x510 bytes, 77 vtable slots, vtable 0x14b6400): the move action controller at player +0x11c0, created by
  `sub_0459a50`. Item store +0x208 (TU 92), selection +0x3e0, known-recipe mask +0x42c, 32 upgrade levels +0x43c
  (-1 = not owned), state +0x45c (6 = closed), ap-reference frame +0x480, workbench flag +0x4f1 [V]. The slot roles in the
  class declaration are [I].
- `ProcessInventoryBackPack` (0x440 bytes, vtable 0x14b5cd8, parent `NdSimpleObject`) [N], states `Active` and `Net` [N].
  It keeps the player's handle at +0x410; `Active` follows the player's attach point 0x4f62cd9d after event 0x46c1d53e [V].
- Upgrade table: script pointer `g_15dfc00`, records of 0x28 bytes, levels of 0xc bytes (value, cost, tier) [V]. Kind 0 is
  paid with item 0xeb88bb5e, kind 1 with item 0xdcfb0bb2, other kinds cannot be bought [V].

**Menu pages** (`sub_045b020` lists them, `sub_0462d80` dispatches; roles [I])

| Page id | Handler | Role |
|---|---|---|
| 0x730d98ff | 0x462f50 | craft |
| 0xdcfb0bb2 | 0x463510 | upgrades |
| 0xf5c07c3a | 0x4638d0 | collectibles and their viewer |
| 0xeab3b071 | 0x464f90 | workbench |
| 0xae4531e0 | 0x464e40 | network store |

**Open points**
- Not reconstructed (32): 0x45c590 (open), 0x45d850 (update), 0x45f140, 0x45fa40, 0x45fa80 (close), 0x461aa0 (HUD state),
  0x466250, the close action 0x4663e0..0x466870, 0x4669f0, 0x466b50 (craft), the Player states `Inventory` /
  `InventoryFail` 0x466f10..0x4672b0 and 0x467490..0x4675b0, 0x467410, and the static initialiser 0x4675e0. Until the last
  one exists nothing registers the types, the states and the observer `g_15dfc18`, and `g_15dfc00` / `g_15dfc18` are only
  declared.
- Original quirk kept: `sub_0459bc0` requests the state for the weapon mode but returns false [V 0x459f1c].

**Proposals**
- `Unk_14b7fe0` (commonactions.cpp): the third constructor argument, stored at +0x81, is a byte mode, not a bool: this TU
  passes 2 [V 0x4630d0].
- The base-class slot +0x480 (`vf_480`) is declared as returning U32, but the override 0x45bcc0 sets only al (bool) [V].
- npc-interactable.cpp declares `sub_045a0d0` locally; it can use the shared declaration.

## play-1: process-weapon-base.cpp

**ProcessWeaponBase** (TU 684, record 0x16103b0, vtable 0x14d45e8, 237 slots, 0x760 bytes) [V]. Layout, data records
and prototypes: `game-weapon.h`, section play-1. Main fields: weapon id +0x6e4, upgrade levels +0x700 (11 signed
bytes, extra clip at +0xc), continuous effect +0x718, joint modifiers +0x728, pending animation +0x740 / frame +0x744,
flags +0x748, interact control +0x750.

**Lookups by weapon id** [V]: definition table (script pointer 0x61d589d9), gameplay map (0xb4ca46a6; network
0x50cf921f or 0x8921b9b7), upgrades (DC 0x1ff2f208; network 0xdd82985a). Nearly every getter is: upgrade record of one
type, else gameplay / definition record, else a constant. A level above the defined count is reported and clamped.
Upgrade type names 0..9 [N]; type 10 has no name. Three animation records per definition: normal +0xa0, alternative
+0xa8 (byte 0x15f5110 +0x2fc), network +0xb0.

**States** [N]: Active, Dropped, NetDropped, BrokenBase. Dropped and BrokenBase leave the list 0x160e7d0 on exit;
BrokenBase ends the process after 60 s, or when no player is within 200 m.

**Interact control** (vtable 0x14d4db0, 0x68 bytes): slots +0x08 DetermineAvailability, +0x10 OnInteract,
+0x28 RequestInteract, +0x30 RequestNetInteract, +0x38 OnNetInteract, +0xa8 GetHudAmmoCount [N assert texts].

Original behaviour kept: BrokenBase::Enter and 0x6c3330 add the value of the first body once per body; several
animation getters use the definition without a NULL test; 0x6c6420 reads the network record in every mode.

Open points:

* Byte 0x16103a8 (debug drawing in Dropped::Update): writer not found.
* `NdAttachableObject::sub_07d5330` returns the linear velocity of the body (sret: rdi result, rsi this); the shared
  declaration had the two registers swapped and was corrected by render-1.
* Proposal: merge `Unk_WeaponDef` (game-player.h) and `Unk_NetWeaponDef` / `Unk_NetWeaponInfo` (game-net.h) with
  `Unk_WeaponDefinition` / `Unk_WeaponGameplayDef`, and turn the free `void* pWeapon` prototypes into members.

## play-5: carry-object.cpp

**CarryObject** (TU 356, record 0x158b818, vtable 0x14a1ab0, 0xde0 bytes, parent NdRigidBodyObject) [V]: bricks, bottles,
crates and the ladder / plank pair. Layout in `game-interactable.h`; the ladder / plank helpers are TU 358.

* The settings come from a DC record (spawn key 0xd56e2826, script pointer at +0x680): grab joints, offset in the hand,
  throw direction, explosion. Grab joints at +0xd28 (count) / +0xd30, interact control at +0xcc0 (vtable 0x14a19a8),
  listener base at +0x510 (vtable 0x14a1958), six sphere-cast slots from +0x720, stride 0xf0.
* Two flag words are easy to mix up: +0x518 (copied from the DC record: 0x2000 ladder, 0x4000 plank, 0x20000 line test before an
  interaction) and the bitfield +0x520 (bit 17 also makes the object a plank, bit 19 "out of reach above").
* States: Active, Carried, PhysicsMove (streams its locator in network games), NetMove (follows the remote locator),
  NpcCarry, ProbeForLean, ProbeForPlaceAcrossGap. Slot +0x38 of a state: interaction allowed.
* Availability (0x2c9570): -1 not available, 0 outside the normal reach, 1 available [I roles].
* Original defects kept: 0x2c20d0 (and so 0x2c2410, 0x2c2610, 0x2c3f80, 0x2c4b30, 0x2c9570) uses an uninitialised locator
  when the first grab joint does not exist; 0x2c9570 uses the player without a NULL test on several paths.

Open points:

* The word 0x158b810, cleared by the static initialiser, has no known reader.
* Proposals: NdRigidBodyObject is 0x510 bytes (`pad_50d` should be [3]); `g_158b818` in game-ai.h should be an
  Unk_TypeRecord; `NdInteractControl::vf_40` is (object, out, max, position); `Unk_NetSimpleSnapshot::vf_20` takes the
  object; `Unk_NetPlayerTracker::vf_18` returns bool; Unk_NpcManagerAccess2 duplicates Unk_NpcManagerAccess; the local
  `sub_02c85a0` / `sub_0411a30` declarations of carry-object-stand.cpp should use CarryObject and game-net.h;
  NdRigidBodyObject::vf_388 (0x2ca530) is an inline of the parent, defined in carry-object.cpp.

## Internal link audit, shared-header changes

- `player-main.h` forwards the two incoming draw arguments from 0x49e4ed to PlayerBase::vf_5e0 at 0x468ee0.
- `game-weapon.h` declares the two-register particle reference returned at 0x6b6d70 and used at 0x6a4c70.
- `game-player.h`, `player-push-object.h` and `player-inventory-extra.h` agree on the integer mode
  argument to 0x498530. Its low byte is stored at +0x81. The call at 0x452f4c passes 2.
