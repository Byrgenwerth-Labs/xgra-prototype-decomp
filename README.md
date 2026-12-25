# XGRA decompilation (prototype, September 2002)

A byte-matching decompilation of **XGRA: Extreme G Racing Association**, PlayStation 2, a prototype of 2002-09-23 with the executable `SLES_000.00`.
It was built unoptimised and with its debug info, so types, names, source files and lines are the originals. The game that was sold is optimised; its [American release](https://github.com/lemiur/xgra-usa-decomp) has a decompilation of its own, which started from this source.

**Progress: 2,239 of 2,250 functions** of the game's own code compile to the original's bytes, 97.92% of 970,160 bytes. Four more are identical, too, but were assembly in the original and are counted apart.
Seven are missing: `notes/open/` has the best version of each, with what differs. 84 of the 101 files are complete, constants included.

NOTES.md says what the code revealed, how the compiler was found, and what is still open.

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the prototype. This is an unofficial project, not connected with the game's
developer or publishers.

## Setup

1. Put the prototype's `SLES_000.00` in `orig/`. SHA-1: `d3f700c5545f447dacd966306c179b3d34e660fc`
2. Get `ee-gcc2.95.3-114` and `ee-gcc2.9-991111` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change
   `config/toolchain.json` or set `HH_COMPILERS`. The scripts are written for Windows and run everything in WSL: SN's compiler and assembler are Windows programs, which WSL starts by itself, and Sony's
   preprocessor is a Linux one. Plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 4,370 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `bash tools/draft_measure.sh` from Git Bash (about 20 seconds). It writes the drafts to `build/draft/src`, compares them and prints the score.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Working on a function

```
python tools/show.py CameraSetSpline                    # prototype, locals, original source lines and instructions with names
python tools/show.py XG4/CODE/MAIN/src/camera.c         # a file's variables and functions, in order
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/draft CameraSetSpline                         # a first draft in C; also FILE.c, or all -o DIR
build/bin/match CameraSetSpline                         # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match XG4/CODE/MAIN/src/camera.c              # one line for each function in the file
build/bin/near CameraSetSpline                          # near-twins in this game
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the original was written in another form. Settle these before a function is finished.
- `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole. Texts of inline functions whose code is lost are left out: NOTES.md, "Lost texts".
- `ASM` lines are functions that were assembly in the original: identical, but counted apart.
- In a draft, `??` marks something it doesn't express.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it is MATCH-PENDING.

## Which files

`src/` is the original's `X:/Dev/`: `XG4/CODE/MAIN/src/camera.c`, `Libraries/MATHS/inc/vecmat.h`. The files keep the spelling of the debug info, except that `Res.C` and four others are `.c` here.
The headers with inline functions are recorded in several spellings; here they have small letters. An `#include` keeps the original's spelling, because the assert texts contain it, and
`tools/cc.sh` makes them all work.

**Left out:** zlib, which is public source, and the two C++ files of MATHS (`Spline.cpp`, `Bezier.cpp`, 26 functions). Sony's, Logitech's and the C library have no debug info.
`tools/game.h` and the top of `tools/stabs.py` decide this.

## Compiler

| | |
|---|---|
| Compiler | SN Systems ProDG for PS2, `ee-gcc2.95.3-114` (`cc1.exe`), C |
| Assembler | SN's own, `ps2eeas.exe` of the same release (1.9.6.516) |
| Preprocessor | Sony's `2.9-ee-991111`; SN's gives the same |
| Flags | `-O0 -g -G8`; assembler `-g -G8`. Not `-fno-common`. plane.c has `-ffast-math` as well |

NOTES.md has the test of all the combinations. There are no workarounds in the compiler.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C and the headers with inline functions, in the original's folders |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the assert macro, our macros, and the library functions that the game calls. Written by hand |
| `include/names.h` | constants and macros of the original that only its assert texts name. Written by hand, each with its proof in the code |
| `config/functions.csv`, `headers.csv`, `variables.csv`, `symbols.csv` | generated: functions, inline functions of headers, variables and symbols, with addresses |
| `config/toolchain.json` | compiler, flags, and the include folders of each project (`projects`) |
| `config/lost_texts.csv`, `original_asm.csv` | texts of inline functions whose code is lost; functions that were assembly in the original. AGENTS.md says when |
| `docs/idioms.md` | which C gives which instructions. The first part is about this compiler |
| `notes/open/` | the best version of a function that doesn't match yet, `NAME.c` |
| `NOTES.md` | what is known about the game's source and the compiler, and what is open |
| `AGENTS.md` | the source rules |

## Is the comparison to be trusted?

`build/bin/mutate` plants a mistake in every matching function and compares again. Two rounds on the finished source (2026-12-24) planted 2,395 mistakes that compile, and 12 of them still matched. All were read, and none is a
hole: they compile to the same code (`while (2)`, the size in a pointer cast, an index inside `sizeof`, a case label replaced by itself) or change the size of a local array within its padding.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp), where the tools come from.

## Not done yet

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- 265 notes of `match -l` about the original's braces, blocks and line breaks haven't been gone through, and many offsets and counts are still plain numbers.
