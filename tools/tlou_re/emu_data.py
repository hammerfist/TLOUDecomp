"""Named data objects used by the comparison harness only.

Each tuple gives the declared size, an original instruction referencing
the object and the offset of that access within the declaration. Bind
only exact definitions in the indicated TU. Derive the address from the
reference at run time, with an independent check against the source layout.
"""

from functools import lru_cache

# These three NPC accessors return integer arrays. Preserve the address
# and offset of every element even when the data starts with a NUL byte.
_NPC_INDICES = (0x10a3380, 52, 0x13d340, 0)
_INFECTED_ENTRIES = (0x10a2ac0, 20, 0x135cb0, 0)
_ELLIE_IDS = (0x10a31b8, 8, 0x13ae70, 0)
NUMERIC_ARRAYS = tuple(range(addr, addr + size) for addr, size, _, _ in
                       (_NPC_INDICES, _INFECTED_ENTRIES, _ELLIE_IDS))

# raw symbol -> (address, size, instruction, field offset)
REFERENCES = {
    "src/shared/gamelib/spline/catmull-rom.cpp": {
        "_ZZ11sub_0789670P14Unk_CatmullRomffE7maxStep": (0x1643890, 16, 0x7896c7, 0),
        "_ZGVZ11sub_0789670P14Unk_CatmullRomffE7maxStep": (0x16438a0, 8, 0x789681, 0),
    },
    "src/t1ps4/game/ai/behavior/behavior-avoid.cpp": {
        "_ZL9g_1577db0.0": (0x1577db0, 16, 0x12622b, 0),
    },
    "src/t1ps4/game/runtime-lights-collector.cpp": {
        "_ZL9g_15688b0.0": (0x15688b0, 16, 0x325bb, 0),
    },
    "src/shared/gamelib/camera/camera-animated.cpp": {
        "_ZN12_GLOBAL__N_19g_1635820E": (0x1635820, 2096, 0x73d4e0, 1824),
    },
    "src/shared/gamelib/save/ndsavedata.cpp": {
        "_ZL20s_pSaveDataInterface": (0x16473e8, 8, 0x80901e, 0),
    },
    "src/unsorted/tu_0173.cpp": {
        "_ZZ11sub_013d340P7Unk_NpcPjE7indices": _NPC_INDICES,
    },
    "src/unsorted/tu_0811.cpp": {
        "_ZL8kUnknown": (0x11200e2, 10, 0x7ce228, 0),
    },
    "src/unsorted/tu_0853.cpp": {
        "_ZL8kUnknown": (0x112b331, 10, 0x83a7c5, 0),
        "_ZL13kMaxRecursion": (0x112b33e, 23, 0x83a67a, 0),
    },
    "src/unsorted/tu_1379.cpp": {
        "_ZL14kUnknownString": (0x118aec2, 18, 0xbe50fc, 0),
    },
    "src/t1ps4/game/ai/characters/infected.cpp": {
        "_ZZ11sub_0135cb0P7Unk_NpcPiE7entries": _INFECTED_ENTRIES,
    },
    "src/t1ps4/game/ai/component/move-performance.cpp": {
        "_ZZN19Unk_MovePerformance11sub_01cbed0EjP16Unk_MpCachedInfoE12kMpInvalidId": (0x157dfc0, 4, 0x1cbf0f, 0),
        "_ZGVZN19Unk_MovePerformance11sub_01cbed0EjP16Unk_MpCachedInfoE12kMpInvalidId": (0x157dfc8, 8, 0x1cbeee, 0),
    },
    "src/t1ps4/game/menu/menuhost.cpp": {
        "_ZZ11sub_030f3a0iE7network": (0x158d3c0, 336, 0x30f3f7, 0),
        "_ZGVZ11sub_030f3a0iE7network": (0x158d510, 8, 0x30f3ac, 0),
        "_ZZ11sub_030f3a0iE5local": (0x158d520, 336, 0x30f4d5, 0),
        "_ZGVZ11sub_030f3a0iE5local": (0x158d670, 8, 0x30f48c, 0),
    },
    "src/t1ps4/game/interactable/carry-object-ladder-plank-utils.cpp": {
        "_ZZN11CarryObject11sub_02cd740EvE5steep": (0x158b9a0, 4, 0x2cd781, 0),
        "_ZGVZN11CarryObject11sub_02cd740EvE5steep": (0x158b9a8, 8, 0x2cd749, 0),
        "_ZZN11CarryObject11sub_02cd740EvE7shallow": (0x158b9b0, 4, 0x2cd868, 0),
        "_ZGVZN11CarryObject11sub_02cd740EvE7shallow": (0x158b9b8, 8, 0x2cd829, 0),
    },
    "src/t1ps4/game/item-drop.cpp": {
        "_ZL14s_shuffleIndex": (0x156a0b0, 4, 0x4d9c0, 0),
        "_ZL15s_shuffleValues": (0x156a0c0, 44, 0x4d9d9, 0),
    },
    "src/unsorted/tu_0014.cpp": {
        "_ZL9g_15666c8.0": (0x15666c8, 8, 0x1d13e, 0),
        "_ZL9g_15666c8.1": (0x15666d0, 4, 0x1d163, 0),
        "_ZL9g_15666d8": (0x15666d8, 1, 0x1d145, 0),
        "_ZL9g_15666d9": (0x15666d9, 1, 0x1d137, 0),
        "_ZL9g_15666da": (0x15666da, 1, 0x1d1c5, 0),
    },
    "src/unsorted/tu_0382.cpp": {
        "_ZZ11sub_031d020PvS_S_S_PK11Unk_HudQuadE5signs": (0x1590240, 32, 0x31d422, 0),
        "_ZGVZ11sub_031d020PvS_S_S_PK11Unk_HudQuadE5signs": (0x1590260, 8, 0x31d3f9, 0),
    },
    "src/unsorted/tu_0633.cpp": {
        "_ZZ11sub_0657790PvRK7LocatorE6offset": (0x1600e90, 16, 0x657901, 0),
        "_ZGVZ11sub_0657790PvRK7LocatorE6offset": (0x1600ea0, 8, 0x6578d5, 0),
    },
    "src/unsorted/tu_0386.cpp": {
        "_ZZ11sub_0334980P11Unk_032c7a0PvS1_PK12Unk_MenuSizePK9Unk_Vec4fE6points": (0x1590ca0, 80, 0x3349e5, 0),
        "_ZGVZ11sub_0334980P11Unk_032c7a0PvS1_PK12Unk_MenuSizePK9Unk_Vec4fE6points": (0x1590cf0, 8, 0x3349a9, 0),
    },
    "src/unsorted/tu_0369.cpp": {
        "_ZZN13StickRotation5vf_10EP10Unk_JoypadifE6period": (0x158beb0, 4, 0x2ef8bd, 0),
        "_ZGVZN13StickRotation5vf_10EP10Unk_JoypadifE6period": (0x158beb8, 8, 0x2ef87b, 0),
        "_ZZN13StickRotation5vf_10EP10Unk_JoypadifE8maxDelay": (0x158bec0, 4, 0x2ef8fc, 0),
        "_ZGVZN13StickRotation5vf_10EP10Unk_JoypadifE8maxDelay": (0x158bec8, 8, 0x2ef8cd, 0),
    },
    "src/shared/ndlib/render/interface/texture-mgr.cpp": {
        "_ZZ11sub_0b0aba0PK17Unk_LoadedTextureE7s_black": (0x193699c, 4, 0xb0abca, 0),
        "_ZGVZ11sub_0b0aba0PK17Unk_LoadedTextureE7s_black": (0x19369a0, 8, 0xb0aba6, 0),
        "_ZZ11sub_0b0aba0PK17Unk_LoadedTextureE6s_none": (0x19369a8, 4, 0xb0abfa, 0),
        "_ZGVZ11sub_0b0aba0PK17Unk_LoadedTextureE6s_none": (0x19369b0, 8, 0xb0abd9, 0),
        "_ZZ11sub_0b0aba0PK17Unk_LoadedTextureE10s_noneDict": (0x19369b8, 4, 0xb0ac2a, 0),
        "_ZGVZ11sub_0b0aba0PK17Unk_LoadedTextureE10s_noneDict": (0x19369c0, 8, 0xb0ac09, 0),
        "_ZZ11sub_0b0aba0PK17Unk_LoadedTextureE6s_both": (0x19369c8, 4, 0xb0ac5a, 0),
        "_ZGVZ11sub_0b0aba0PK17Unk_LoadedTextureE6s_both": (0x19369d0, 8, 0xb0ac39, 0),
        "_ZZ11sub_0b0aba0PK17Unk_LoadedTextureE10s_highOnly": (0x19369d8, 4, 0xb0ac8a, 0),
        "_ZGVZ11sub_0b0aba0PK17Unk_LoadedTextureE10s_highOnly": (0x19369e0, 8, 0xb0ac69, 0),
        "_ZZ11sub_0b0aba0PK17Unk_LoadedTextureE10s_baseOnly": (0x19369e8, 4, 0xb0acba, 0),
        "_ZGVZ11sub_0b0aba0PK17Unk_LoadedTextureE10s_baseOnly": (0x19369f0, 8, 0xb0ac99, 0),
    },
    "src/shared/ndlib/net/entitlements.cpp": {
        "g_NumDLCArchives": (0x16f7c60, 4, 0x9abc23, 0),
    },
    "src/shared/ndlib/render/interface/texture-streamer.cpp": {
        "_ZL11s_plotRings": (0x1936c80, 128, 0xb0b1b9, 16),
        "_ZL13s_plotSamples": (0x1936da0, 1920, 0xb0b11d, 0),
        "_ZL11s_readStats": (0x1936d00, 160, 0xb0b1a4, 0),
    },
    "src/shared/ndlib/io/package.cpp": {
        "_ZZN11Unk_Package8PageMaskEP14Unk_PakPageHdrE14s_subpageShift": (0x1757b60, 4, 0xa5b3b7, 0),
        "_ZGVZN11Unk_Package8PageMaskEP14Unk_PakPageHdrE14s_subpageShift": (0x1757b68, 8, 0xa5b390, 0),
    },
    "src/shared/ndlib/render/render-camera.cpp": {
        "_ZZ11sub_0aad460P16Unk_RenderCameraiPK9Unk_Vec4fffE6s_axes": (0x179e4f0, 96, 0xaad4de, 0),
        "_ZGVZ11sub_0aad460P16Unk_RenderCameraiPK9Unk_Vec4fffE6s_axes": (0x179e550, 8, 0xaad4a5, 0),
    },
    "src/shared/ndlib/render/ngen/json-mesh.cpp": {
        "_ZZN18Unk_JmStreamParser9StructEndEvE7s_error": (0x1aa0168, 256, 0xc2fd8c, 0),
        "_ZGVZN18Unk_JmStreamParser9StructEndEvE7s_error": (0x1aa0268, 8, 0xc2fd6f, 0),
    },
    "src/unsorted/tu_1052.cpp": {
        "_ZZL8commandsvE5table": (0x16fe960, 7176, 0x9ada77, 0),
        "_ZGVZL8commandsvE5table": (0x1700568, 8, 0x9ada4e, 0),
    },
    "src/shared/gamelib/gameplay/nd-game-object.cpp": {
        "_ZZN12NdGameObject6vf_298EmmE3s_b": (0x16463a0, 16, 0x7e44fc, 0),
        "_ZGVZN12NdGameObject6vf_298EmmE3s_b": (0x16463b0, 8, 0x7e44ca, 0),
        "_ZZN12NdGameObject6vf_298EmmE3s_c": (0x16463c0, 16, 0x7e4532, 0),
        "_ZGVZN12NdGameObject6vf_298EmmE3s_c": (0x16463d0, 8, 0x7e4509, 0),
    },
    "src/shared/gamelib/level/level.cpp": {
        "_ZGVZL12NextUniqueIdvE6s_init": (0x1644380, 8, 0x797a59, 0),
    },
    "src/shared/gamelib/facts/fact-manager.cpp": {
        "_ZL6s_priv": (0x1642f50, 1616, 0x77bc14, 0),
    },
    "src/shared/gamelib/gameplay/smoke-bomb-list.cpp": {
        "_ZGVZ11sub_07c4000vE6s_list": (0x1645a30, 8, 0x7c4004, 0),
        "_ZZ11sub_07c4000vE6s_list": (0x1645830, 512, 0x7c4024, 0),
    },
    "src/shared/gamelib/gameplay/human-center-of-mass.cpp": {
        "_ZL9s_16e2cd0": (0x16e2cd0, 720, 0x95e648, 0),
        "_ZL9s_16e2fa0": (0x16e2fa0, 720, 0x95e652, 0),
    },
    "src/shared/gamelib/ndphys/collision-filter.cpp": {
        "_ZZ11sub_08dbaf0mPciE5s_buf": (0x1698140, 64, 0x8dbaf5, 0),
        "_ZGVZ11sub_08dbb60jE7s_table": (0x1698240, 8, 0x8dbb66, 0),
        "_ZZ11sub_08dbb60jE7s_table": (0x1698180, 192, 0x8dbba9, 0),
    },
    "src/shared/gamelib/level/load-registry.cpp": {
        "_ZL15s_assertOnActor": (0x16442b8, 4, 0x795672, 0),
    },
    "src/shared/ndlib/debug/nd-name-table.cpp": {
        "_ZL8s_tables": (0x1525118, 56, 0xa32840, 0x28),
    },
    "src/shared/gamelib/cutscene/cutscene-table.cpp": {
        "_ZL9g_1520590": (0x1520590, 24, 0x75cd51, 8),
    },
    "src/shared/gamelib/render/particle/particle.cpp": {
        "_ZGVZ11sub_08cd6a0vE6s_next": (0x16970e0, 8, 0x8cd6a4, 0),
        "_ZZ11sub_08cd6a0vE6s_next": (0x16970d0, 4, 0x8cd6c7, 0),
    },
    "src/t1ps4/game/ai/characters/ellie.cpp": {
        "_ZZ11sub_013ae70P7Unk_NpcPjE3ids": _ELLIE_IDS,
        "_ZL13lastPrefix171": (0x1579d30, 4, 0x13c287, 0),
        "_ZL13lastSuffix171": (0x1579d34, 4, 0x13c2b7, 0),
    },
    "src/t1ps4/game/ai/component/look-aim.cpp": {
        # The modern compiler appends .0 to the single vector field.
        "_ZL9s_157de90": (0x157de90, 16, 0x1ab9f7, 0),
        "_ZL9s_157de90.0": (0x157de90, 16, 0x1ab9f7, 0),
    },
    "src/shared/ndlib/frame-params.cpp": {
        "_ZL25s_lastPreparedFrameNumber": (0x1524a30, 8, 0x9b2000, 0),
    },
    "src/shared/corelib/memory/scoped-temp-allocator.cpp": {
        "_ZL14s_guardedBlock": (0x1aa9ce0, 40, 0xc7a031, 16),
        "_ZL11s_numBlocks": (0x1aa9d70, 8, 0xc7a026, 0),
    },
    "src/t1ps4/game/player/in-game-player-aim-settings.cpp": {
        "_ZL25g_bUsingHorizontalOveride": (0x15ea770, 1, 0x4ba43b, 0),
        "_ZL23g_bUsingVerticalOveride": (0x15ea771, 1, 0x4ba526, 0),
    },
    "src/t1ps4/game/t1-blood-collider.cpp": {
        "_ZGVZ11sub_004e4f0vE6s_none": (0x156a0f8, 8, 0x4e5ac, 0),
        "_ZZ11sub_004e4f0vE6s_none": (0x156a0f0, 4, 0x4e5c3, 0),
        "_ZL16s_noBloodEffects": (0x156a100, 16, 0x4e5d9, 8),
    },
    "src/shared/ndlib/script/script-material-param.cpp": {
        "g_numMaterialPatches": (0x1a7ee10, 4, 0xbb9ede, 0),
    },
    "src/shared/corelib/memory/memory-ps4.cpp": {
        "g_numSysModuleConfigs": (0x1aa9f70, 4, 0xc7f915, 0),
        "g_sysModuleStackSize": (0x1aaa020, 4, 0xc7fe2b, 0),
        "g_persistentSysModuleStackSize": (0x1aaa024, 4, 0xc7f8ce, 0),
    },
    "src/shared/ndlib/net/nd-net-np-message.cpp": {
        "g_npMessageQueueNum": (0x16eee90, 4, 0x9967d4, 0),
    },
    "src/unsorted/tu_0702.cpp": {
        "_ZL9s_1615578": (0x1615578, 8, 0x6dddbb, 0),
    },
    "src/shared/common/audio/vox.cpp": {
        "_ZL11g_001566c30": (0x1566c30, 256, 0x1eb04, 0),
        "_ZZ19VoxGetLineDebugNamejE9g_1566d70": (0x1566d70, 128, 0x22e59, 0),
        "_ZL11g_001566d68": (0x1566d68, 4, 0x21fcb, 0),
    },
    "src/unsorted/tu_0777.cpp": {
        "_ZZ11sub_07a3730PK14Unk_ParamEntryPKiE9s_fromInt": (0x1644390, 4, 0x7a3740, 0),
        "_ZZ11sub_07a3730PK14Unk_ParamEntryPKiE11s_fromFloat": (0x1644394, 4, 0x7a3756, 0),
        "_ZZ11sub_07a3770PK14Unk_ParamEntryPKbE7s_value": (0x1644398, 1, 0x7a377a, 0),
        "_ZZ11sub_07a3790PK14Unk_ParamEntryPKfE7s_value": (0x164439c, 4, 0x7a37ab, 0),
    },
    "src/shared/gamelib/ndphys/collision-cast.cpp": {
        "_ZL9s_16d8b90": (0x16d8b90, 3, 0x927ac9, 0),
    },
    "src/t1ps4/game/net/net-clan-manager.cpp": {
        "_ZZ11sub_039b1e0PvE4gray": (0x159b200, 16, 0x39b20d, 0),
        "_ZGVZ11sub_039b1e0PvE4gray": (0x159b210, 8, 0x39b1ee, 0),
    },
    "src/unsorted/tu_0614.cpp": {
        "_ZZ11sub_061cda0vE10s_instance": (0x1600118, 272, 0x61cdd0, 0),
        "_ZGVZ11sub_061cda0vE10s_instance": (0x1600228, 8, 0x61cdae, 0),
    },
    "src/t1ps4/game/ai/action-pack/cinematic-action-pack.cpp": {
        "_ZZNK19CinematicActionPack5vf_38EvE6s_text": (0x156f8e0, 256, 0x90011, 0),
    },
    "src/t1ps4/game/devmenu.cpp": {
        "_ZZ11sub_006b9a0PvE5state": (0x156ac00, 132, 0x6b9bc, 0),
        "_ZZ11sub_006ba10PvE5state": (0x156ac90, 132, 0x6ba2c, 0),
        "_ZZ11sub_006ba80PvE5state": (0x156ad20, 132, 0x6ba9c, 0),
        "_ZZ11sub_006baf0PvE5state": (0x156adb0, 132, 0x6bb0c, 0),
        "_ZZ11sub_006bb60PvE5state": (0x156ae40, 132, 0x6bb7c, 0),
    },
    "src/shared/gamelib/ndphys/jointed-body.cpp": {
        "_ZZ11sub_08d1440P7ProcessE4name": (0x1698100, 31, 0x8d144f, 0),
    },
    "src/shared/ndlib/debug/dmenu-cfg.cpp": {
        "_ZZ8ToStringRK17Unk_DMenuShortcutE3buf": (0x172e110, 128, 0xa27f4a, 0),
    },
    "src/t1ps4/game/ai/controller/hit-controller.cpp": {
        "_ZZ11sub_0168bc0P17Unk_HitControlleriE3buf": (0x157da10, 128, 0x168bcc, 0),
        "_ZZ11sub_0168e30P17Unk_HitControllerjE3buf": (0x157db10, 512, 0x168e39, 0),
    },
    "src/unsorted/tu_0839.cpp": {
        "_ZZ11sub_080c170iE4desc": (0x1647b50, 64, 0x80c1d6, 0),
    },
}


