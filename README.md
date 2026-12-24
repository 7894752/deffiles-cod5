# deffiles — Call of Duty: World at War Converter Plugins (Byte-Identical Source)

Compiles with Visual C++ 2005 SP1 (8.0) to the exact bytes of the fourteen converter DLLs that shipped with version 1.2 of the Call of
Duty: World at War mod tools, with the metadata stamp described below. The NVIDIA library inside two of them is compiled
with Visual C++ .NET 2003 (7.1), as in the original.

The converter plugins turn the asset manager's entries (`.gdf` data) into game files. They continue the Call of Duty 4 converters. The
source is written so that the original compilers reproduce the original machine code.

This project is not affiliated with or endorsed by Activision, Treyarch, Infinity Ward, id Software, ZeniMax, NVIDIA or Microsoft.
"Call of Duty" and "Quake" are trademarks of their respective owners and are used here only to describe what the code is.
No game data, no original binary and no Microsoft software is part of this repository.

## The plugins

| DLL | What it does |
|---|---|
| `xmodel.dll` | Builds models from exported model files: bones, LODs, surfaces, collision and physics data. |
| `xanim.dll` | Builds animations from exported animation files: bone parts, frames, notetracks and delta tracks. |
| `material.dll` | Builds materials and their images: techniques, TGA/JPEG/DDS loading, mipmaps, DXT compression (NVIDIA nvDXT), normal maps, wavelet compression. |
| `material_properties.dll` | Writes a material's properties record (surface flags and contents from its info parms) followed by a checksum of the entry's keys and values. |
| `light.dll` | Builds light definitions with their attenuation images. |
| `level.dll` | Reads a compiled `.d3dbsp` and writes the layered-material assets and the level's CSV variable file. |
| `textfactory.dll` | Expands text templates with symbols and expressions into game text files. |
| `weapon.dll` | Writes weapon definitions and registers their model, animation and effect dependencies. |
| `character.dll` | Writes a character script (`.gsc`) that sets the character's models and attaches parts to their tags. |
| `aitype.dll` | Writes an AI type script (`.gsc`) together with its level-editor entity definition. |
| `mptype.dll` | Writes a multiplayer type script (`.gsc`) that picks one of its characters at random. |
| `xmodelalias.dll` | Writes a model alias script (`.gsc`) that returns the list of models to choose from. |
| `configstringconvert.dll` | Writes an entry as a configstring file (`\key\value` pairs). |
| `defaultconvert.dll` | The converter for entries without their own plugin: writes the entry's keys and values to a text file. |

## Status

| DLL | Stamped SHA-256 (equal to the shipped DLL) |
|---|---|
| aitype.dll | `802a25b7e5049b80e64b4a51a0209c26529ec483461451766d1badb52fd9da06` |
| character.dll | `c1006004f7da833e46080505e35c20fcd89b65fd746da0969a6eb27f991227a9` |
| configstringconvert.dll | `424aff26db3a75eef530e7f802efa524f55181a24322ba0c785f0cfd0c32f46c` |
| defaultconvert.dll | `23ab879343b6be0b1df8a1acda5b2e1de3df7c41e0d0baafacc4f5cf09068bbe` |
| level.dll | `b660d5b11eaa96f3a9e3186ced6f8fa010efddab9fc7014f7646acd77902859b` |
| light.dll | `6e9404353631e410d39913047b582c6aacd2968397d692a6f9d0511cc69b5ba5` |
| material.dll | `f9af7e38829533b57041687c4406b13ea7e253aecd59cd474dde6d2ac862bcd9` |
| material_properties.dll | `782a56ccca07115b28deac96855b31fd945d1945c976c338bbbadb119f8c755b` |
| mptype.dll | `abcf036ad68d1334675023d904fb284f30df7f521372c14257298462f2037f88` |
| textfactory.dll | `c444af485a140998be6c6af34b3038dbae67a9bc6d2d1a2c562e29f3916ea5b9` |
| weapon.dll | `68cb4135a51f95767e612591f6c78963273e0ef488183be52667ff8bb480b5dc` |
| xanim.dll | `0e88a9fef2f10464616d49fb8a05da14f7cb5028988aa904a060d20d36c64563` |
| xmodel.dll | `0ea5154cd2ca5896efd6a0f75dbd2c009d295db4ab4e80877ac5284b0de36915` |
| xmodelalias.dll | `47e79d301e4c545c6654eb84824027e88247537393b2e858eccd50d1482f214f` |

