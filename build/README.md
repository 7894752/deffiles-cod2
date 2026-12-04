# Building the converter DLLs

```bat
python -I build\build.py --module all --vc7 <Vc7> --sdk <sdk> --dxsdk-summer2004 <dir> --dxsdk-dec2004 <dir> --nvdds <dir> --strict --identical
python -I build\build.py --module xmodel --vc7 <Vc7> --sdk <sdk> --dxsdk-summer2004 <dir> --identical
```

`build.py` compiles every translation unit listed in `build/sources/<module>.json`, links the DLL and prints its SHA-256 next to the
recorded hash of the original. It uses only Python 3's standard library and never runs or loads what it builds. Run it from any
working directory; outputs go to `build/out/<module>/` (or `--out`). `build.bat` passes the same options for all eleven modules.

## Options

| Option | Meaning |
|---|---|
| `--module <name>` | one of `aitype`, `character`, `configstringconvert`, `defaultconvert`, `light`, `material`, `mptype`, `shader`, `xanim`, `xmodel`, `xmodelalias`, or `all` |
| `--vc7 <dir>` | the `Vc7` folder of Visual C++ .NET 2003 (required) |
| `--sdk <dir>` | the Platform SDK folder with `include/` and `lib/` described below (default `<Vc7>/PlatformSDK`) |
| `--dxsdk-summer2004 <dir>` | DirectX 9.0 SDK (Summer 2004) folder with `Include/` and `Lib/` (shader, xmodel) |
| `--dxsdk-dec2004 <dir>` | DirectX 9.0c SDK (December 2004) folder with `Include/` (light, material) |
| `--nvdds <dir>` | the `LIBS` folder of NVIDIA DDS Utilities 7.83.0629.1500, containing `inc/` (light, material) |
| `--identical` | also write `<module>_identical.dll`: the link output with only the recorded link timestamp (and, for DLLs with debug information, the debug GUID and age) restored |
| `--strict` | stop if `cl.exe`, `link.exe` or `libcmt.lib` differ from the verified Visual C++ 7.1 files |
| `--original <file>` | your own copy of the original DLL: writes a byte, section and Rich-header comparison to `diff_report.txt` when the result differs |
| `--out <dir>` | output directory (default `build/out/<module>`) |
| `--only <obj>...`, `--link-only` | recompile only some objects / relink the existing objects |

A module that needs a folder you did not give stops with the name of the missing option.

## Required files

No Microsoft or NVIDIA file is part of this repository. Other versions compile, but give different code, imports or Rich headers.

| Input | Files | Used by |
|---|---|---|
| `--vc7` | Visual C++ .NET 2003, `cl.exe` 13.10.3077 (SHA-256 `2ecf86a3edfd3deae498e08298e210e984537ce9e11759930561e43f40bd2515`), `link.exe` (`0d5f9712d0da843d787bf4ce4e678abc6b737940996706b2c86101eac9df3e3c`), `lib.exe`, `c1.dll`, `c1xx.dll`, `c2.dll`, `mspdb71.dll`, `msobj71.dll`, `include/`, `lib/libcmt.lib` (`6e2b3742e58245de52149137f64281b73db1487a07a31e165fff269fbf9b2ee8`), `lib/oldnames.lib`, `lib/kernel32.lib` | all |
| `--sdk` `include/` | the Platform SDK headers that Visual Studio .NET 2003 installs (`Vc7/PlatformSDK/Include`) | all |
| `--sdk` `lib/user32.lib` | July 2002 Platform SDK import library (import library tool 7.10.2067), 140,864 bytes, `0e3b9285cbdc030fdd124c9f45fa522e9f8d2476bfc383c6d17257be56000de2` | most |
| `--sdk` `lib/gdi32.lib` | February 2003 Platform SDK `Gdi32.Lib`, 80,910 bytes, `52afc34ebfb1ee7b699cf3f36da11b963db1a754a725437c48c4c1f082b5041b` | most |
| `--sdk` `lib/advapi32.lib` | February 2003 Platform SDK `AdvAPI32.Lib`, 151,004 bytes, `45caef38d66086b89890187a5a7899da805825e69af7e718ca34d12afb78689b` | light, material, shader, xmodel |
| `--sdk` `lib/winmm.lib` | February 2003 Platform SDK `WinMM.Lib`, 46,562 bytes, `fcee69d2bdcb20e77a88ad30fb73eeda4c08982ca8b3ba857313ec77a1000044` | material |
| `--sdk` `lib/uuid.lib` | the `Vc7/PlatformSDK/Lib/Uuid.Lib` that Visual Studio .NET 2003 installs (13.10.2179 objects), 1,371,486 bytes, `91e2caa3832f1574ee317ca53fe3db8b389856d2da5e138a20805ac1399b4bab` | light, material, shader |
| `--dxsdk-summer2004` | DirectX 9.0 SDK Summer 2004 (`dxsdk_sum2004.exe`, 239,008,008 bytes, MD5 `dc2645e3a811268ca2b11fcae3ef241b`): `Include/` and `Lib/d3dx9.lib` (5,959,648 bytes, `3eec8cbc4f3d2c3128ce454400820e5b905009b91fe7d8b6bbedb2432b818a88`) | shader, xmodel |
| `--dxsdk-dec2004` | DirectX 9.0c SDK December 2004 (`dxsdk_dec2004.exe`, SHA-256 `77e4229a8b77768c3e835e5077fa8bfc732d6a1902d040247ba22cdce46cb428`): `Include/` | light, material |
| `--nvdds` | NVIDIA DDS Utilities 7.83.0629.1500 (`DDS_Utilities_7.83.0629.1500.exe`, SHA-256 `a35b1575ce39ce59c6ddb6b0d8e53c351ec406216e78699f8777c9ee6662352b`): `LIBS/inc/` | light, material |

