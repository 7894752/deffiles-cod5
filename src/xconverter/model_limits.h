/* Distributed under the terms in COPYING (GPL version 3 or later, with id Software's additional terms). */

#ifndef CONVERTER_MODEL_LIMITS_H
#define CONVERTER_MODEL_LIMITS_H

#define MAX_BONES 256
#define MAX_SKIN_LEN 2048
#define MAX_SKIN_OVERRIDE 64
#define MAX_CLASSIFICATION 64
#define MAX_VERT_BLENDS 16
#define MAX_SURF_TRIS 0x2000
#define MAX_SURFACES 256
#define MAX_BONE_CONTROLLERS 8
#define MAX_BONE_STABILIZERS 2
#define MODEL_NAME_LEN 64
#define MAX_LOD_NAME_LEN 1024
#define QUAT_BONE_ENTRY_SIZE 4096
#define QUAT_BONE_LIST_SIZE 256
#if defined( XMODEL_EXPORTS )
#define MODELSURF_MAX_VERTICES 32768
#define EQUAL_EPSILON 0.001f
enum { MODELTYPE_PIECES = 4 };
#endif

#endif
