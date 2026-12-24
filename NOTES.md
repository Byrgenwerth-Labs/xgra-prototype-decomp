# XGRA prototype: notes

## Where it stands (2026-12-24)

**2,239 of 2,250 functions are in `src/`, match and have no [match] finding** (949,964 of 970,160 bytes, 97.92%), measured with `compare.py` and `rules`. Four more copies are
identical, but assembly in the original: XVu0CopyVector once and XVu0CopyMatrix three times, counted apart.

| the 101 files | files |
|---|---|
| every function and constant is right; 37 of them without the lost texts of their headers (see "Lost texts") | 84 |
| every function is right, but constants differ or can't be placed | 12 |
| functions are missing: cloth, vpt, mem, xrender_ps2, particle | 5 |

- **The 7 functions that are missing:** ClothCreate, VptInstancesAdd, MemGetLargestFree, XDMAAddRefUnpack, ParticleSystemUpdateGeneric, ParticleSystemRenderGeneric, and particle.c's copy of
  Mat33_CopyTransp, which only the last two call. `notes/open` has a file for each with what differs and what was tried.
- **Not finished in the matching functions:** 265 `structure:` notes of `match -l` that nobody has looked at one by one. They say where the original has other braces, blocks or line breaks; no instruction depends on them.
  Many offsets and counts are still plain numbers. The 59 advisories of `rules` are looked at and left.
- **The machine drafts, untouched,** reach 1,927 functions (624,244 bytes); 20 don't compile and are left out. `tools/draft_measure.sh` prints this.

## The compiler

**SN ProDG `ee-gcc2.95.3-114`, with its own assembler, `-O0 -g -G8`.** Every combination on the same drafts, 2,218 functions that compile (2026-12-24, an earlier state of the drafts):

| compiler | assembler | functions that match |
|---|---|---|
| **2.95.3-114** | **of 2.95.3-114** | **1,740** |
| 2.95.3-114 | of 2.95.3-136 | 1,739 |
| 2.95.2-273a | of 2.95.3-114 | 1,738 |
| 2.95.3-114 | of 2.95.2-273a | 1,551 |
| 2.95.2-273a | of 2.95.2-273a | 1,549 |
| 2.95.3-136 | of 2.95.3-136 | 502 |

- **Compiler:** 2.95.3-136 is out. 114 and 2.95.2-273a differ in two functions, StreamGetStateName and DebugFrontEndAdjustValue, both for 114. That is thin, but nothing speaks against it.
- **Assembler:** Sony's puts a `nop` behind `mfc1` and reaches variables without a value through `$gp`; the original does neither. SN's two later ones differ in one function.
- **-fcommon:** gLevelViewer is recorded in 31 files and gAIDEBUG_BreakPoint in 24, each at one address.

## The source

- **Asserts:** 1,570 with a text, of two functions, UAssert and UAssertText. Each ends in `break 1`. Text, file and line are in the executable. In a draft, 32 more have a test that the compiler worked out.
- **Headers:** 17 have inline functions, and a file has its own copy of each that it calls: Mat33_Det has 77. The records give the header and the lines.
- **The spelling of an include** is in the assert texts: `../maths/inc/maths.h`, `inc/XAI.H`. Two files can name one header differently.
- **Statement expressions:** the locals `__result`, `__a` and `__b` in ControlsDampedInput are a macro's, `({ ... })`.
- **Includes:** each file's texts begin with those of its headers, in the order in which it included them. The includes of 29 files were set from that; they are evidence, so don't sort them.
- **Min and max:** `.word 0x46010028` and `0x46010029` are max.s and min.s, in the macros MAXF and MINF of `include/library.h`.
- **Sony's vector types** (sceVu0FVECTOR, sceVu0IVECTOR, sceVu0FMATRIX) are aligned to 16 bytes, as in libvu0.h. XMathInit shows it: the offset of an element is added last. `ALIGNED` in tools/extract.py has them.
- **Functions behind pointers:** pSetupFn, pControlFn, pTerminateFn and the debug menu's pFn pass a float as a float, so types.h gives them parameters (`FUNCTION_MEMBERS` in tools/extract.py).
- **Vector unit:** the functions of `xlibvu0_ps2.inl` and `anim_internal_ps2.h` are inline assembly. The drafts have their instructions as `.word`; in `src/` they are written out.

## Settled

- **Lost texts.** With `static inline` the compiler writes the texts of an inline function into every file that includes it, called or not. Eight texts belong to functions that nothing calls anywhere, so there is no code
  or name for them: six of a performance monitor in utility.h, and `pDest != NULL`, `pSrc != NULL`, which stand before the other texts of plane.h. They are not made up here. `config/lost_texts.csv` lists the texts,
  and files count without them. `compare.py` demands the whole run in the original, once, in its order and at the place that the #includes give it, in each complete file that includes the header; every other byte must be right.
  Tested with planted mistakes: a changed, missing or moved text in the list, and two #includes in the wrong order, are all reported.
- **Colour macros.** The game's macros index the bytes of a colour, `((u8 *) &(colour))[1]`: the original adds the index to the address first (`addiu v0,v1,45`; `lbu a0,0(v1)`), and the member of sFeckColourARGB gives
  `addiu v0,v1,44`; `lbu a0,1(v1)`. R4 allows it inside a macro, for a sFeckColour (`GAME_COLOUR` in tools/game.h).
- **plane.c is compiled with `-ffast-math` as well** (`fastmath` in config/toolchain.json): its copy of Math_Sqrt has `sqrt.s` where every other file calls sqrtf, and matches only so.
- **XVu0CopyVector and XVu0CopyMatrix were assembly** (lq, sq): `config/original_asm.csv`. They must be identical, get an ASM line, and count neither as matched nor as different.

## Open

- **Constants of 12 files.** Eight can't be placed, because no matching function of the file refers to a constant: Anim_obj, ldimage, qtn, pedit, snd, xeffects, xmain, worldobjanim. Four differ in the order:
  mbcs (+0x4850), xtex_ps2 (+0xC8), XG4Camera (+0x2A0), sound (its file names stand between the texts of maths.h and utility.h).
- **XDMAAddRefUnpack:** see notes/open.
- **Asserts whose test was worked out by the compiler**, most in stream_ps2.c: the text is lost. The source says `1` with a comment.
- **Sony's and Logitech's prototypes** in `include/library.h` are written from general knowledge. The calls confirm how many parameters there are and which are floats, nothing more.
- **The macros MIN, MAX, ABS, DEG2RAD, ONE_DEGREE, MAXF and MINF** are ours. Functions match with them, but no text names them.