The SDK packages only need to be extracted, not installed. Only headers and the listed libraries are read.
`kernel32.lib` comes from `Vc7/lib`; the other import libraries are taken from `--sdk lib/` (the module manifests name them in
link order).

The original import tables were produced by import libraries of different ages, visible in the Rich headers: `user32.lib` from the
July 2002 Platform SDK, `gdi32.lib`, `advapi32.lib` and `winmm.lib` from the February 2003 Platform SDK, and the `uuid.lib` of the
Visual Studio .NET 2003 installation. The two uuid objects the DLLs pull in through `d3dx9.lib` carry exactly that library's
compiler id.

## Source paths

Some strings in the originals are source file names (`__FILE__` in assertion messages). They are reproduced by compiling with the
original spellings:

- **Relative names.** Most files are compiled from their own folder by bare name, which gives `.\name.cpp`.
- **Rooted names.** Entries with a `compile_path` such as `\projects\cod2src\converters\material\image_load.cpp` are copied to
  `build/root/<path>` and compiled from a temporary `subst W:` drive mapped to `build/root`. The drive is created for the build and
  removed afterwards; the build stops if `W:` is already in use for something else.
- **material.dll's absolute header names.** Its headers appear as `e:\trees\cod2src\converters\material\parse.h`: the original build
  passed that directory as an include path. The build passes the same spelling and makes it resolve to `src/deffiles/material` with a
  directory junction that exists only while each material compile runs (`tools/compile_links.py`). Missing parent folders are created
  for the compile and removed again while still empty. Anything already at that path that is not the build's own junction is left
  untouched and the build stops. A machine without a drive `E:` needs `subst E: <empty folder>` for the duration of the build. When a
  parent folder of that path is itself a junction into another tree, the compiler alone gets a private drive map
  (`tools/private_compile_drive.py`) in which `E:` shows only the repository; that case requires the repository to be on drive
  `E:` and the toolchain and SDK folders on another drive.

## Per-DLL header revisions

The DLLs were built from different checkouts of the same tree: shader.dll in February 2005, light.dll in June 2005 and material.dll
in September 2005. Where a shared header changed between those checkouts, the source keeps the current copy in the shared folder and
a frozen copy of the older revision in the module folder; `include_dirs_first` in the module manifest puts the module folder first.

| module | `include_dirs_first` | effect |
|---|---|---|
| light | `src/deffiles/light`, `src/deffiles/converters/shared` | `utils.h` = `light/utils.h` (June 2005) |
| material | `e:\trees\cod2src\converters\material`, `src/deffiles/material`, `src/deffiles/converters/shared` | `utils.h` = `converters/shared/utils.h` (September 2005) |
| shader | `src/deffiles/shader`, `src/deffiles/converters/shared` | `utils.h` = `shader/utils.h` (February 2005) |

The include path of one compile is: `include_dirs_first`, the source's own folder, `src/`, the compiler and SDK headers, then
`include_dirs` (the DirectX headers, `src/thirdparty/nvdxt_reconstructed` and the NVIDIA headers, in that order).
`src/thirdparty/nvdxt_reconstructed` must stay ahead of the NVIDIA folder: the public 7.83 headers include `dds/tVector.h`, which
must resolve to the reconstructed June 2005 copy.

## Libraries and precompiled headers

- light and material compile the IJG JPEG library and the nvDXT texture library from source and archive them with `lib.exe`
  (`static_libraries`), in the member order that reproduces the original placement.
- xmodel links two subsets of the DirectX SDK's `d3dx9.lib`, extracted member by member in the original order (`source_library` +
  `members` / `exclude_members`). The Rich header records the order in which the linker met these objects.
- light, material and xmodel use one named precompiled header each (`precompiled_headers`); its creator is compiled before its first
  consumer. Translation units with `/YX` start from a fresh automatic precompiled header every time.

## Output

`build/out/<module>/` holds `<module>.dll`, `<module>_identical.dll` (with `--identical`), the map file, the linker response file
and, if the result differs and `--original` was given, `diff_report.txt`. Exit code 0 means the SHA-256 equals the recorded hash
of the original.
