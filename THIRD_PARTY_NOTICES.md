# Third-party notices

The reconstruction as a whole is distributed under `COPYING` (GPL-3.0-or-later with id Software's additional terms).
The components below are included under their own terms. One of them carries terms that are narrower than the GPL; it is named
plainly below.

## id Software (Quake III Arena)

The parsing, shared and command-library files that descend from code published by id Software (`q_parse.cpp`, `q_shared.cpp`,
`cmdlib.cpp`, parts of `com_math.cpp` and others) keep their original headers (GNU GPL version 2 or, at your option, any later
version) and are used here under version 3. The id headers must not be removed. These reconstructed and adapted files are not an
original id Software or Infinity Ward source release.

## Independent JPEG Group, libjpeg 6b (`src/thirdparty/jpeg-6b`)

Copyright (C) 1991-1998, Thomas G. Lane. This software is based in part on the work of the Independent JPEG Group. The IJG licence is
in `src/thirdparty/jpeg-6b/README.ijg` (the release's README, "LEGAL ISSUES") and must be kept with redistributions; it requires that
changes to the original files are indicated. The files are the jpeg-6b release (`jpegsrc.v6b.tar.gz`); the changes made for the
converters (`jconfig.h`, `jmorecfg.h`, `jpeglib.h`, `jcapimin.c`, `jdapimin.c`, `jmemnobs.c`, `jerror.c`, `jdatasrc.c`) are listed in
`src/thirdparty/jpeg-6b/CHANGES.txt`. The library is compiled into `light.dll` and `material.dll`.

## NVIDIA texture tools (`src/thirdparty/nvdxt_7_83`, `src/thirdparty/nvdxt_inc`)

The light and material converters link NVIDIA's nvDXT texture library (DDS Utilities), which NVIDIA distributed only as a compiled
static library; both DLLs contain the same mid-2005 revision, which is close to the public 7.83 release. The files in
`src/thirdparty/nvdxt_7_83` are a source reconstruction of the parts of that library the DLLs contain, written to compile to the same
code. Where NVIDIA published source, it is the base text:

- `NVI_Image.*`, `NVI_Image32F.*`, `NVI_Convolution.*`, `NVI_NormalMapMaker32F.*`, `NV_Common.h`, `ulCommon.h`, `ulVec3.h` follow
  NVIDIA SDK source files and keep NVIDIA's header.
- `src/thirdparty/nvdxt_inc` holds three DDS Utilities headers changed to the layout of the linked revision; its README.txt lists the
  changes.

None of these files, and none of NVIDIA's packages, contains a licence that grants redistribution. They are kept here, with
NVIDIA's attribution, because the byte-identical result depends on this exact revision of the library. If NVIDIA objects, these files
will be removed; the light and material converters could then only be built with a user-supplied copy of the library.

The NVIDIA library itself is built on code by other authors:

- **Paul Heckbert, zoom (1988-1989).** `zoom.*`, `zoom_image.cpp`, `filt.*`, `window.*`, `scanline.*`, `zfloat.*`, `pic.h` and
  `simple.h`. `pic.h` carries the author's notice: "Copyright (c) 1989 Paul S. Heckbert. This source may be used for peaceful,
  nonprofit purposes only, unless under licence from the author. This notice should remain in the source." **This restriction is
  narrower than the GPL. These files are not offered under the GPL; their use is limited to what the author's notice permits.**
- **Xiaolin Wu, colour quantizer v.2** (Graphics Gems II, pp. 126-133). `wu.*`: "Free to distribute, comments and suggestions are
  appreciated."
- **Winston Chang, unsharp mask plug-in for the GIMP** (`unsharp.c` 0.10, 1999, GNU GPL). `funsharp.cpp` and `unsharp.cpp` port its
  convolution, lookup-table and blur routines.
- **Greg Ward, RGBE format.** `rgbe.cpp` contains the `float2rgbe` / `rgbe2float` packing routines of the public `rgbe.c`.
- **Adobe Photoshop SDK.** `PICA2PSErrorMap.h` carries the error codes and the Win32 type layout of the public Photoshop SDK header
  of that name, as nvDXT's copy used them.

## RSA Data Security, Inc. MD4 (`src/thirdparty/rsa_md4_1991_1992/md4.cpp`)

Derived from the RSA Data Security, Inc. MD4 Message-Digest Algorithm; the RSA licence text is kept in the files.

## Not included

No Microsoft software (compiler, linker, libraries, Platform SDK headers and import libraries), no DirectX SDK file, no
NVIDIA library or header apart from the files named above, and no part of the original DLLs is distributed here. Each
`build/sources/<module>.json` records the original's SHA-256 and link metadata (timestamps and, where present, debug GUID and age),
which are constants, not code. The Microsoft, DirectX and NVIDIA files must be supplied separately under their own licences.