@lru_cache(maxsize=256)
def target(pc, code, offset, size):
    from capstone.x86_const import X86_OP_MEM, X86_REG_RIP
    from . import abi
    ins = next(abi.make_decoder().disasm(code, pc), None)
    if not ins or not 0 <= offset < size:
        return None
    refs = [op for op in ins.operands if op.type == X86_OP_MEM and op.mem.base == X86_REG_RIP]
    if len(refs) != 1 or refs[0].mem.segment:
        return None
    if ins.mnemonic != "lea" and offset + refs[0].size > size:
        return None
    return pc + ins.size + refs[0].mem.disp - offset


def aliases(obj, image, source):
    from . import data_layout, objdiff
    anchors = REFERENCES.get(source)
    if not anchors:
        return {}
    result = {}
    for symbol in obj.symbols:
        if symbol.name not in anchors or symbol.type != objdiff.STT_OBJECT:
            continue
        address, size, pc, offset = anchors[symbol.name]
        if (symbol.size != size or symbol.bind not in (0, 1)
                or not 0 < symbol.shndx < len(obj.sections)):
            continue
        section = obj.sections[symbol.shndx]
        if symbol.value + size > section.size:
            continue
        if section.flags == 2:
            # Base address of a reviewed constant array. An embedded NUL
            # must never count as proof that the rest of the table matches.
            if (symbol.bind == 0 and section.type == 1
                    and all(r.offset >= symbol.value + size for r in obj.relocs.get(symbol.shndx, ()))
                    and any(lo <= address and address + size <= hi for lo, hi in image.ro)
                    and target(pc, image.elf.read(pc, 15), offset, size) == address
                    and section.data[symbol.value:symbol.value+size] == image.elf.read(address, size)):
                result[symbol.index] = address
            continue
        if section.flags != 3 or not any(
                lo <= address and address + size <= hi for lo, hi in image.writable):
            continue
        # The local initialized-data path independently checks every byte.
        if address < data_layout.BSS_START:
            if symbol.bind != 0 or section.type != 1:
                continue
        elif section.type != objdiff.SHT_NOBITS:
            continue
        if target(pc, image.elf.read(pc, 15), offset, size) == address:
            result[symbol.index] = address
    return result
