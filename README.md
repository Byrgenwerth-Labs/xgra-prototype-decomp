<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="XGRA. Prototype, 2002. Before the speed was added. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of XGRA: Extreme G Racing Association*<br>
*(PlayStation 2): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **XGRA: Extreme G Racing Association**, PlayStation 2, a prototype of 2002-09-23 with the executable `SLES_000.00`.
It was built unoptimised and with its debug info, so types, names, source files and lines are the originals. The game that was sold is optimised; its [American release](https://github.com/Byrgenwerth-Labs/xgra-usa-decomp) has a decompilation of its own, which started from this source.

**Progress: 2,239 of 2,250 functions** of the game's own code compile to the original's bytes, 97.92% of 970,160 bytes. Four more are identical, too, but were assembly in the original and are counted apart.
Seven are missing: `notes/open/` has the best version of each, with what differs. 84 of the 101 files are complete, constants included.

NOTES.md says what the code revealed, how the compiler was found, and what is still open.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the prototype's `SLES_000.00` in `orig/`. SHA-1: `d3f700c5545f447dacd966306c179b3d34e660fc`
2. Get `ee-gcc2.95.3-114` and `ee-gcc2.9-991111` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change
   `config/toolchain.json` or set `HH_COMPILERS`. The scripts are written for Windows and run everything in WSL: SN's compiler and assembler are Windows programs, which WSL starts by itself, and Sony's
   preprocessor is a Linux one. Plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 4,370 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `bash tools/draft_measure.sh` from Git Bash (about 20 seconds). It writes the drafts to `build/draft/src`, compares them and prints the score.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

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

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. Grey is assembly in the original, which is counted apart. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->2,239 of 2,250 functions matched (99.51%), 949,964 of 970,160 bytes (97.92%).

<!-- whole:figures -->With the libraries that the program contains: 2,980 of 3,202 functions (93.07%), 1,125,928 of 1,190,764 bytes (94.56%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/xgra-prototype-decomp) shows these.

<!-- linked:figures -->Linked: 43 of 101 files, 220,724 of 970,160 bytes (22.75%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 970,160 of the 1,243,060 bytes of code in the executable (78%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| Libraries that come with the tools: Sony's, the C library, GCC's | 138 | 22,124 | part of every PS2 game |
| Logitech's library for steering wheels | 22 | 3,740 | Logitech's |
| Without a name: the space between functions, and small pieces of the libraries |  | 6,776 |  |

The programs for the vector units, 42,944 bytes, are here: 1 file in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLES_000.00 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 792 functions 741 match (175,964 bytes), with everything they refer to; 51 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. zlib is other people's work under its own licence, which stands in its files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Which files</b></summary>

`src/` is the original's `X:/Dev/`: `XG4/CODE/MAIN/src/camera.c`, `Libraries/MATHS/inc/vecmat.h`. The files keep the spelling of the debug info, except that `Res.C` and four others are `.c` here.
The headers with inline functions are recorded in several spellings; here they have small letters. An `#include` keeps the original's spelling, because the assert texts contain it, and
`tools/cc.sh` makes them all work.

**In `named/`:** zlib and the two C++ files of MATHS (`Spline.cpp`, `Bezier.cpp`). Sony's, Logitech's and the C library have no debug info; a part of them is in `named/`.
`tools/game.h` and the top of `tools/stabs.py` decide this.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems ProDG for PS2, `ee-gcc2.95.3-114` (`cc1.exe`), C |
| Assembler | SN's own, `ps2eeas.exe` of the same release (1.9.6.516) |
| Preprocessor | Sony's `2.9-ee-991111`; SN's gives the same |
| Flags | `-O0 -g -G8`; assembler `-g -G8`. Not `-fno-common`. plane.c has `-ffast-math` as well |

NOTES.md has the test of all the combinations. There are no workarounds in the compiler.

</details>
<details>
<summary><b>Layout</b></summary>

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

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in every matching function and compares again. Two rounds on the finished source (2026-12-24) planted 2,395 mistakes that compile, and 12 of them still matched. All were read, and none is a
hole: they compile to the same code (`while (2)`, the size in a pointer cast, an index inside `sizeof`, a case label replaced by itself) or change the size of a local array within its padding.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not done yet</b></summary>

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- 265 notes of `match -l` about the original's braces, blocks and line breaks haven't been gone through, and many offsets and counts are still plain numbers.

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the prototype. This is an unofficial project, not connected with the game's
developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
