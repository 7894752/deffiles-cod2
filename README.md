# deffiles — Call of Duty 2 Converter Plugins (Byte-Identical Source)

Compiles with Visual C++ .NET 2003 (7.1) to the exact bytes of the eleven converter DLLs that shipped with the Call of Duty 2 mod tools.

The converter plugins turn the asset manager's entries (`.gdf` data) into game files. Six plugins continue the
[Call of Duty](https://github.com/7894752/deffiles) and [United Offensive](https://github.com/7894752/deffiles-uo) converters; the model,
animation, material, light and shader converters are new or rebuilt for the Call of Duty 2 engine. The source is written so that the
original compiler reproduces the original machine code.

This project is not affiliated with or endorsed by Activision, Infinity Ward, id Software, ZeniMax, NVIDIA or Microsoft.
"Call of Duty", "Quake" and "Wolfenstein" are trademarks of their respective owners and are used here only to describe what the code
is. No game data, no original binary and no Microsoft software is part of this repository.

## The plugins

| DLL | What it does |
|---|---|
| `xmodel.dll` | Builds models from exported model files (`model_export/`): bones, LODs, surfaces (with the D3DX mesh library), collision data and skins. |
| `xanim.dll` | Builds animations from exported animation files (`xanim_export/`): bone parts, frames, notetracks and delta tracks. |
| `material.dll` | Builds materials and their images: techniques, texture loading (TGA, JPEG, DDS), mipmaps, DXT compression and normal maps (NVIDIA nvDXT), wavelet compression. |
| `light.dll` | Builds light definitions with their attenuation images. |
| `shader.dll` | Compiles HLSL shader source with `D3DXCompileShader` (entry point, target profile and define table from the entry). |
| `character.dll` | Writes a character script (`.gsc`) that sets the character's models and attaches parts to their tags. |
| `aitype.dll` | Writes an AI type script (`.gsc`) together with its level-editor entity definition (team colour, model, spawner flag). |
| `mptype.dll` | Writes a multiplayer type script (`.gsc`) that picks one of its characters at random. |
| `xmodelalias.dll` | Writes a model alias script (`.gsc`) that returns the list of models to choose from. |
| `configstringconvert.dll` | Writes an entry as a configstring file (`\key\value` pairs) into its target folder. |
| `defaultconvert.dll` | The converter for entries without their own plugin: writes the entry's keys and values to a text file. |

## Status

| DLL | Compiler | Project functions | Result |
|---|---|---:|---|
| defaultconvert.dll | VC7.1 | 3 | byte-identical |
| configstringconvert.dll | VC7.1 | 3 | byte-identical |
| xmodelalias.dll | VC7.1 | 30 | byte-identical |
| mptype.dll | VC7.1 | 30 | byte-identical |
| aitype.dll | VC7.1 | 30 | byte-identical |
| character.dll | VC7.1 | 29 | byte-identical |
| shader.dll | VC7.1 | 32 | byte-identical |
| xanim.dll | VC7.1 | 110 | byte-identical |
| xmodel.dll | VC7.1 | 174 | byte-identical |
| light.dll | VC7.1 | 135 | byte-identical |
| material.dll | VC7.1 | 311 | byte-identical |

- **887 of 887** project functions compile to the same bytes and relocations as the original, checked one by one.
- Each DLL links normally. `--identical` writes a separate copy with the recorded link timestamp (and debug GUID/age where the DLL has
  them) restored. Those copies are byte-identical to the originals; the SHA-256 of each is printed next to the original's. Code, data,
  imports, relocations, layout and the Rich header come from compilation and linking.
- Byte identity proves the compiled image, not the source text: where several spellings compile to the same bytes, the choice among
  them is not evidence about the original. See [docs/RECONSTRUCTION_NOTES.md](docs/RECONSTRUCTION_NOTES.md).

Details: [docs/KNOWN_DIFFERENCES.md](docs/KNOWN_DIFFERENCES.md). The C runtime and the linked SDK libraries are not counted.

## Requirements

- Windows and Python 3 (standard library only).
- Visual C++ .NET 2003, `cl.exe` 13.10.3077, with its static CRT.
- The Platform SDK headers and import libraries of the original build, the DirectX 9.0 SDK (Summer 2004) for shader.dll and
  xmodel.dll, the DirectX 9.0c SDK (December 2004) headers and the NVIDIA DDS Utilities 7.83 headers for light.dll and material.dll.
  The exact files and their hashes are listed in [build/README.md](build/README.md). Other versions do not give the same code.

## Build

```bat
python -I build\build.py --module all --vc7 <Vc7-folder> --sdk <SDK-folder> --dxsdk-summer2004 <folder> --dxsdk-dec2004 <folder> --nvdds <folder> --strict --identical
```

The build compiles each DLL's translation units, links it, and prints the SHA-256 of the result next to the recorded release hash.
It never runs or loads what it builds. Add `--original C:\path\to\<module>.dll` with `--module <module>` to get a byte and section
comparison with your own copy if a result differs. All options are in [build/README.md](build/README.md).

## Binaries

This repository contains no DLLs. If you just need the converters, use the official Call of Duty 2 mod tools.

## How the match is established

Each function is compiled with the original compiler and measured flags. Its instruction bytes, relocation targets, jump tables and
C++ exception-handling contributions must agree with the original. The complete linked image is then compared byte for byte,
including headers, data, imports, relocations and padding. The per-function checks used private tooling; the standalone build needs
only the source in `src/` and the manifests in `build/sources/`.

## Repository layout

```
src/        the reconstruction (deffiles/<plugin>/, deffiles/shared/, deffiles/converters/, deffiles/universal/, common/,
            code/game/, libs/jpeg6b_cod2/, libs/nvdxt/, thirdparty/nvdxt_reconstructed/)
build/      build.py, build.bat, stamp_meta.py, tools/, sources/<plugin>.json, README.md
docs/       known differences, notes on what is proven and what is a choice
COPYING     GPLv3 with id Software's additional terms
THIRD_PARTY_NOTICES.md
```

## License

GPL-3.0-or-later with the additional terms id Software applied to its Wolfenstein source releases: see [COPYING](COPYING). Files that
descend from the Quake III Arena source keep their original headers (GPL version 2 or, at your option, any later version), which is used
here under version 3. The Independent JPEG Group's library and the NVIDIA texture-tool code are under their own terms; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- Reconstruction by Jane.
- Published by Rose.

Evidence and sources:

- id Software: Quake III Arena and the Return to Castle Wolfenstein and Wolfenstein: Enemy Territory source releases, the base of
  the shared math, string, parsing and command libraries.
- The Independent JPEG Group: libjpeg 6b.
- NVIDIA: the NVIDIA SDK image library and the DDS Utilities 7.83 headers; Paul Heckbert's zoom and filter code and Xiaolin Wu's
  colour quantizer, on which the texture tools are built.
- The Call of Duty (2003) and United Offensive (2004) releases of the same converter plugins, and the later releases in the World at
  War and Black Ops mod tools, which show the earlier and later state of the same files.
- Function and variable names come from strings in the binaries, the published sources above and the symbol tables, link maps and
  debug information of other builds of the same game family, wherever the compiled image agrees; the rest are descriptive.

## Ports

This repository is the byte-identical reference build and stays that way. Ports to x64, to modern compilers or to other platforms
are welcome as forks; the hope is that someone takes this on.