- **14 of 14** DLLs link normally. The build also writes `<module>_stamped.dll`, a copy with the recorded timestamps (COFF header,
  export directory and debug directory) and debug GUID and age restored. Those copies are byte-identical to the originals. Code, data,
  imports, relocations, layout and the Rich header come from compilation and linking.
- Byte identity proves the compiled image, not the source text: where several spellings compile to the same bytes, the choice among
  them is not evidence about the original.

The fourteen DLLs were linked on 2009-03-13, but not from one revision of every file: the math, vector and parsing code, for example,
differs between plugins. Where a file compiles to the same code for every plugin that uses it, there is one copy; where the plugins
were built from different revisions, each keeps its own. Each plugin is compiled with `<NAME>_EXPORTS` defined (for example
`XMODEL_EXPORTS`); where one shared file was built slightly differently into different plugins, the difference is a conditional on that
define (the character limit of `mptype.dll`, the C linkage of the parser declarations in `level.dll` and `textfactory.dll`).

Functions that nothing calls are discarded by the linker. The original program had such functions, but their text is not known; where
the source contains one, it is a plausible reconstruction in the style of its file and is marked "Dead-code reconstruction (not
original source)". They matter for the link: which of several functions with equal code survives (`/OPT:ICF`) depends on the whole set
of functions in the objects. `light.dll` and `material.dll` need 17 of them, in their own files and in the shared image, file buffer
and parser files, to give the original's choices. Hand-written assembly is used only where the original has it: the stack walk of the
assertion handler, the biased x87 rounding helpers, `fsincos`, the `int 3` breakpoint helper, `rdtsc` profiling and the Quake III
memory routines.

## Requirements

- Windows and Python 3.9 or later (standard library only).
- Visual C++ 2005 SP1 (`cl.exe` 14.00.50727.762, with `mt.exe`) and the Windows Server 2003 R2 Platform SDK. `light.dll` and
  `material.dll` also contain NVIDIA's library, which was compiled with Visual C++ .NET 2003 (`cl.exe` 13.10.3077). The DirectX SDKs
  and NVIDIA headers are needed only by the modules in the table below.
- `build/toolchains.json` records the SHA-256 of every compiler, linker, librarian, manifest tool, CRT and import library file; the
  build stops if one of them differs. Other versions compile, but give different code, imports or Rich headers. The SDK packages only
  need to be extracted, not installed; only headers and the listed libraries are read.

| Option | Variable | Folder | Used by |
|---|---|---|---|
| `--vc71` | `DEFFILES_VC71` | `Vc7` of Visual C++ .NET 2003: `bin/` (`cl.exe`, `link.exe`, `lib.exe`), `include/`, `lib/` | nvDXT objects of `light.dll` and `material.dll` |
| `--sdk71` | `DEFFILES_SDK71` | Platform SDK headers in `include/` and the import libraries in `lib/` listed in `build/toolchains.json` | nvDXT objects of `light.dll` and `material.dll` |
| `--vc8` | `DEFFILES_VC8` | VC folder of Visual C++ 2005 SP1: `bin/` (`cl.exe`, `link.exe`, `lib.exe`, `mt.exe`), `include/`, `lib/`, with `../Common7/IDE` | all plugins |
| `--sdk8` | `DEFFILES_SDK8` | Microsoft Platform SDK for Windows Server 2003 R2 (March 2006): `Include/`, `Lib/` | all plugins |
| `--dxsdk-dec2004` | `DEFFILES_DXSDK_DEC2004` | DirectX 9.0c SDK (December 2004): `Include/` | nvDXT objects of `light.dll` and `material.dll` |
| `--dxsdk-aug2007` | `DEFFILES_DXSDK_AUG2007` | DirectX SDK (August 2007): `Include/` | `light.dll`, `material.dll`, `material_properties.dll` |
| `--dxsdk-mar2008` | `DEFFILES_DXSDK_MAR2008` | DirectX SDK (March 2008): `Include/`, `Lib/x86/d3dx9.lib` (89,568 bytes, `1109b00c0be19c1310fb4f61835edc238356da7e96a208530c649b68a46ab9b7`) | `xmodel.dll` |
| `--nvdds` | `DEFFILES_NVDDS` | `LIBS` folder of NVIDIA DDS Utilities 7.83.0629.1500: `inc/` | `light.dll`, `material.dll` |
| `--originals` | `DEFFILES_ORIGINALS` | optional: your own copies of the original DLLs | comparison only |

