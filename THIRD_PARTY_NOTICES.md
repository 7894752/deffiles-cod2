# Third-party notices

The reconstruction as a whole is distributed under `COPYING` (GPL-3.0-or-later with id Software's additional terms).
The components below are included under their own terms. Two of them carry terms that are narrower than the GPL; they are named
plainly below.

## id Software (Quake III Arena, Return to Castle Wolfenstein, Wolfenstein: Enemy Territory)

The command, parsing, surface-flag and plugin files that descend from code published by id Software (`src/code/game/surfaceflags.h`,
`src/deffiles/shared/cmdlib.*`, `files.h`, the `q_parse.cpp` and `surfaceflags.*` copies in `src/deffiles/xanim` and
`src/deffiles/xmodel`, and the script-writer plugins `character.cpp` and `xmodelalias.cpp`) keep their original headers ("Copyright
(C) 1999-2005 Id Software, Inc.", GNU GPL version 2 or, at your option, any later version) and are used here under version 3. The id
headers must not be removed. Some functions are close to the Return to Castle Wolfenstein / Enemy Territory versions; for that
reason the additional terms that id Software applied to those releases are part of `COPYING`. These reconstructed and adapted files
are not an original id Software or Infinity Ward source release.

## Independent JPEG Group, libjpeg 6b (`src/libs/jpeg6b_cod2`)

Copyright (C) 1991-1998, Thomas G. Lane. This software is based in part on the work of the Independent JPEG Group. The IJG licence is
in `src/libs/jpeg6b_cod2/README.ijg` ("LEGAL ISSUES") and must be kept with redistributions; it requires that changes to the original
files are indicated, which this section does.

The base is IJG 6b with `jconfig.vc` as `jconfig.h` and adjusted include paths. The converter build changed these files:

- `jpeglib.h`: `jpeg_common_fields` gains `struct jpeg_alloc_hooks alloc_hooks` (an allocation and a free function supplied by the
  application); `jpeg_error_mgr` gains `exit_func` and `print_func` at its end; `jpeg_std_error` takes the two functions; the
  prototype of the memory source `jpeg_memory_src`.
- `jcapimin.c`, `jdapimin.c`: `jpeg_CreateCompress` / `jpeg_CreateDecompress` keep the application's hooks across the structure reset.
- `jmemnobs.c`: the small and large allocators call the application's hooks instead of `malloc` / `free`.
- `jerror.c`: `error_exit` calls `exit_func` instead of `exit`; `output_message` calls `print_func` instead of writing to `stderr`.
- `jmorecfg.h`: `RGB_RED 2`, `RGB_BLUE 0` (BGR pixel order for Direct3D).
- `jconfig.h`: `NO_GETENV`.
- `jdatasrc.c`: a memory source without its own buffer, `jpeg_memory_src`, instead of the stdio source.
- `jpeg_pch.c` (new): the creator of the precompiled header shared by the library's C files.

All other files are the 6b sources. `cderror.h`, `cdjpeg.h`, `transupp.h` and `jconfig.vc` belong to the 6b distribution and are
kept for completeness; the converters do not compile them.

## NVIDIA texture tools (`src/libs/nvdxt`, `src/thirdparty/nvdxt_reconstructed`)

light.dll and material.dll link NVIDIA's nvDXT texture library (a June 2005 pre-release of DDS Utilities 7.8x), which NVIDIA
distributed only as a compiled static library. The files in `src/libs/nvdxt` are a source reconstruction of the parts of that library
the two DLLs contain, written to compile to the same code. Where NVIDIA published source, it is the base text:

- `NVI_Image.*`, `NVI_Image32F.*`, `NVI_Convolution.*`, `NV_Common.h`, `ulCommon.h`, `ulVec3.h` follow NVIDIA SDK source files
  and keep NVIDIA's header: "Copyright (C) 1999, 2000 NVIDIA Corporation. This file is provided without support, instruction, or
  implied warranty of any kind. NVIDIA makes no guarantee of its fitness for a particular purpose and is not liable under any
  circumstances for any damages or loss whatsoever arising from the use or inability to use this file or items derived from it."
- `src/thirdparty/nvdxt_reconstructed/dds/*.h` are NVIDIA's public DDS Utilities 7.83 headers changed to the June 2005 layout (see
  the README in that folder).

None of these files, and none of NVIDIA's packages, contains a licence that grants redistribution. They are kept here, with
NVIDIA's attribution, because the byte-identical result depends on this exact revision of the library. If NVIDIA objects, these files
will be removed; light.dll and material.dll could then only be built with a user-supplied copy of the library.

The NVIDIA library itself is built on code by other authors:

- **Paul Heckbert, zoom (1988-1989; release 1.3).** `zoom.*`, `zoom_image.cpp`, `filt.*`, `window.*`, `scanline.*`, `zfloat.*`,
  `pic.h`, `simple.h` and the zoom parts of `dxtlib.cpp`. `pic.h` carries the author's notice: "Copyright (c) 1989 Paul S. Heckbert.
  This source may be used for peaceful, nonprofit purposes only, unless under licence from the author. This notice should remain in
  the source." **This restriction is narrower than the GPL. These files are not offered under the GPL; their use is limited to what
  the author's notice permits.**
- **Xiaolin Wu, colour quantizer v.2** (Graphics Gems II, pp. 126-133). `wu.*`: "Free to distribute, comments and suggestions are
  appreciated."
- **Winston Chang, unsharp mask plug-in for the GIMP** (`unsharp.c` 0.10, 1999, GNU GPL). `funsharp.cpp` and `unsharp.cpp` port its
  convolution, lookup-table and blur routines.
- **Greg Ward, RGBE format.** `rgbe.cpp` contains the `float2rgbe` / `rgbe2float` packing routines of the public `rgbe.c`.
- **Adobe Photoshop SDK.** `PICA2PSErrorMap.h` carries the error codes and the Win32 type layout of the public Photoshop SDK header
  of that name, as nvDXT's copy used them.

## Not included

No Microsoft software (compiler, linker, libraries, Platform SDK headers and import libraries), no DirectX SDK file, no NVIDIA DDS
Utilities header or library and no part of the original DLLs is distributed here. Each `build/sources/<plugin>.json` records the
original's SHA-256 and link metadata (timestamp and, where present, debug GUID and age), which are constants, not code. The
Microsoft, DirectX and NVIDIA files must be supplied separately under their own licences.
