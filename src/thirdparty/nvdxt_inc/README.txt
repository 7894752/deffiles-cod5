NVIDIA DDS Utilities headers (dds/) as used by the light and material converters.

The converters were linked with a pre-release nvDXT library from June 2005, older than the
public 7.83 package (2005-06-29) whose headers are on the include path after this folder.
The three headers here differ from the 7.83 text:

dds/nvdxt_options.h  CompressionOptions in the June 2005 layout: nvNormalMap has five flags
                     (no bInvertZ), SetDefaultOptions sets fadeAmount to 0, the bDXT5NormalMap
                     flag follows bSwapRGB, and paletteSize, inputScale, inputBias and
                     bCalcLuminance are not present (sizeof 0x5d4). The layout is read from
                     the code of light.dll; this file is a reconstruction, not an NVIDIA file.
                     All other text, including the never-called GetDXTCVersion, is the 7.83 text.
dds/tVector.h        the 7.83 text with nvMatrix::tvallocate defined inline after the class
                     definitions (reconstruction of the June 2005 placement).
dds/ddsTypes.h       the 7.83 text with the June 2005 normal-map filter numbering
                     (kFilterDuDv = 1043, kFilter7x7 = 1044, kFilter9x9 = 1045).

The other dds/ and dxtlib/ headers come from the public 7.83 package.
