// Decompile a list of functions in parallel and write one C file per function.
// Usage (headless, -readOnly): -postScript TlouDecompile.java <todo.txt> <outdir> <timeoutSec> <threads>
//   todo.txt: one hex address per line.  Output: <outdir>/<aaa>/<addr7>.c on success,
//   <outdir>/<aaa>/<addr7>.err on failure/timeout (aaa = first 3 hex digits of the 7-digit address).
// Driven by tools/ghidra/ghidra_run.py; do not call directly unless you know the layout.
// @category TLOU
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicInteger;

import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.util.task.TaskMonitor;

public class TlouDecompile extends GhidraScript {

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		File todo = new File(args[0]);
		File outDir = new File(args[1]);
		int timeout = args.length > 2 ? Integer.parseInt(args[2]) : 60;
		int threads = args.length > 3 ? Integer.parseInt(args[3]) : 4;
		AddressSpace space = currentProgram.getAddressFactory().getDefaultAddressSpace();
		FunctionManager fm = currentProgram.getFunctionManager();

		List<Function> funcs = new ArrayList<>();
		for (String line : Files.readAllLines(todo.toPath(), StandardCharsets.UTF_8)) {
			line = line.trim();
			if (line.isEmpty()) {
				continue;
			}
			Function f = fm.getFunctionAt(space.getAddress(Long.parseUnsignedLong(line, 16)));
			if (f == null) {
				writeErr(outDir, Long.parseUnsignedLong(line, 16), "no Ghidra function at this address");
				continue;
			}
			funcs.add(f);
		}
		String version = ghidra.framework.Application.getApplicationVersion();
		AtomicInteger ok = new AtomicInteger(), bad = new AtomicInteger(), done = new AtomicInteger();
		long t0 = System.currentTimeMillis();
		int total = funcs.size();
		println("decompiling " + total + " functions with " + threads + " threads, timeout " + timeout + "s");

		ExecutorService pool = Executors.newFixedThreadPool(threads);
		BlockingQueue<Function> queue = new LinkedBlockingQueue<>(funcs);
		List<Future<?>> futures = new ArrayList<>();
		for (int t = 0; t < threads; t++) {
			futures.add(pool.submit(() -> {
				DecompInterface di = newInterface();
				try {
					Function f;
					while ((f = queue.poll()) != null && !monitor.isCancelled()) {
						long a = f.getEntryPoint().getOffset();
						long s0 = System.currentTimeMillis();
						String err = null;
						DecompileResults res = null;
						try {
							res = di.decompileFunction(f, timeout, TaskMonitor.DUMMY);
						}
						catch (Exception e) {
							err = "exception: " + e;
						}
						double secs = (System.currentTimeMillis() - s0) / 1000.0;
						if (err == null && (res == null || !res.decompileCompleted() ||
							res.getDecompiledFunction() == null)) {
							err = (res == null ? "null result" : res.getErrorMessage()).trim();
							if (err.isEmpty()) {
								err = "decompile did not complete";
							}
							if (secs >= timeout - 1) {
								err = "timeout after " + timeout + "s: " + err;
							}
						}
						try {
							if (err != null) {
								bad.incrementAndGet();
								writeErr(outDir, a, err);
								// a crashed/timed-out decompiler process must be restarted
								di.dispose();
								di = newInterface();
							}
							else {
								ok.incrementAndGet();
								String hdr = String.format(
									"/* Ghidra %s machine decompilation of %s @ 0x%07x (%d bytes).\n" +
										" * NOT verified source and NOT a source of names: evidence only, check against\n" +
										" * `tlou.py disasm`.  Decompiled in %.1fs.\n */\n",
									version, f.getName(), a, f.getBody().getNumAddresses(), secs);
								String warn = res.getErrorMessage();
								if (warn != null && !warn.trim().isEmpty()) {
									hdr += "/* decompiler messages: " + warn.trim().replace("*/", "* /") + " */\n";
								}
								writeOut(outDir, a, ".c", hdr + res.getDecompiledFunction().getC());
								File e = file(outDir, a, ".err");
								e.delete();
							}
						}
						catch (IOException e) {
							println("write failed for " + Long.toHexString(a) + ": " + e);
						}
						int d = done.incrementAndGet();
						if (d % 500 == 0) {
							println(String.format("%d/%d done (%d ok, %d failed) %.0fs", d, total, ok.get(),
								bad.get(), (System.currentTimeMillis() - t0) / 1000.0));
						}
					}
				}
				finally {
					di.dispose();
				}
			}));
		}
		for (Future<?> fu : futures) {
			fu.get();
		}
		pool.shutdown();
		println(String.format("finished: %d ok, %d failed of %d in %.0fs", ok.get(), bad.get(), total,
			(System.currentTimeMillis() - t0) / 1000.0));
	}

	private DecompInterface newInterface() {
		DecompInterface di = new DecompInterface();
		DecompileOptions opts = new DecompileOptions();
		opts.grabFromProgram(currentProgram);
		di.setOptions(opts);
		di.toggleCCode(true);
		di.toggleSyntaxTree(false);
		di.setSimplificationStyle("decompile");
		if (!di.openProgram(currentProgram)) {
			throw new RuntimeException("decompiler failed to open program: " + di.getLastMessage());
		}
		return di;
	}

	private static File file(File outDir, long a, String ext) {
		String h = String.format("%07x", a);
		return new File(new File(outDir, h.substring(0, 3)), h + ext);
	}

	private static void writeOut(File outDir, long a, String ext, String text) throws IOException {
		File f = file(outDir, a, ext);
		f.getParentFile().mkdirs();
		File tmp = new File(f.getPath() + "." + ProcessHandle.current().pid() + ".tmp");
		Files.writeString(tmp.toPath(), text, StandardCharsets.UTF_8);
		Files.move(tmp.toPath(), f.toPath(), StandardCopyOption.REPLACE_EXISTING);
	}

	private void writeErr(File outDir, long a, String msg) {
		try {
			writeOut(outDir, a, ".err", msg + "\n");
		}
		catch (IOException e) {
			println("cannot write error file: " + e);
		}
	}
}
