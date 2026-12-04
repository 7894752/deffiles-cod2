# Reconstruction notes: evidence and choices

All eleven linked DLLs match their original images. Full-image equality proves the compiled bytes: code, data, imports,
relocations, padding and headers. It cannot prove the original spelling of the source, its comments or formatting, or the
implementation of code that the linker discarded. This file lists what the reconstruction infers and where it contains code that is
known not to be original.

## Names and types

Direct evidence takes priority: exports, assertion expressions and `__FILE__` names, diagnostic messages, the published Quake III
Arena / Return to Castle Wolfenstein / Enemy Territory sources, the Call of Duty and United Offensive releases of the same plugins,
the later releases of the converters in the World at War and Black Ops mod tools, the Call of Duty 2 Xbox linker maps and the
debug information of later builds of the same engine family. Where these do not identify a name, an ordinary descriptive name is
used and is not claimed as original. Static locals, file-scope variables and helpers without evidence carry descriptive names.

## Source revisions

The converter DLLs were built from different checkouts of one tree: shader.dll in February 2005, light.dll in June 2005,
material.dll in September 2005; character.dll also comes from a later checkout than the other script writers. Where a shared header changed between those
checkouts, the shared folder keeps the current copy and the module folder a frozen copy of the older revision (`light/utils.h`,
`shader/utils.h`, `xanim/assertive.h`). The module manifests search the module folder first. Evidence for the two `utils.h`
revisions: the September header declares `GetTargetPlatform`, `IsTargetPlatformXenon` and `I_strncpyz`, which material.dll defines
and uses and light.dll does not contain.

VC7.1 breaks some register and stack-slot ties by the number and order of symbols declared ahead of a function. Several functions in
light and material (`FileBuffer_Grow`, `Image_CompressDxt`, `Material_SetUsage`) are byte-identical only with the declarations of
their own header revision in front of them. This is why the frozen header copies are kept as separate files instead of being merged
with conditionals.

## Line numbers

Assertion messages contain line numbers (`__LINE__`). The source uses `#line` directives where comments, banners or formatting differ
from the original layout, so that the assertions keep the original numbers. Line positions in this source are therefore not evidence
of the original file layout.

## material.dll's header path

material.dll names its own `.cpp` files relatively (`.\parse.cpp`) but its headers absolutely
(`e:\trees\cod2src\converters\material\parse.h`): the September 2005 build passed that directory as an include path. The build
reproduces the spelling with a temporary junction (see `build/README.md`). light.dll's rooted names are the `.cpp` files themselves
(`\projects\cod2src\converters\material\image_load.cpp`) and are reproduced with a temporary `subst` drive.

## Libraries compiled from source

- **libjpeg.** IJG 6b with the converter changes listed in `THIRD_PARTY_NOTICES.md`. The changes (allocation and error hooks,
  BGR order, no `getenv`, memory source) were recovered from the binaries; the memory source's name `jpeg_memory_src` comes from the
  Call of Duty 2 Xbox maps. `jpeg_pch.c`, the creator of the precompiled header the library's C files share, is inferred: the two
  original Rich headers record one more C input than the library has, and 42 IJG files share the `jinclude.h` prefix. Its name is
  unknown.
- **nvDXT.** The June 2005 nvDXT library was never published as source or headers. `src/libs/nvdxt` reconstructs the objects light
  and material contain, from the public 7.83 debug and release libraries (CodeView local names and block scopes), NVIDIA SDK source
  and the third-party code the library is built on; `src/thirdparty/nvdxt_reconstructed` holds the changed June headers (see the
  README there). The library groups in the manifests reproduce the original placement of its objects. `ReadDXT.cpp` and
  `fpReadDXT.cpp` supply the inferred private data of two discarded reader members; the encoder-only compile of `dxtlib.cpp` omits
  two discarded callers.

## Retained exception: `LoadRawFile`

`LoadRawFile` (`converters/shared/utils.cpp`, light and material) throws from a comma expression, `throw ( breakpoint(), va( ... ) )`,
with `breakpoint()` declared as a `__declspec( dllimport ) inline` function containing `__asm { int 3 }`. The original places the
third exception temporary in the stack home of `raw`, while the plain `breakpoint(); throw va( ... );` puts it in `filename`'s home
(two differing bytes). The back end's stack colouring moves the temporary only if `filename`'s home is live at a definition of the
temporary; the comma expression with the inline breakpoint creates that implicit definition. No other spelling found reproduces it.
This is the one construct kept as a measured exception to the natural-source rule.

## Function coverage

All 887 project functions are checked one by one against the original (instruction bytes, relocation targets, jump tables and
C++ exception data). The C runtime, the linked DirectX and Platform SDK objects, libjpeg and nvDXT are not counted as project
functions; they are part of the whole-image comparison.

