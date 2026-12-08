// Apply the project database export (analysis/ghidra/db_export/*.tsv, written by tools/ghidra/prepare.py)
// to the Ghidra program: memory permissions, relocated pointers, strings, import/GOT labels, and one
// function per database start (kind func/thunk/nofde/plt) with the database's exact body range.
// Ghidra's own function discovery is never run (import with -noanalysis).
//
// Idempotent: re-running updates names, comments and noreturn flags of existing functions.
// Usage (headless): -postScript TlouSetup.java <db_export dir>
// @category TLOU
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;

public class TlouSetup extends GhidraScript {

	private AddressSpace space;

	private Address addr(String hex) {
		return space.getAddress(Long.parseUnsignedLong(hex, 16));
	}

	private List<String[]> readTsv(File f) throws IOException {
		List<String[]> rows = new ArrayList<>();
		try (BufferedReader br = new BufferedReader(
			new InputStreamReader(new FileInputStream(f), StandardCharsets.UTF_8))) {
			String line;
			while ((line = br.readLine()) != null) {
				if (!line.isEmpty()) {
					rows.add(line.split("\t", -1));
				}
			}
		}
		return rows;
	}

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		File dir = new File(args.length > 0 ? args[0] : "analysis/ghidra/db_export");
		space = currentProgram.getAddressFactory().getDefaultAddressSpace();
		Listing listing = currentProgram.getListing();
		Memory mem = currentProgram.getMemory();
		SymbolTable st = currentProgram.getSymbolTable();
		FunctionManager fm = currentProgram.getFunctionManager();
		long t0 = System.currentTimeMillis();

		// 1. memory blocks: the SCE_RELRO segment is read-only after relocation; mark it so the
		//    decompiler folds loads from it (GOT-style slots, vtables).
		for (MemoryBlock b : mem.getBlocks()) {
			long s = b.getStart().getOffset();
			if (s == 0x1474000L) {
				b.setWrite(false);
				b.setName("relro");
			}
			else if (s == 0L && b.isExecute()) {
				b.setName("text");
			}
			else if (s == 0x1518000L) {
				b.setName("data");
			}
			println("block " + b.getName() + " " + b.getStart() + "-" + b.getEnd() + " r" + b.isRead() +
				" w" + b.isWrite() + " x" + b.isExecute() + " init" + b.isInitialized());
		}

		// 2. relocated pointers (RELATIVE relocations; values already present in the file)
		int np = 0;
		PointerDataType ptr = new PointerDataType(VoidDataType.dataType, 8);
		for (String[] r : readTsv(new File(dir, "pointers.tsv"))) {
			Address a = addr(r[0]);
			if (listing.getDefinedDataAt(a) != null) {
				continue;
			}
			try {
				listing.createData(a, ptr);
				np++;
			}
			catch (Exception e) {
				// overlapping data; ignore
			}
		}
		println("pointers created: " + np);

		// 3. strings found by the DB build
		int ns = 0;
		for (String[] r : readTsv(new File(dir, "strings.tsv"))) {
			Address a = addr(r[0]);
			if (listing.getDefinedDataAt(a) != null || listing.getInstructionContaining(a) != null) {
				continue;
			}
			try {
				listing.createData(a, TerminatedStringDataType.dataType);
				ns++;
			}
			catch (Exception e) {
				// ignore
			}
		}
		println("strings created: " + ns);

		// 4. GOT / data-import labels
		for (String[] r : readTsv(new File(dir, "labels.tsv"))) {
			Address a = addr(r[0]);
			Symbol s = st.getPrimarySymbol(a);
			if (s == null || !s.getName().equals(r[1])) {
				st.createLabel(a, r[1], SourceType.IMPORTED).setPrimary();
			}
			if (r.length > 2 && !r[2].isEmpty()) {
				listing.setComment(a, CommentType.EOL, r[2]);
			}
		}

		// 5. functions
		List<String[]> funcs = readTsv(new File(dir, "functions.tsv"));
		AddressSet bodies = new AddressSet();
		AddressSet entries = new AddressSet();
		for (String[] r : funcs) {
			Address a = addr(r[0]);
			long size = Long.parseLong(r[1]);
			bodies.add(a, a.add(Math.max(size, 1) - 1));
			entries.add(a);
		}
		monitor.setMessage("disassembling");
		DisassembleCommand dis = new DisassembleCommand(entries, bodies, true);
		dis.applyTo(currentProgram, monitor);
		// linear sweep of whatever flow did not reach inside known bodies (switch targets etc.)
		// (each pass starts one flow at the beginning of every undefined range; switch-case blocks
		// separated by returns/indirect jumps need several passes)
		long prev = -1;
		for (int pass = 0; pass < 200; pass++) {
			AddressSetView und = listing.getUndefinedRanges(bodies, true, monitor);
			if (und.isEmpty() || und.getNumAddresses() == prev) {
				break;
			}
			prev = und.getNumAddresses();
			AddressSet starts = new AddressSet();
			for (AddressRange rg : und) {
				starts.add(rg.getMinAddress());
			}
			if (pass % 10 == 0) {
				println("sweep pass " + pass + ": " + und.getNumAddressRanges() + " undefined ranges");
			}
			new DisassembleCommand(starts, bodies, true).applyTo(currentProgram, monitor);
		}
		AddressSetView left = listing.getUndefinedRanges(bodies, true, monitor);
		println("disassembly done in " + (System.currentTimeMillis() - t0) / 1000 + "s; " +
			left.getNumAddresses() + " bytes in " + left.getNumAddressRanges() +
			" ranges inside function bodies stay undefined");
		int shown = 0;
		for (AddressRange rg : left) {
			if (rg.getMinAddress().getOffset() >= 0xcd1d90L || shown >= 8) {
				continue;
			}
			byte[] b = new byte[(int) Math.min(rg.getLength(), 8)];
			mem.getBytes(rg.getMinAddress(), b);
			StringBuilder sb = new StringBuilder();
			for (byte x : b) {
				sb.append(String.format("%02x", x));
			}
			println("  undefined " + rg + " " + sb);
			shown++;
		}

