# June 2005 nvDXT headers (reconstructed)

light.dll (June 2005) and material.dll (September 2005) link a pre-release of NVIDIA's nvDXT library that predates the public DDS
Utilities 7.83 (2005-06-29). Its headers were never published. The three headers here are the public 7.83 headers changed to the
layout the two DLLs use; every other nvDXT header (`dds/tPixel.h`, `dds/ConvertColor.h`, `dxtlib/dxtlib.h`, ...) comes unchanged
from the public package (`--nvdds`). The build searches this folder before the public headers.

`dds/nvdxt_options.h` (base: 7.83 `LIBS/inc/dds/nvdxt_options.h`):

1. `nvNormalMap`: `bInvertZ` removed (five flags; light.dll's inline constructor stores five bytes at +0x2c..+0x30).
2. `SetDefaultOptions`: `fadeAmount = 0` (7.83: 15; light.dll stores 0 at +0x88; 7.33 also used 0).
3. `nvBoolean bDXT5NormalMap` (the 7.33 name) after `bSwapRGB`; `SetDefaultOptions` clears it after `bAlphaModulate` (light.dll
   stores +0x16a, +0x169, +0x16b, +0x1a4).
4. `paletteSize` removed (member and initialisation): `color_palette` at +0x1a8, `autoGeneratePalette` at +0x5a8.
5. `inputScale`, `inputBias`, `bCalcLuminance` removed: `outputScale` +0x5ac, `outputBias` +0x5bc, `bOutputWrap` +0x5cc,
   `user_data` +0x5d0, `sizeof` 0x5d4.
6. `GetDXTCVersion` returns "Version 7.8x" (the June version string is unknown; the function is never called).

`dds/tVector.h` keeps the public generic allocator body and defines `nvMatrix::tvallocate` inline after the class definitions; this
reproduces the constructor, allocation, resize, assignment and cleanup placements of the template code in material.dll and light.dll.
The original definition point is inferred.

`dds/ddsTypes.h` holds the published header's enumerations in their June 2005 form; its normal-map filter values follow the June
`ConvertToNormalMap` dispatch and the public 7.33 filter enumeration.

Replace these files with the real headers if an nvDXT 7.4x-7.81 package is ever found.