## Code that is not original

The linker removed code that the original source contained (`/OPT:REF`, `/OPT:ICF`). Its traces remain in the image: names of
DLLs whose imports were dropped, the space the `.reloc` section reserves for relocations of discarded functions, and the order of
the functions that survived identical-code folding, which depends on the discarded ones. Where the lost code could be identified, it
was reconstructed from related builds; where it could not, a stand-in reproduces only its measured traces and is marked
`SYNTHETIC DEAD CODE` in the source. None of this code is reachable or present in the linked DLLs, and none of it earns matching
credit. Replace any of it with the real code if that is ever found.

The dialog-font helper in the `assertive.cpp` copies follows the reconstruction of the Call of Duty converter release: the
discarded `GDI32.dll` import name, four extra import thunks counted by the Rich header and the relocation reserve show that such a
function existed. Its name and its statements are inferred.

Every marked site, generated from the source:

- `src/deffiles/character/assertive.cpp:36` - Dead-code reconstruction (not original source). The dialog imports include GetStockObject, GetWindow, SendMessageA and InvalidateRect. The helper applies the font to child windows and repaints them.
- `src/deffiles/light/assertive.cpp:109` - Dead-code reconstruction (not original source): this unused dialog-font helper's original name and body are unknown. The recorded Rich/import-object counts and discarded GDI32.dll name constrain discarded API dependencies; they do not recover its traversal, diagnostics or source ownership. See docs/RECONSTRUCTION_NOTES.md. It follows the CoD1 converter reconstruction; its detailed statements remain inferred. It earns no matching credit.
- `src/deffiles/light/image_utils.cpp:90` - SYNTHETIC DEAD CODE Not original code. The original light.dll link counted 172 more base-relocation fixups in discarded (unreferenced) code than this source tree contains; the .reloc section header reserves room for them. That dead code most likely came from the NVIDIA DDS Utilities 7.33.0325.1320 static library (nvDXTlib), which is not available. This unreferenced table is discarded by the linker (/OPT:REF) and only restores that fixup count: 43 rows x 4 pointers = 172 entries. Replace it with the real dead code if that library is ever found.
- `src/deffiles/material/com_math.cpp:9` - Dead-code reconstruction (not original source): material's discarded math population and order are inferred. Names and sibling implementations follow the game and converter witnesses described in docs/RECONSTRUCTION_NOTES.md. Material retains Vec2Normalize and the universal math constant pool; it does not retain the other bodies. Their exact material definitions are unrecovered. The local precision pragma preserves the float stores in Vec2Normalize while retaining its sqrt intrinsic.
- `src/deffiles/material/com_math.cpp:1849` - MatrixTransformVector43Equals is left out of this revision of com_math: with it the original /OPT:ICF picks cannot come out (see the SYNTHETIC DEAD CODE note in eval.cpp).
- `src/deffiles/material/com_math.cpp:2635` - YawToAxis is left out of this revision of com_math: with it the original /OPT:ICF picks cannot come out (see the SYNTHETIC DEAD CODE note in eval.cpp).
- `src/deffiles/material/com_math.cpp:2808` - SetPlaneSignbits is left out of this revision of com_math: with it the original /OPT:ICF picks cannot come out (see the SYNTHETIC DEAD CODE note in eval.cpp).
- `src/deffiles/material/com_math.cpp:2871` - ColorNormalize is left out of this revision of com_math: with it the original /OPT:ICF picks cannot come out (see the SYNTHETIC DEAD CODE note in eval.cpp).
- `src/deffiles/material/com_math.cpp:2889` - Dead-code reconstruction (not original source). The discarded body converts spherical radius, azimuth and elevation into a three-vector.
- `src/deffiles/material/com_shared.cpp:189` - Dead-code reconstruction (not original source): converter inclusion is inferred; the body is published RTCW/Enemy Territory text, retained verbatim.
- `src/deffiles/material/compile.cpp:182` - SYNTHETIC DEAD CODE Not original code. In the original compile.obj the literals "token", "parse" and ".\compile.cpp" are emitted before the 'allocLightmap' message, so an unused function referencing them (most likely an unused keyword handler with the parse/token asserts) was compiled before Material_ParseAllocLightmap. Its body is lost; this stand-in references the three literals so that they are emitted in the original order, and has the ICF key (3 relocations, 68 bytes) that keeps the original /OPT:ICF survivors (see the note in eval.cpp). The linker discards it. Replace it with the real function if it is ever found.
- `src/deffiles/material/eval.cpp:57` - SYNTHETIC DEAD CODE Not original code. The original eval.obj places Exception's compiler-generated copy constructor before Eval::PushInt, so a function that throws an EvalException was compiled before PushInt (the copy constructor is generated for the first throw). That function is lost and was discarded by the linker. This stand-in throws and has the ICF key (14 relocations, 446 bytes) that, together with the stand-in in compile.cpp and the functions left out of com_math.cpp, keeps all 14 original /OPT:ICF fold survivors (link.exe sorts every .text COMDAT, discarded ones included, by (relocation count, size)). Replace it with the real function if it is ever found.
- `src/deffiles/material/eval.cpp:114` - SYNTHETIC DEAD CODE Not original code. The original link counted 498 more absolute fixups in discarded code than this source tree contains (the .reloc section header reserves room for them): the lost dead functions of the material compiler. This unreferenced table is discarded by the linker (/OPT:REF) like them and only restores that count. Replace it with the real dead code if it is ever found.
- `src/deffiles/material/parse.cpp:28` - SYNTHETIC DEAD CODE Not original code. In the original material.dll the assert flags of parse.obj start 4 bytes after the end of material.obj's uninitialised data, so parse.cpp had 4 bytes of zero-initialised file-scope data that no live code references (most likely a variable of a function the linker discarded). This unreferenced variable only restores that gap. Replace it with the real definition if it is ever found.
- `src/deffiles/material/profile.cpp:80` - Dead-code reconstruction (not original source) Record layout and timer behavior follow the released PC converter; source names, bodies and the Profile_ReadCycles boundary are inferred. Their presence in material is inferred from its 69 retained labels, corresponding private storage and WinMM footprint.
- `src/deffiles/shader/utils.cpp:20` - SYNTHETIC DEAD CODE The table and the functions marked SYNTHETIC in this file are not original code. The February 2005 utils.cpp compiled more unused helpers than any surviving source shows; the linker discarded them (/OPT:REF), so their bodies are lost. Discarded functions still leave three traces in shader.dll, and the synthetic code reproduces exactly those: - /OPT:ICF sorts every .text COMDAT of every loaded object, discarded ones included, by (relocation count, size) with an unstable qsort, and the first live member of each group of identical functions survives. Which D3DX copy survives in 31 such groups depends on the keys and positions of the dead functions. The synthetic functions below have the keys (noted on each) and the order that make all 31 survivors match the original. - One more C runtime object (Rich header: 143 Utc1310_C objects): fputs.obj, pulled in by the first entry of this table, which also puts it at the original place in the link order. - The space reserved for base relocations counts the absolute addresses in discarded code: the other 8 entries of this table stand in for those of the lost helpers. Replace all of it with the real code if the February 2005 source is ever found.
- `src/deffiles/shader/utils.cpp:59` - SYNTHETIC DEAD CODE: padding to the ICF key, see the comment at the top of this file
- `src/deffiles/shader/utils.cpp:155` - SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (5, 333).
- `src/deffiles/shader/utils.cpp:213` - SYNTHETIC DEAD CODE: padding to the ICF key, see the comment at the top of this file
- `src/deffiles/shader/utils.cpp:224` - SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (0, 31).
- `src/deffiles/shader/utils.cpp:287` - SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (0, 18).
- `src/deffiles/shader/utils.cpp:300` - SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (0, 31).
- `src/deffiles/shader/utils.cpp:314` - SYNTHETIC DEAD CODE: stands in for a lost helper, ICF key (2, 434).
- `src/deffiles/shared/assertive.cpp:57` - Dead-code reconstruction (not original source). The dialog imports include GetStockObject, GetWindow, SendMessageA and InvalidateRect. The helper applies the font to child windows and repaints them.
- `src/deffiles/shared/cmdlib.cpp:43` - set these before calling CheckParm Dead-code reconstruction (not original source). The map converter keeps the verbosity flag beside its window notification state. These converters retain the storage.
- `src/deffiles/shared/script.cpp:100` - Dead-code reconstruction (not original source). The earlier converter exposes filename, position, line, lookahead and token navigation. The inferred RestorePosition checks its marker and upper cursor limit.
- `src/deffiles/shared/script.cpp:104` - Dead-code reconstruction (not original source). The earlier converter exposes the current script line.
- `src/deffiles/shared/script.cpp:108` - Dead-code reconstruction (not original source). Restore the saved token, cursor and line; validate the marker and clamp the cursor to the end of the buffer.
- `src/deffiles/shared/script.cpp:119` - Dead-code reconstruction (not original source). The earlier parser skips whitespace and comments while respecting newline boundaries.
- `src/deffiles/shared/script.cpp:145` - Dead-code reconstruction (not original source). The earlier parser checks for remaining text across whitespace and optional line breaks.
- `src/deffiles/shared/script.cpp:165` - Dead-code reconstruction (not original source). The earlier parser returns the cached token on the next read.
- `src/deffiles/shared/script.cpp:175` - Dead-code reconstruction (not original source). The earlier parser recognizes a string by its opening quote.
- `src/deffiles/shared/script.cpp:186` - Dead-code reconstruction (not original source). The earlier parser advances to the first token with the requested spelling.
- `src/deffiles/shared/script.cpp:200` - Dead-code reconstruction (not original source). The earlier parser counts lines and restores the token and cursor.
- `src/deffiles/shared/script.cpp:230` - Dead-code reconstruction (not original source). The earlier parser exposes its current token buffer.
- `src/deffiles/shared/script.h:65` - Dead-code reconstruction (not original source). Earlier converter parsers save the token, cursor, line and pending-token flag. RestorePosition reads the same fields.
- `src/deffiles/xanim/animation.cpp:13` - Dead-code reconstruction (not original source). The September writer precedes the quaternion routines. The June converter sets littleEndian to select the output channel order.
- `src/deffiles/xanim/assertive.cpp:106` - Dead-code reconstruction (not original source). The dialog imports include GetStockObject, GetWindow, SendMessageA and InvalidateRect. The helper applies the font to child windows and repaints them.
- `src/deffiles/xanim/com_math.cpp:3457` - Dead-code reconstruction (not original source). The discarded body converts spherical radius, azimuth and elevation into a three-vector.
- `src/deffiles/xanim/com_math.cpp:3695` - Dead-code reconstruction (not original source). The game and map tools name this word in the math module. It precedes the assertion flags.
- `src/deffiles/xanim/q_parse.cpp:881` - Dead-code reconstruction (not original source). The game and map tools place this word beside parser state. Its zero initialization places it after the token pointers.
- `src/deffiles/xanim/q_shared.cpp:116` - Dead-code reconstruction (not original source). The Windows map places the marker before one trace-thread record. The Mac debug type gives the record’s six word-sized fields.
- `src/deffiles/xanim/tangentspace.cpp:91` - Dead-code reconstruction (not original source). The map converter supplies three position/UV pairs and two output directions to TriangleTangents.
- `src/deffiles/xanim/tangentspace.cpp:106` - Dead-code reconstruction (not original source). The map converter accumulates the scaled direction into a strided vertex stream.
- `src/deffiles/xmodel/com_math.cpp:797` - Dead-code reconstruction (not original source). The March converter multiplies the components before choosing the major axis or projection coordinates.
- `src/deffiles/xmodel/com_math.cpp:816` - Dead-code reconstruction (not original source). The March converter multiplies the components before choosing the major axis or projection coordinates.
- `src/deffiles/xmodel/com_math.cpp:2523` - Dead-code reconstruction (not original source). The March converter uses the two-dimensional setter to clear these bounds.
- `src/deffiles/xmodel/com_math.cpp:3455` - Dead-code reconstruction (not original source). The discarded body converts spherical radius, azimuth and elevation into a three-vector.
- `src/deffiles/xmodel/com_math.cpp:3690` - Dead-code reconstruction (not original source). The game and map tools name this word in the math module. It precedes the assertion flags.
- `src/deffiles/xmodel/q_parse.cpp:62` - Dead-code reconstruction (not original source). The September game map names this accessor. In the map converter it returns the single parser state used by inlined callers.
- `src/deffiles/xmodel/q_parse.cpp:939` - Dead-code reconstruction (not original source). The game and map tools place this word beside parser state. The September parser keeps its token pointers together in g_parse.
- `src/deffiles/xmodel/q_shared.cpp:115` - Dead-code reconstruction (not original source). The Windows map places the marker before one trace-thread record. The Mac debug type gives the record’s six word-sized fields.
- `src/deffiles/xmodel/surfaceflags.cpp:123` - Dead-code reconstruction (not original source). The July and September game maps place this integer in the surface-flags module before the tangent data.
- `src/deffiles/xmodel/tangentspace.cpp:93` - Dead-code reconstruction (not original source). The map converter has a triangle helper. The September caller contains its position and texture-coordinate reads inline.
- `src/deffiles/xmodel/xmodelconverter.cpp:468` - SYNTHETIC DEAD CODE This table is not original code. The September 2005 build of xmodel.dll also compiled dead code that the linker discarded and that no surviving source, map file or binary describes. Discarded code still counts towards the space the linker reserves for base relocations, so the original .reloc section is larger than this source alone produces. The table below is never referenced and is discarded the same way; each of its 37 entries stands in for one absolute address in the missing dead code. Replace it with the real code if that code is ever found.