		// 6. `int 0x41` (assert/debug trap; execution continues after it).  SLEIGH models INT as
		//    `call [swi(n)]`, an indirect call through an unknown pointer, which wrecks the decompiler's
		//    stack tracking after every assert.  Give each INT a CALL_OVERRIDE_UNCONDITIONAL reference to
		//    a stub function `__trap_intNN` (in a small synthetic block that is not part of the image).
		installTrapStubs(listing, mem, st, fm);

		int created = 0, updated = 0, failed = 0;
		for (String[] r : funcs) {
			monitor.checkCancelled();
			Address a = addr(r[0]);
			long size = Long.parseLong(r[1]);
			String kind = r[2], tu = r[3], label = r[4], comment = r.length > 6 ? r[6] : "";
			boolean noret = "1".equals(r[5]);
			Function f = fm.getFunctionAt(a);
			try {
				if (f == null) {
					AddressSet body = new AddressSet(a, a.add(Math.max(size, 1) - 1));
					f = fm.createFunction(label, a, body, SourceType.IMPORTED);
					created++;
				}
				else {
					if (!f.getName().equals(label)) {
						f.setName(label, SourceType.IMPORTED);
					}
					updated++;
				}
				f.setNoReturn(noret);
				String plate = String.format("db: %s size %d kind %s tu %s", r[0], size, kind,
					tu.isEmpty() ? "-" : tu);
				if (!comment.isEmpty()) {
					plate += "\n" + comment.replace(" | ", "\n");
				}
				f.setComment(plate);
			}
			catch (Exception e) {
				failed++;
				if (failed < 50) {
					println("function " + r[0] + " failed: " + e);
				}
			}
		}
		println("functions created " + created + " updated " + updated + " failed " + failed + " total " +
			fm.getFunctionCount() + " in " + (System.currentTimeMillis() - t0) / 1000 + "s");
	}

	private static final long TRAP_BASE = 0x1d00000L;

	private void installTrapStubs(Listing listing, Memory mem, SymbolTable st, FunctionManager fm)
			throws Exception {
		Address base = space.getAddress(TRAP_BASE);
		if (mem.getBlock(base) == null) {
			MemoryBlock b = mem.createInitializedBlock("tlou_traps", base, 0x1000, (byte) 0xc3, monitor, false);
			b.setRead(true);
			b.setWrite(false);
			b.setExecute(true);
			b.setComment("synthetic: not part of eboot.elf; targets for `int N` call overrides");
		}
		ReferenceManager rm = currentProgram.getReferenceManager();
		Map<Integer, Address> stubs = new HashMap<>();
		int n = 0;
		MemoryBlock text = mem.getBlock(space.getAddress(0));
		InstructionIterator it = listing.getInstructions(new AddressSet(text.getStart(), text.getEnd()), true);
		while (it.hasNext()) {
			Instruction ins = it.next();
			if (!"INT".equalsIgnoreCase(ins.getMnemonicString()) || ins.getScalar(0) == null) {
				continue;
			}
			int vec = (int) ins.getScalar(0).getUnsignedValue() & 0xff;
			Address stub = stubs.get(vec);
			if (stub == null) {
				stub = base.add(vec * 16L);
				stubs.put(vec, stub);
				if (fm.getFunctionAt(stub) == null) {
					disassemble(stub);
					Function f = fm.createFunction(String.format("__trap_int%02x", vec), stub,
						new AddressSet(stub), SourceType.USER_DEFINED);
					f.updateFunction(null, new ReturnParameterImpl(VoidDataType.dataType, currentProgram),
						new ArrayList<Variable>(), Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true,
						SourceType.USER_DEFINED);
					// INT pushes no return address in the SLEIGH model, so the stand-in must not pop one:
					// purge -8 -> decompiler extrapop 0, keeping stack tracking intact across the trap.
					f.setStackPurgeSize(-8);
					f.setComment(String.format("synthetic stand-in for the `int 0x%02x` instruction " +
						"(0x41 = assert/debug trap; execution continues after it). Not code from the image.", vec));
				}
				fm.getFunctionAt(stub).setStackPurgeSize(-8);
			}
			boolean has = false;
			for (Reference r : rm.getReferencesFrom(ins.getAddress())) {
				if (r.getReferenceType() == RefType.CALL_OVERRIDE_UNCONDITIONAL) {
					has = true;
				}
			}
			if (!has) {
				Reference r = rm.addMemoryReference(ins.getAddress(), stub, RefType.CALL_OVERRIDE_UNCONDITIONAL,
					SourceType.USER_DEFINED, Reference.MNEMONIC);
				rm.setPrimary(r, true);
				n++;
			}
		}
		println("int-trap overrides added: " + n + " (vectors " + stubs.keySet() + ")");
	}
}
