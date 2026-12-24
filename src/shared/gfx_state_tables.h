/*
===========================================================================
Direct3D render-state mappings from gfx_d3d/r_setstate_d3d.h.
===========================================================================
*/
#ifndef GFX_STATE_TABLES_H
#define GFX_STATE_TABLES_H

#include <d3d9.h>

typedef IDirect3DDevice9 D3DDevice;

/*
Dead-code reconstruction (not original source).
The six render-state mapping tables of gfx_d3d/r_setstate_d3d.h and the
inline R_HW functions that index them.

The table names, element types, indexing and bit masks follow the Xbox 360
build of the engine, whose symbols and code name and index every table.
The PC Direct3D9 SetRenderState calls below are the PC equivalents of its
render-state writes; the original PC header text is not available.

The image utilities include this header, so the converter DLLs contain the
tables.
*/

enum {
    GFXS0_SRCBLEND_RGB_SHIFT = 0,
    GFXS0_SRCBLEND_RGB_MASK = 0x0000000F,
    GFXS0_DSTBLEND_RGB_SHIFT = 4,
    GFXS0_DSTBLEND_RGB_MASK = 0x000000F0,
    GFXS0_BLENDOP_RGB_SHIFT = 8,
    GFXS0_BLENDOP_RGB_MASK = 0x00000700,
    GFXS0_BLEND_RGB_MASK = 0x000007FF,
    GFXS0_CULL_SHIFT = 14,
    GFXS0_CULL_MASK = 0x0000C000,
    GFXS0_SRCBLEND_ALPHA_SHIFT = 16,
    GFXS0_SRCBLEND_ALPHA_MASK = 0x000F0000,
    GFXS0_DSTBLEND_ALPHA_SHIFT = 20,
    GFXS0_DSTBLEND_ALPHA_MASK = 0x00F00000,
    GFXS0_BLENDOP_ALPHA_SHIFT = 24,
    GFXS0_BLENDOP_ALPHA_MASK = 0x07000000,
    GFXS0_BLEND_ALPHA_MASK = 0x07FF0000,
    GFXS1_DEPTHTEST_SHIFT = 2,
    GFXS1_DEPTHTEST_MASK = 0x0000000C
};

static const unsigned long s_cullTable[4] = {
    0, D3DCULL_NONE, D3DCULL_CCW, D3DCULL_CW
};
static const unsigned long s_blendTable[11] = {
    0, D3DBLEND_ZERO, D3DBLEND_ONE, D3DBLEND_SRCCOLOR,
    D3DBLEND_INVSRCCOLOR, D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA,
    D3DBLEND_DESTALPHA, D3DBLEND_INVDESTALPHA, D3DBLEND_DESTCOLOR,
    D3DBLEND_INVDESTCOLOR
};
static const unsigned long s_blendOpTable[6] = {
    0, D3DBLENDOP_ADD, D3DBLENDOP_SUBTRACT, D3DBLENDOP_REVSUBTRACT,
    D3DBLENDOP_MIN, D3DBLENDOP_MAX
};
static const unsigned long s_depthTestTable[4] = {
    D3DCMP_ALWAYS, D3DCMP_LESS, D3DCMP_EQUAL, D3DCMP_LESSEQUAL
};
static const unsigned long s_stencilOpTable[8] = {
    D3DSTENCILOP_KEEP, D3DSTENCILOP_ZERO, D3DSTENCILOP_REPLACE,
    D3DSTENCILOP_INCRSAT, D3DSTENCILOP_DECRSAT, D3DSTENCILOP_INVERT,
    D3DSTENCILOP_INCR, D3DSTENCILOP_DECR
};
static const unsigned long s_stencilFuncTable[8] = {
    D3DCMP_NEVER, D3DCMP_LESS, D3DCMP_EQUAL, D3DCMP_LESSEQUAL,
    D3DCMP_GREATER, D3DCMP_NOTEQUAL, D3DCMP_GREATEREQUAL, D3DCMP_ALWAYS
};

