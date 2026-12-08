# Legal and distribution policy

This project is a preservation, research, and interoperability effort. It is not
affiliated with or endorsed by Naughty Dog or Sony Interactive Entertainment.
*The Last of Us* is a trademark of its owner.

**This document is a project policy, not legal advice.** Reverse engineering law
differs by country and by the licence terms a user accepted. Nothing here
establishes that any particular activity is lawful where you live.

## Binding rules

1. **Own the game.** Every contributor and every user must independently own a
   legally obtained copy of *The Last of Us Remastered* (PS4, CUSA00552) and work
   only from files extracted from their own copy.
2. **Never distribute original material.** The repository, its history, issues,
   releases, and any chat or paste attached to the project must never contain:
   the executable or any module (`eboot.bin`, `*.elf`, `*.prx`, `*.sprx`), archives
   or their contents (`*.psarc`, textures, models, audio, video, scripts, text),
   encryption keys, licence files, or SDK headers/libraries from Sony.
3. **Project-created work stays separate.** `CUSA00552/` is git-ignored and
   read-only. Reconstructed source lives in `src/`; tools in `tools/`; generated
   analysis in git-ignored directories.
4. **No large verbatim excerpts.** Do not commit disassembly listings, hex dumps,
   or tables of game strings. Short quotations needed to document evidence (an
   assert string, a file path) are acceptable; bulk extraction is not.
5. **Clean inputs only.** Do not use leaked source code, leaked SDKs, or
   confidential documentation, and do not submit anything derived from them.
   Contributions must come from your own analysis of your own copy and from
   public documentation.
6. **Contributor responsibility.** By contributing you state that you have the
   right to submit the work and that it complies with this policy.
7. **No circumvention tooling.** The project does not provide tools or
   instructions for decrypting retail packages or defeating console security.
   Users are responsible for how they obtain a decrypted copy of their own game
   and for whether doing so is permitted where they live.

## Known legal constraints to review before any public release

These must be assessed by qualified counsel before the project is published:

* **Copyright in reconstructed code.** Source reconstructed from a binary may be
  a derivative work of the original program. Byte-matching decompilation makes
  this more, not less, likely. Publication of such source is the central risk.
* **Anti-circumvention law** (e.g. DMCA §1201 in the US, national
  implementations of the EU InfoSoc Directive Art. 6). PS4 executables are
  encrypted; obtaining a decrypted image may implicate these provisions
  independently of copyright.
* **Reverse-engineering exceptions** are narrow (e.g. 17 U.S.C. §1201(f),
  EU Software Directive Art. 6): they concern interoperability, limit what may be
  shared, and vary by jurisdiction.
* **Licence terms.** The PlayStation software licence and the game's terms
  prohibit reverse engineering; contractual restrictions may apply regardless of
  copyright exceptions.
* **Third-party components.** The executable statically links middleware (e.g.
  Havok) and Sony SDK libraries with their own licences. These must not be
  reconstructed for distribution; a port needs independently licensed or
  independently written replacements.
* **Trademarks.** Names and logos may not be used in ways that suggest endorsement.

Until that review has happened, treat this repository as **private research
material** and do not publish it.