## Build

```bat
python -I build\build.py --module all --vc71 <dir> --sdk71 <dir> --vc8 <dir> --sdk8 <dir> --dxsdk-dec2004 <dir> --dxsdk-aug2007 <dir> --dxsdk-mar2008 <dir> --nvdds <dir>
```

For each module the build compiles every translation unit listed in `build/sources/<module>.json` with its recorded flags, builds the
static libraries the manifest names, links the DLL into `build/out/<module>/` (or `--out <dir>/<module>`), embeds the side-by-side
manifest where the original has one, writes `<module>_stamped.dll` and prints its SHA-256 next to the original's with
`RESULT: IDENTICAL`. It never runs or loads what it builds. `--module <name>` builds one DLL (for example
`--module xmodelalias --vc8 <dir> --sdk8 <dir>`); `--originals <dir>` also prints the number of differing bytes of the raw and the
stamped DLL; `--only <obj>...` recompiles only the named objects. Every folder can also be given as an environment variable or in
`build/paths.local.json` (a JSON object with the variable names as keys); a module that needs a folder you did not give stops with the
name of the missing option.

## Binaries

This repository contains no DLLs. If you just need the converters, use the official World at War mod tools.

## How the match is established

Each function is compiled with the original compiler and measured flags. Its instruction bytes, relocation targets, jump tables and
C++ exception-handling contributions must agree with the original. The complete linked image is then compared byte for byte,
including headers, data, imports, relocations and padding. The per-function checks used private tooling; the standalone build needs
only the source in `src/` and the manifests in `build/sources/`.

## Repository layout

```
src/        the reconstruction (<plugin>/ the files of one plugin; shared/ common/ universal/ engine/ code compiled into several
            plugins: assertion handling, converter utilities, rounding helpers, script parsing and expression evaluation, engine math;
            xconverter/ parser and model headers of xmodel.dll and xanim.dll; material_common/ image and material code of material.dll
            and light.dll; thirdparty/ jpeg-6b, nvDXT, NVIDIA headers, RSA MD4)
build/      build.py, toolchains.json, sources/<module>.json
COPYING     GPLv3 with id Software's additional terms
THIRD_PARTY_NOTICES.md
```

## License

GPL-3.0-or-later with the additional terms id Software applied to its Wolfenstein source releases: see [COPYING](COPYING). Files that
descend from the Quake III Arena source keep their original headers (GPL version 2 or, at your option, any later version), which is used
here under version 3. The Independent JPEG Group's library, the NVIDIA texture-tool code and the RSA MD4 code are under their own terms;
see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- Reconstruction by Jane.
- Published by Rose.

Evidence and sources:

- id Software: the Quake III Arena source release, the base of the shared math, string, parsing and command libraries.
- The Independent JPEG Group: libjpeg 6b.
- NVIDIA: the NVIDIA SDK image library and the DDS Utilities 7.83 headers; Paul Heckbert's zoom and filter code and Xiaolin Wu's
  colour quantizer, on which the texture tools are built.
- The Call of Duty, United Offensive, Call of Duty 2 and Call of Duty 4 releases of the same converter plugins, which show the earlier
  state of the same files, and version 1.0 of the World at War mod tools.
- Function and variable names come from strings in the binaries, the published sources above and the symbol tables, link maps and
  debug information of other builds of the same game family, wherever the compiled image agrees; the rest are descriptive.

## Ports

This repository is the byte-identical reference build and stays that way. Ports to x64, to modern compilers or to other platforms
are welcome as forks; the hope is that someone takes this on.