inline void R_HW_SetCullFace( D3DDevice *context, unsigned int stateBits0 ) {
    context->SetRenderState( D3DRS_CULLMODE,
        s_cullTable[(stateBits0 & GFXS0_CULL_MASK) >> GFXS0_CULL_SHIFT] );
}

inline void R_HW_SetBlend( D3DDevice *context, bool blendWasEnabled,
                          unsigned int changedBits, unsigned int stateBits0 ) {
    if ( !(stateBits0 & GFXS0_BLENDOP_RGB_MASK) ) {
        if ( blendWasEnabled )
            context->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE );
        return;
    }
    if ( !blendWasEnabled )
        context->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
    if ( changedBits & GFXS0_BLEND_RGB_MASK ) {
        context->SetRenderState( D3DRS_SRCBLEND,
            s_blendTable[(stateBits0 & GFXS0_SRCBLEND_RGB_MASK) >> GFXS0_SRCBLEND_RGB_SHIFT] );
        context->SetRenderState( D3DRS_DESTBLEND,
            s_blendTable[(stateBits0 & GFXS0_DSTBLEND_RGB_MASK) >> GFXS0_DSTBLEND_RGB_SHIFT] );
        context->SetRenderState( D3DRS_BLENDOP,
            s_blendOpTable[(stateBits0 & GFXS0_BLENDOP_RGB_MASK) >> GFXS0_BLENDOP_RGB_SHIFT] );
    }
    if ( changedBits & GFXS0_BLEND_ALPHA_MASK ) {
        context->SetRenderState( D3DRS_SRCBLENDALPHA,
            s_blendTable[(stateBits0 & GFXS0_SRCBLEND_ALPHA_MASK) >> GFXS0_SRCBLEND_ALPHA_SHIFT] );
        context->SetRenderState( D3DRS_DESTBLENDALPHA,
            s_blendTable[(stateBits0 & GFXS0_DSTBLEND_ALPHA_MASK) >> GFXS0_DSTBLEND_ALPHA_SHIFT] );
        context->SetRenderState( D3DRS_BLENDOPALPHA,
            s_blendOpTable[(stateBits0 & GFXS0_BLENDOP_ALPHA_MASK) >> GFXS0_BLENDOP_ALPHA_SHIFT] );
    }
}

inline void R_HW_SetDepthTestFunction( D3DDevice *context, unsigned int stateBits1 ) {
    context->SetRenderState( D3DRS_ZFUNC,
        s_depthTestTable[(stateBits1 & GFXS1_DEPTHTEST_MASK) >> GFXS1_DEPTHTEST_SHIFT] );
}

inline void R_HW_SetFrontStencilOp( D3DDevice *context, unsigned int stencilOpPass,
                                  unsigned int stencilOpFail, unsigned int stencilOpZFail ) {
    context->SetRenderState( D3DRS_STENCILPASS, s_stencilOpTable[stencilOpPass] );
    context->SetRenderState( D3DRS_STENCILFAIL, s_stencilOpTable[stencilOpFail] );
    context->SetRenderState( D3DRS_STENCILZFAIL, s_stencilOpTable[stencilOpZFail] );
}

inline void R_HW_SetBackStencilOp( D3DDevice *context, unsigned int stencilOpPass,
                                 unsigned int stencilOpFail, unsigned int stencilOpZFail ) {
    context->SetRenderState( D3DRS_CCW_STENCILPASS, s_stencilOpTable[stencilOpPass] );
    context->SetRenderState( D3DRS_CCW_STENCILFAIL, s_stencilOpTable[stencilOpFail] );
    context->SetRenderState( D3DRS_CCW_STENCILZFAIL, s_stencilOpTable[stencilOpZFail] );
}

inline void R_HW_SetFrontStencilFunc( D3DDevice *context, unsigned int stencilFunc ) {
    context->SetRenderState( D3DRS_STENCILFUNC, s_stencilFuncTable[stencilFunc] );
}

inline void R_HW_SetBackStencilFunc( D3DDevice *context, unsigned int stencilFunc ) {
    context->SetRenderState( D3DRS_CCW_STENCILFUNC, s_stencilFuncTable[stencilFunc] );
}

#endif
