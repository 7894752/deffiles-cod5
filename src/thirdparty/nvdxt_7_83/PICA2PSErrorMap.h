/* Win32 layout and constants used by nvDXT's copy of the public Adobe
 * Photoshop SDK PICA2PSErrorMap.h.
 * OSType is an unsigned 32-bit code, OSErr a signed 16-bit result.
 * The original static array gives each including translation unit its own copy.
 */
#ifndef PICA2PSERRORMAP_H
#define PICA2PSERRORMAP_H

struct SPErrorMapEntry
{
    unsigned long suitePeaErrorCode;
    short photoshopErrorCode;
};

static SPErrorMapEntry spErrorMap[] =
{
    { '!Acq', -1 },
    { '!Rel', -1 },
    { 'AlRl', -1 },
    { 'AdEx', -1 },
    { 'BdAL', -1 },
    { '!Now', -1 },
    { '!Nbl', -1 },
    { 0xffffff6cUL, -1 },
    { 'BkRg', -1 },
    { 'TAdd', -1 },
    { 'BFIt', -1 },
    { 'TIni', -1 },
    { 'H!St', -1 },
    { 'NSPP', -1 },
    { 'AISC', -1 },
    { '?Adp', -1 },
    { 'PiLI', -1 },
    { 'PiH0', -30900 },
    { 'AdHo', -1 },
    { 'P!Fd', -30900 },
    { 'CPPL', -1 },
    { 'BPrI', -1 },
    { 'S!Fd', -30900 },
    { 'SExi', -1 },
    { 'SRel', -1 },
    { 'SLIt', -1 },
    { 'SIVs', -1 },
    { '!Hlp', -1 },
    { '!MEM', -108 },
    { 'PARM', -50 },
    { '!IMP', -30900 },
    { 'CANT', -30901 },
    { 'STOP', -128 },
    { 0, 0 },
};

#endif
