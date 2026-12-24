#ifndef LEVEL_H
#define LEVEL_H

struct dmaterial_t
{
    char material[64];
    int surfaceFlags;
    int contentFlags;
};

struct Lump
{
    unsigned length;
    unsigned offset;
};

struct Chunk
{
    unsigned type;
    unsigned length;
};

struct TechniqueSetInfo
{
    const char *name;
    const char *prefix;
    const char *layeredPrefix;
    const char *layerName;
};

enum
{
    BSP_IDENT = 0x50534249,
    MIN_MATERIAL_HEADER_SIZE = 40,
    MATERIAL_TECHNIQUE_SET_OFFSET = 52,
    MAX_TECHNIQUE_SET_NAME = 256
};

int I_strcmp(const char *first, const char *second);

static const TechniqueSetInfo techniqueSets[] =
{
    {"l_sm_a0c0", "l_sm_", "l_[hsm|sm]_", "a0c0"},
    {"l_sm_a0c0d0", "l_sm_", "l_[hsm|sm]_", "a0c0d0"},
    {"l_sm_a0c0d0n0", "l_sm_", "l_[hsm|sm]_", "a0c0d0n0"},
    {"l_sm_a0c0d0n0s0", "l_sm_", "l_[hsm|sm]_", "a0c0d0n0s0"},
    {"l_sm_a0c0d0s0", "l_sm_", "l_[hsm|sm]_", "a0c0d0s0"},
    {"l_sm_a0c0n0", "l_sm_", "l_[hsm|sm]_", "a0c0n0"},
    {"l_sm_a0c0n0s0", "l_sm_", "l_[hsm|sm]_", "a0c0n0s0"},
    {"l_sm_a0c0s0", "l_sm_", "l_[hsm|sm]_", "a0c0s0"},
    {"l_sm_b0c0", "l_sm_", "l_[hsm|sm]_", "b0c0"},
    {"l_sm_b0c0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0_sco"},
    {"l_sm_b0c0d0", "l_sm_", "l_[hsm|sm]_", "b0c0d0"},
    {"l_sm_b0c0d0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0d0_sco"},
    {"l_sm_b0c0d0n0", "l_sm_", "l_[hsm|sm]_", "b0c0d0n0"},
    {"l_sm_b0c0d0n0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0d0n0_sco"},
    {"l_sm_b0c0d0n0s0", "l_sm_", "l_[hsm|sm]_", "b0c0d0n0s0"},
    {"l_sm_b0c0d0n0s0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0d0n0s0_sco"},
    {"l_sm_b0c0d0s0", "l_sm_", "l_[hsm|sm]_", "b0c0d0s0"},
    {"l_sm_b0c0d0s0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0d0s0_sco"},
    {"l_sm_b0c0n0", "l_sm_", "l_[hsm|sm]_", "b0c0n0"},
    {"l_sm_b0c0n0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0n0_sco"},
    {"l_sm_b0c0n0s0", "l_sm_", "l_[hsm|sm]_", "b0c0n0s0"},
    {"l_sm_b0c0n0s0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0n0s0_sco"},
    {"l_sm_b0c0s0", "l_sm_", "l_[hsm|sm]_", "b0c0s0"},
    {"l_sm_b0c0s0_sco", "l_sm_", "l_[hsm|sm]_", "b0c0s0_sco"},
    {"l_sm_r0c0", "l_sm_", "l_[hsm|sm]_", "r0c0"},
    {"l_sm_r0c0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0_sco"},
    {"l_sm_r0c0d0", "l_sm_", "l_[hsm|sm]_", "r0c0d0"},
    {"l_sm_r0c0d0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0d0_sco"},
    {"l_sm_r0c0d0n0", "l_sm_", "l_[hsm|sm]_", "r0c0d0n0"},
    {"l_sm_r0c0d0n0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0d0n0_sco"},
    {"l_sm_r0c0d0n0s0", "l_sm_", "l_[hsm|sm]_", "r0c0d0n0s0"},
    {"l_sm_r0c0d0n0s0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0d0n0s0_sco"},
    {"l_sm_r0c0d0s0", "l_sm_", "l_[hsm|sm]_", "r0c0d0s0"},
    {"l_sm_r0c0d0s0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0d0s0_sco"},
    {"l_sm_r0c0n0", "l_sm_", "l_[hsm|sm]_", "r0c0n0"},
    {"l_sm_r0c0n0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0n0_sco"},
    {"l_sm_r0c0n0s0", "l_sm_", "l_[hsm|sm]_", "r0c0n0s0"},
    {"l_sm_r0c0n0s0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0n0s0_sco"},
    {"l_sm_r0c0s0", "l_sm_", "l_[hsm|sm]_", "r0c0s0"},
    {"l_sm_r0c0s0_sco", "l_sm_", "l_[hsm|sm]_", "r0c0s0_sco"},
    {"l_sm_t0c0", "l_sm_", "l_[hsm|sm]_", "t0c0"},
    {"l_sm_t0c0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0_sco"},
    {"l_sm_t0c0d0", "l_sm_", "l_[hsm|sm]_", "t0c0d0"},
    {"l_sm_t0c0d0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0d0_sco"},
    {"l_sm_t0c0d0n0", "l_sm_", "l_[hsm|sm]_", "t0c0d0n0"},
    {"l_sm_t0c0d0n0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0d0n0_sco"},
    {"l_sm_t0c0d0n0s0", "l_sm_", "l_[hsm|sm]_", "t0c0d0n0s0"},
    {"l_sm_t0c0d0n0s0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0d0n0s0_sco"},
    {"l_sm_t0c0d0s0", "l_sm_", "l_[hsm|sm]_", "t0c0d0s0"},
    {"l_sm_t0c0d0s0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0d0s0_sco"},
    {"l_sm_t0c0n0", "l_sm_", "l_[hsm|sm]_", "t0c0n0"},
    {"l_sm_t0c0n0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0n0_sco"},
    {"l_sm_t0c0n0s0", "l_sm_", "l_[hsm|sm]_", "t0c0n0s0"},
    {"l_sm_t0c0n0s0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0n0s0_sco"},
    {"l_sm_t0c0s0", "l_sm_", "l_[hsm|sm]_", "t0c0s0"},
    {"l_sm_t0c0s0_sco", "l_sm_", "l_[hsm|sm]_", "t0c0s0_sco"},
    {"unlit_multiply", NULL, NULL, "m0c0"},
};

#endif
