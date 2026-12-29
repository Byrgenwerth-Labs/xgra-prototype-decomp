# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. A function that differs doesn't stand in `src/`: its best version goes to
  `notes/open/NAME.c`, with what differs and what was tried.
- **Names** are the recorded ones, odd spellings included. The constants and macros that only an assert text names are in `include/names.h`: add one when an assert shows it and the code proves its value, and never make one up.
- **Generated files:** `include/types.h`, `functions.h`, `globals.h` and the lists in `config/`, except `lost_texts.csv` and `original_asm.csv`. Change `tools/extract.py`, not the files.
- **Asserts:** `UASSERT(line, exp)` and `UASSERTTEXT(line, exp, text)`. The macro's name is ours; the text, the file and the line are the original's and are compared, so `exp` is never tidied. An assert whose test the
  compiler worked out has left no text: it says `1`, with a comment.
- **Headers:** an inline function stands once, in its header under `src/`. A change there can change 77 files. Every file includes the headers in the original's spelling and order, because the texts show both: don't sort them.
- **Globals in several files:** gLevelViewer, gAIDEBUG_BreakPoint and gBoids come from headers without `extern`, and b2DModeOldZTest and gGameMusicTrack are defined twice, as the records show. With -fcommon each is one variable.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them.
- **The compiler** needs no workarounds. Compile only through `tools/build.py`, `tools/compare.py` or `match`. `plane.c` alone has `-ffast-math`: NOTES.md has the evidence.
- **Empty tests (R17).** This compiler keeps an empty `if`, an empty `else` and code that can't be reached, so the instructions prove them. `rules` accepts them where the function matches, and asks for a comment in the braces.
- **Bytes of a colour (R4):** a macro may index them, `((u8 *) &(colour))[1]`, when the value is a sFeckColour: the member gives other instructions. Outside a macro, or for another type, it stays a finding.
- **Inline assembly (R18):** only where the original has instructions that C can't give, and only for the stretch that has them. A function that was assembly as a whole is listed in `config/original_asm.csv` and doesn't count as
  matched.
- **Lost texts:** a file counts without the texts in `config/lost_texts.csv`, which belong to inline functions that nothing calls. Their code is lost, so don't make it up.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block.
- **Tools:** new ones in C. `tools/` comes from the Hard Hitter and Go Go Golf projects, so parts of it speak of those games, or of `HH_GAME`, which isn't needed here.
