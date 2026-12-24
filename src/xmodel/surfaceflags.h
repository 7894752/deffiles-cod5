/* Surface parameter names and collision/material flags. */
#ifndef CONVERTER_SURFACEFLAGS_H
#define CONVERTER_SURFACEFLAGS_H

typedef struct infoParm_t {
    const char *name;
    int clearSolid;
    int surfaceFlags;
    int contents;
    int toolFlags;
} infoParm_t;
extern "C" infoParm_t infoParms[];

int Com_SurfaceTypeFromName( const char *name );
const char *Com_SurfaceTypeToName( int iTypeIndex );
#endif
