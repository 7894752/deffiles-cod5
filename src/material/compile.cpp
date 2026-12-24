/* Material template compilation and raw material output. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <string>
#include <map>

#include "../material_common/material_properties.h"
#include "../material_common/image_assertive.h"
#include "../material_common/parser/parse.h"
#include "../material_common/utils.h"
#include "../common/round.h"
#include "../convert_value.h"
#include "../material_common/image.h"
#include "../material_common/filebuffer.h"
#include "surface_flags.h"
#include "../material_common/parser/parse_types.h"
#include "../material_common/parser/eval.h"
#include "../material_common/parser/parse_inline.h"
#include "../shared/threadlocal.h"
#include "../universal/com_math.h"

unsigned char Material_UsageForName( const char *usageName );
int Material_GetLocale( ConvertValue *cv );
void Material_Compile( FILE *fp, const char *text, ConvertValue *cv );

enum
{
	GFXS0_ATEST_DISABLE = 0x800,
	GFXS0_ATEST_GT_0 = 0x1000,
	GFXS0_ATEST_LT_128 = 0x2000,
	GFXS0_ATEST_GE_128 = 0x3000,
	GFXS0_CULL_NONE = 0x4000,
	GFXS0_CULL_BACK = 0x8000,
	GFXS0_CULL_FRONT = 0xC000,
	GFXS0_COLORWRITE_RGB = 0x8000000,
	GFXS0_COLORWRITE_ALPHA = 0x10000000
};

enum
{
	GFXS1_DEPTHWRITE = 0x1,
	GFXS1_DEPTHTEST_ALWAYS = 0x0,
	GFXS1_DEPTHTEST_DISABLE = 0x2,
	GFXS1_DEPTHTEST_LESS = 0x4,
	GFXS1_DEPTHTEST_EQUAL = 0x8,
	GFXS1_DEPTHTEST_LESSEQUAL = 0xC,
	GFXS1_POLYGON_OFFSET_0 = 0x0,
	GFXS1_POLYGON_OFFSET_1 = 0x10,
	GFXS1_POLYGON_OFFSET_2 = 0x20,
	GFXS1_STENCIL_FRONT_ENABLE = 0x40,
	GFXS1_STENCIL_BACK_ENABLE = 0x80
};

enum
{
	MTL_GAMEFLAG_ALLOC_LIGHTMAP = 0x2,
	MTL_GAMEFLAG_NO_MARKS = 0x4,
	MTL_GAMEFLAG_SKY = 0x8,
	MTL_GAMEFLAG_ALLOC_REFLECTION_PROBE = 0x10,
	MTL_GAMEFLAG_HDR_PORTAL = 0x20
};

enum
{
	MTL_TOOLFLAG_REFBLEND_MASK = 0x70,
	MTL_TOOLFLAG_CLAMP = 0x80,
	MTL_TOOLFLAG_FOR_MODEL = 0x200,
	MTL_TOOLFLAG_FOR_WORLD = 0x800,
	MTL_TOOLFLAG_HAS_EDITOR_MATERIAL = 0x1000
};

#define MAX_MATERIAL_LITERALS		128
#define MAX_MATERIAL_TEXTURES		128
#define MAX_COMPOSITE_CHANNELS		4
#define MAX_ASSET_REFERENCES		4096
#define MAX_ASSET_NAME				64
#define MAX_WAIT_THREADS			32

struct MaterialWater
{
	int M;
	float Lx;
	float Lz;
	float windvel;
	float amplitude;
	float winddir[2];
	GfxImage *image;
};

struct CompileTextureDef
{
	char *name;
	unsigned char samplerState;
	unsigned char semantic;
	int format;
	union
	{
		GfxImage *image;
		MaterialWater water;
	};
};

struct MaterialLiteral
{
	char *name;
	float value[4];
};

struct CompileMaterial
{
	GfxImage *refImage;
	short width;
	short height;
	unsigned char gameFlags;
	bool allocLightmapGiven;
	unsigned char usage;
	int locale;
	char sort;
	bool sortGiven;
	bool clamp;
	bool clampGiven;
	unsigned char textureAtlasRowCount;
	unsigned char textureAtlasColumnCount;
	bool textureAtlasGiven;
	float tessSize;
	bool tessSizeGiven;
	unsigned char cameraRegion;
	float maxDeformMove;
	MaterialProperties properties;
	char *techniqueSet;
	int literalCount;
	MaterialLiteral literals[MAX_MATERIAL_LITERALS];
	int textureCount;
	CompileTextureDef textures[MAX_MATERIAL_TEXTURES];
	unsigned int stateBits[2];
	bool alphaFuncGiven;
	bool blendFuncRgbGiven;
	bool blendFuncAlphaGiven;
	bool colorWriteGiven;
	bool cullFaceGiven;
	bool depthFuncGiven;
	bool depthWriteGiven;
	bool forModelGiven;
	bool forWorldGiven;
	bool hasEditorMaterialGiven;
	bool polygonOffsetGiven;
	bool stencilGiven;
	bool stencilOpGiven[2];
	bool stencilFuncGiven[2];
	int wiiFormat;
	bool wiiFormatGiven;
	int wiiMaxWidth;
	bool wiiMaxWidthGiven;
	int wiiMaxHeight;
	bool wiiMaxHeightGiven;
	int wiiMaxPixels;
	bool wiiMaxPixelsGiven;
};

struct CompileGlob
{
	CompileGlob() { cv = NULL; assetCount = 0; }

	ConvertValue *cv;
	CompileMaterial material;
	int assetCount;
	char assets[MAX_ASSET_REFERENCES][MAX_ASSET_NAME];
};

#include "../material_common/material_raw.h"

static ThreadLocal<CompileGlob> s_compile;
static std::map<std::string, DWORD> s_imageOwners;
static CriticalSection s_imageLock;

/*
=============
Material_SkipToToken
=============
*/
void Material_SkipToToken( Parse *parse, Token *token, int tokenType )
{
	assert( parse );
	assert( token );

	Parse_GetToken( parse, token, true );
	while ( token->type != tokenType )
	{
		if ( !token->type )
			throw Exception( va( "unexpected end of file" ) );
		Parse_GetToken( parse, token, true );
	}
}

/*
=============
Material_AddAsset
=============
*/
static const char *Material_AddAsset( const char *name )
{
	CompileGlob *compile;
	int assetIndex;

	compile = s_compile.Get();
	for ( assetIndex = 0; assetIndex < compile->assetCount; assetIndex++ )
	{
		if ( !strcmp( compile->assets[assetIndex], name ) )
			return compile->assets[assetIndex];
	}

	assert( assetIndex == compile->assetCount );
	if ( assetIndex >= ARRAY_COUNT( compile->assets ) )
		throw Exception( va( "more than %i asset references", ARRAY_COUNT( compile->assets ) ) );
	if ( strlen( name ) >= sizeof( compile->assets[0] ) )
		throw Exception( va( "asset name '%s' is too long (more than %i characters)", sizeof( compile->assets[0] ) - 1 ) );
	compile->assetCount++;
	strcpy( compile->assets[assetIndex], name );
	return compile->assets[assetIndex];
}

/*
=============
Material_AddAssetPath
=============
*/
static const char *Material_AddAssetPath( const char *path )
{
	const char *name;
	char lowerName[MAX_ASSET_NAME];

	name = Com_GetFilenameSubString( path );
	if ( strlen( name ) >= MAX_ASSET_NAME )
		throw Exception( va( "asset name '%s' is too long (more than %i characters)", MAX_ASSET_NAME - 1 ) );
	strcpy( lowerName, name );
	_strlwr( lowerName );
	return Material_AddAsset( lowerName );
}

/*
=============
Material_WriteAssetPath
=============
*/
static void Material_WriteAssetPath( FileBuffer *fbuf, const char *path )
{
	FileBuffer_WritePointer( fbuf, Material_AddAssetPath( path ) );
}

/*
=============
Material_WriteAsset
=============
*/
static void Material_WriteAsset( FileBuffer *fbuf, const char *name )
{
	FileBuffer_WritePointer( fbuf, Material_AddAsset( name ) );
}

/*
=============
Material_WriteImageName
=============
*/
static void Material_WriteImageName( const char *imagePath, FileBuffer *fbuf, char *imageName, int imageNameSize )
{
	const char *name;
	char *extension;
	int length;

	name = Com_GetFilenameSubString( imagePath );
	extension = FindExtension( (char *)name );
	if ( *extension )
	{
		extension--;
		assert( *extension == '.' );
	}
	length = extension - name;
	if ( length >= imageNameSize )
		throw Exception( va( "image name '%s' (minus extension) is longer than %i characters", name, imageNameSize - 1 ) );
	memcpy( imageName, name, length );
	imageName[length] = 0;
	Material_WriteAssetPath( fbuf, imageName );
}

/*
=============
Material_WriteLiteralTable
=============
*/
static void Material_WriteLiteralTable( FileBuffer *fbuf, const MaterialLiteral *literals, int literalCount )
{
	int literalIndex;

	for ( literalIndex = 0; literalIndex < literalCount; literalIndex++ )
	{
		Material_WriteAsset( fbuf, literals[literalIndex].name );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[0] );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[1] );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[2] );
		FileBuffer_WriteFloat( fbuf, literals[literalIndex].value[3] );
	}
}

/*
=============
Material_ParseAllocLightmap
=============
*/
static int Material_ParseAllocLightmap( Parser *parse, Token *token )
{
	int allocLightmap;

	assert( parse );
	assert( token );

	if ( s_compile->material.allocLightmapGiven )
		Parse_Error( &parse->m_info, "'allocLightmap' specified more than once" );
	s_compile->material.allocLightmapGiven = true;

	parse->ExpectTokenType( token, TOKEN_LPAREN );
	parse->EvalInteger( &allocLightmap );
	parse->ExpectTokenType( token, TOKEN_RPAREN );
	parse->ExpectTokenType( token, TOKEN_SEMICOLON );

	if ( allocLightmap )
		s_compile->material.gameFlags |= MTL_GAMEFLAG_ALLOC_LIGHTMAP;
	return 0;
}

/*
=============
Material_ParseAllocReflectionProbe
=============
*/
static int Material_ParseAllocReflectionProbe( Parser *parse, Token *token )
{
	assert( parse );
	assert( token );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	s_compile->material.gameFlags |= MTL_GAMEFLAG_ALLOC_REFLECTION_PROBE;
	return 0;
}

/*
=============
Material_ParseAlphaTest
=============
*/
static int Material_ParseAlphaTest( Parser *parse, Token *token )
{
	static const EnumName s_alphaTestNames[] =
	{
		{ "Always", GFXS0_ATEST_DISABLE },
		{ "GT0", GFXS0_ATEST_GT_0 },
		{ "LT128", GFXS0_ATEST_LT_128 },
		{ "GE128", GFXS0_ATEST_GE_128 },
	};
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile->material.alphaFuncGiven )
		Parse_Error( &parse->m_info, "'alphaFunc' specified more than once" );
	s_compile->material.alphaFuncGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( &parse->m_info, &name, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );

	s_compile->material.stateBits[0] |= StringToEnum( name.text, s_alphaTestNames, ARRAY_COUNT( s_alphaTestNames ), "unknown alphaFunc '%s'" );
	return 0;
}

/*
=============
Material_ParseBlendFunc
=============
*/
static void Material_ParseBlendFunc( Parse *parse, int *blendOp, Token *token, int *srcBlend, int *destBlend )
{
	static const EnumName s_blendOpNames[] =
	{
		{ "Disable", 0 },
		{ "Add", 1 },
		{ "Subtract", 2 },
		{ "RevSubtract", 3 },
		{ "Min", 4 },
		{ "Max", 5 },
	};
	static const EnumName s_blendNames[] =
	{
		{ "Zero", 1 },
		{ "One", 2 },
		{ "SrcColor", 3 },
		{ "InvSrcColor", 4 },
		{ "SrcAlpha", 5 },
		{ "InvSrcAlpha", 6 },
		{ "DestAlpha", 7 },
		{ "InvDestAlpha", 8 },
		{ "DestColor", 9 },
		{ "InvDestColor", 10 },
	};
	TokenBuffer<256> opName;
	TokenBuffer<256> srcName;
	TokenBuffer<256> destName;

	assert( parse );
	assert( token );

	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( parse, &opName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, &srcName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_COMMA );
	Parse_ExpectTokenType( parse, &destName, TOKEN_NAME );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );

	*blendOp = StringToEnum( opName.text, s_blendOpNames, ARRAY_COUNT( s_blendOpNames ), "unknown source blend op '%s'" );
	*srcBlend = StringToEnum( srcName.text, s_blendNames, ARRAY_COUNT( s_blendNames ), "unknown source blend '%s'" );
	*destBlend = StringToEnum( destName.text, s_blendNames, ARRAY_COUNT( s_blendNames ), "unknown destination blend '%s'" );
	if ( ( *blendOp == 1 || *blendOp == 2 ) && *srcBlend == 2 && *destBlend == 1 )
		*blendOp = 0;
}

/*
=============
Material_ParseSeparateAlphaBlendFunc
=============
*/
static int Material_ParseSeparateAlphaBlendFunc( Parser *parse, Token *token )
{
	int blendOp;
	int srcBlend;
	int destBlend;

	assert( parse );
	assert( token );

	if ( s_compile->material.blendFuncAlphaGiven )
		Parse_Error( &parse->m_info, "'blendFuncAlpha' specified more than once" );
	s_compile->material.blendFuncAlphaGiven = true;

	Material_ParseBlendFunc( &parse->m_info, &blendOp, token, &srcBlend, &destBlend );
	s_compile->material.stateBits[0] |= ( srcBlend | ( ( destBlend | ( blendOp << 4 ) ) << 4 ) ) << 16;
	return 0;
}

/*
=============
Material_ParseBlendFuncRgb
=============
*/
static int Material_ParseBlendFuncRgb( Parser *parse, Token *token )
{
	int blendOp;
	int srcBlend;
	int destBlend;

	assert( parse );
	assert( token );

	if ( s_compile->material.blendFuncRgbGiven )
		Parse_Error( &parse->m_info, "'blendFuncRgb' specified more than once" );
	s_compile->material.blendFuncRgbGiven = true;

	Material_ParseBlendFunc( &parse->m_info, &blendOp, token, &srcBlend, &destBlend );
	s_compile->material.stateBits[0] |= srcBlend | ( ( destBlend | ( blendOp << 4 ) ) << 4 );
	return 0;
}

/*
=============
Material_ParseClamp
=============
*/
static int Material_ParseClamp( Parser *parse, Token *token )
{
	int clamp;

	if ( s_compile->material.clampGiven )
		Parse_FatalError( &parse->m_info, "clamp already given" );
	s_compile->material.clampGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_EvalInteger( &parse->m_info, &clamp );
	s_compile->material.clamp = clamp != 0;
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseColorWrite
=============
*/
static int Material_ParseColorWrite( Parser *parse, Token *token )
{
	static const EnumName s_maskNames[] =
	{
		{ "Disable", 0 },
		{ "Enable", 1 },
	};
	TokenBuffer<256> redName;
	TokenBuffer<256> greenName;
	TokenBuffer<256> blueName;
	TokenBuffer<256> alphaName;
	int mask[4];

	assert( parse );
	assert( token );

	if ( s_compile->material.colorWriteGiven )
		Parse_Error( &parse->m_info, "'colorWrite' specified more than once" );
	s_compile->material.colorWriteGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( &parse->m_info, &redName, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_COMMA );
	Parse_ExpectTokenType( &parse->m_info, &greenName, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_COMMA );
	Parse_ExpectTokenType( &parse->m_info, &blueName, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_COMMA );
	Parse_ExpectTokenType( &parse->m_info, &alphaName, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );

	mask[0] = StringToEnum( redName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	mask[1] = StringToEnum( greenName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	mask[2] = StringToEnum( blueName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	mask[3] = StringToEnum( alphaName.text, s_maskNames, ARRAY_COUNT( s_maskNames ), "mode '%s' should be 'Enable' or 'Disable'" );
	if ( mask[0] != mask[1] || mask[0] != mask[2] )
		Parse_Error( &parse->m_info, "red, green, and blue masks must be the same" );
	if ( mask[0] )
		s_compile->material.stateBits[0] |= GFXS0_COLORWRITE_RGB;
	if ( mask[3] )
		s_compile->material.stateBits[0] |= GFXS0_COLORWRITE_ALPHA;
	return 0;
}

/*
=============
Material_ParseLiteral
=============
*/
static void Material_ParseLiteral( Parser *parse, float *literal )
{
	TokenBuffer<256> token;
	int type;
	int channelsSpecified;
	const char *expected = "'float1', 'float2', 'float3', 'float4', or a number";

	assert( parse );
	assert( literal );

	parse->m_info.evaluate = true;
	type = Parse_GetToken( &parse->m_info, &token, true );
	parse->m_info.evaluate = false;

	if ( type == TOKEN_NAME )
	{
		// a vector constructor: missing channels are 0 (alpha 1)
		literal[0] = 0.0f;
		literal[1] = 0.0f;
		literal[2] = 0.0f;
		channelsSpecified = 0;
		literal[3] = 1.0f;

		if ( !strcmp( token.text, "float1" ) )
			channelsSpecified = 1;
		else if ( !strcmp( token.text, "float2" ) )
			channelsSpecified = 2;
		else if ( !strcmp( token.text, "float3" ) )
			channelsSpecified = 3;
		else if ( !strcmp( token.text, "float4" ) )
			channelsSpecified = 4;
		else
		{
			parse->ErrorExpected( expected, token->text );
			sanityCheck( channelsSpecified );
		}
		parse->ReadVector( literal, channelsSpecified );
		return;
	}

	if ( type == TOKEN_FLOAT )
		literal[0] = token->floatValue;
	else if ( type == TOKEN_INTEGER )
		literal[0] = token->intValue;
	else
		parse->ErrorExpected( expected, token->text );
	literal[1] = literal[0];
	literal[2] = literal[0];
	literal[3] = literal[0];
}

/*
=============
Material_AddLiteral
=============
*/
static int Material_AddLiteral( Parser *parse, const char *name )
{
	TokenBuffer<256> token;
	int literalIndex;

	for ( literalIndex = 0; literalIndex < s_compile->material.literalCount; literalIndex++ )
	{
		if ( !_stricmp( name, s_compile->material.literals[literalIndex].name ) )
			Parse_Error( &parse->m_info, va( "Constant '%s' already specified", s_compile->material.literals[literalIndex].name ) );
	}
	if ( s_compile->material.literalCount == MAX_MATERIAL_LITERALS )
		Parse_Error( &parse->m_info, va( "Cannot have more than %i constants in a material", MAX_MATERIAL_LITERALS ) );

	Parse_ExpectTokenType( &parse->m_info, &token, TOKEN_ASSIGN );
	sanityCheck( literalIndex == s_compile->material.literalCount );
	s_compile->material.literals[literalIndex].name = _strdup( name );
	Material_ParseLiteral( parse, s_compile->material.literals[literalIndex].value );
	s_compile->material.literalCount++;
	Parse_ExpectTokenType( &parse->m_info, &token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseConstantTable
=============
*/
static int Material_ParseConstantTable( Parser *parse, Token *token )
{
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LBRACE );
	for ( ;; )
	{
		parse->GetToken( token );
		if ( token->type == TOKEN_RBRACE )
			break;
		if ( token->type != TOKEN_STRING )
			Parse_ErrorExpected( &parse->m_info, "a string or '}'", token->text );
		Material_AddLiteral( parse, token->text );
	}
	return 0;
}

/*
=============
Material_ParseCullFace
=============
*/
static int Material_ParseCullFace( Parser *parse, Token *token )
{
	static const EnumName s_cullFaceNames[] =
	{
		{ "None", GFXS0_CULL_NONE },
		{ "Back", GFXS0_CULL_BACK },
		{ "Front", GFXS0_CULL_FRONT },
	};
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile->material.cullFaceGiven )
		Parse_Error( &parse->m_info, "'cullFace' specified more than once" );
	s_compile->material.cullFaceGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( &parse->m_info, &name, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );

	s_compile->material.stateBits[0] |= StringToEnum( name.text, s_cullFaceNames, ARRAY_COUNT( s_cullFaceNames ), "unknown cull face '%s'" );
	return 0;
}

/*
=============
Material_ParseDepthFunc
=============
*/
static int Material_ParseDepthFunc( Parser *parse, Token *token )
{
	static const EnumName s_depthTestNames[] =
	{
		{ "Disable", GFXS1_DEPTHTEST_DISABLE },
		{ "Always", GFXS1_DEPTHTEST_ALWAYS },
		{ "Less", GFXS1_DEPTHTEST_LESS },
		{ "Equal", GFXS1_DEPTHTEST_EQUAL },
		{ "LessEqual", GFXS1_DEPTHTEST_LESSEQUAL },
	};
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile->material.depthFuncGiven )
		Parse_Error( &parse->m_info, "'depthFunc' specified more than once" );
	s_compile->material.depthFuncGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( &parse->m_info, &name, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );

	s_compile->material.stateBits[1] |= StringToEnum( name.text, s_depthTestNames, ARRAY_COUNT( s_depthTestNames ), "unknown depthFunc '%s'" );
	return 0;
}

/*
=============
Material_ParseDepthWrite
=============
*/
static int Material_ParseDepthWrite( Parser *parse, Token *token )
{
	static const EnumName s_depthWriteNames[] =
	{
		{ "Disable", 0 },
		{ "Enable", GFXS1_DEPTHWRITE },
	};
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile->material.depthWriteGiven )
		Parse_Error( &parse->m_info, "'depthWrite' specified more than once" );
	s_compile->material.depthWriteGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( &parse->m_info, &name, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );

	s_compile->material.stateBits[1] |= StringToEnum( name.text, s_depthWriteNames, ARRAY_COUNT( s_depthWriteNames ), "unknown depthWrite '%s'" );
	return 0;
}

/*
=============
Material_ParseFlag
=============
*/
static int Material_ParseFlag( Parser *parse, Token *token, const char *name, unsigned short flag, bool *given )
{
	int enabled;
	assert( parse );
	assert( token );
	if ( *given )
		Parse_Error( &parse->m_info, va( "'%s' specified more than once", name ) );
	*given = true;
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_EvalInteger( &parse->m_info, &enabled );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	if ( enabled )
		s_compile->material.properties.toolFlags |= flag;
	return 0;
}

/*
=============
Material_ParseForModel
=============
*/
static int Material_ParseForModel( Parser *parse, Token *token )
{
	return Material_ParseFlag( parse, token, "forModel", MTL_TOOLFLAG_FOR_MODEL, &s_compile->material.forModelGiven );
}

/*
=============
Material_ParseForWorld
=============
*/
static int Material_ParseForWorld( Parser *parse, Token *token )
{
	return Material_ParseFlag( parse, token, "forWorld", MTL_TOOLFLAG_FOR_WORLD, &s_compile->material.forWorldGiven );
}

/*
=============
Material_ParsePolygonOffset
=============
*/
static int Material_ParsePolygonOffset( Parser *parse, Token *token )
{
	int polygonOffset;

	assert( parse );
	assert( token );

	if ( s_compile->material.polygonOffsetGiven )
		Parse_Error( &parse->m_info, "'polygonOffset' specified more than once" );
	s_compile->material.polygonOffsetGiven = true;

	parse->ExpectTokenType( token, TOKEN_LPAREN );
	parse->ReadInteger( &polygonOffset );
	switch ( polygonOffset )
	{
	case 0:
		s_compile->material.stateBits[1] |= GFXS1_POLYGON_OFFSET_0;
		break;
	case 1:
		s_compile->material.stateBits[1] |= GFXS1_POLYGON_OFFSET_1;
		break;
	case 2:
		s_compile->material.stateBits[1] |= GFXS1_POLYGON_OFFSET_2;
		break;
	default:
		Parse_ErrorExpected( &parse->m_info, "0, 1, or 2", va( "%i", polygonOffset ) );
		break;
	}
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseRefBlend
=============
*/
static int Material_ParseRefBlend( Parser *parse, Token *token )
{
	static const EnumName s_refBlendNames[] =
	{
		{ "Opaque", 16 },
		{ "Blend", 32 },
		{ "GT0", 48 },
		{ "GE128", 64 },
		{ "LT128", 80 },
		{ "Add", 96 },
		{ "Multiply", 112 },
	};
	TokenBuffer<256> name;

	if ( s_compile->material.properties.toolFlags & MTL_TOOLFLAG_REFBLEND_MASK )
		Parse_FatalError( &parse->m_info, "material 'refBlend' already given" );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ReadString( &parse->m_info, &name );
	s_compile->material.properties.toolFlags |= StringToEnum( name.text, s_refBlendNames, ARRAY_COUNT( s_refBlendNames ), "unknown refBlend '%s'" );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_LoadImage
=============
*/
GfxImage *Material_LoadImage( const char *name, int mapType, bool imageDefFlagsValid, unsigned imageDefFlags, int imageFlags )
{
	const char *path;
	const char *extension;
	const char *platformPath;
	char platformName[264];

	assert( name );

	if ( !name[0] )
		throw Exception( va( "a required image is blank" ) );
	if ( name[0] == '$' )
		return Image_LoadBuiltinImage( name, mapType );
	path = Image_GetSourcePath( s_compile->cv, name );
	platformPath = FindPlatformSpecificFile( s_compile->cv->GetPlatformName(), path );
	if ( strcmp( platformPath, path ) )
	{
		extension = strrchr( name, '.' );
		if ( extension )
		{
			strncpy( platformName, name, extension - name );
			platformName[extension - name] = 0;
			strcat( platformName, "_" );
			strcat( platformName, s_compile->cv->GetPlatformName() );
			strcat( platformName, extension );
			name = platformName;
		}
	}
	return Image_Load( s_compile->cv, name, mapType, imageDefFlagsValid, imageDefFlags, imageFlags, s_compile->material.textureAtlasRowCount, s_compile->material.textureAtlasColumnCount );
}

/*
=============
Material_ParseRefImageForType
=============
*/
static int Material_ParseRefImageForType( Parser *parse, Token *token, int mapType )
{
	TokenBuffer<0x10000> name;
	char *space;
	GfxImage *image;

	if ( s_compile.Get()->material.width || s_compile.Get()->material.height )
		Parse_FatalError( &parse->m_info, "material size already given" );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	parse->ReadString( name );
	space = strchr( name->text, ' ' );
	if ( space )
		*space = 0;
	image = Material_LoadImage( name->text, mapType, false, 0, 0 );
	assert( image );
	assert( image->width > 0 );
	assert( image->height > 0 );
	s_compile.Get()->material.refImage = image;
	s_compile.Get()->material.width = image->width;
	s_compile.Get()->material.height = image->height;
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseRefCubeImage
=============
*/
static int Material_ParseRefCubeImage( Parser *parse, Token *token )
{
	return Material_ParseRefImageForType( parse, token, MAPTYPE_CUBE );
}

/*
=============
Material_ParseRefImage
=============
*/
static int Material_ParseRefImage( Parser *parse, Token *token )
{
	return Material_ParseRefImageForType( parse, token, MAPTYPE_2D );
}

/*
=============
Material_ParseHasEditorMaterial
=============
*/
static int Material_ParseHasEditorMaterial( Parser *parse, Token *token )
{
	return Material_ParseFlag( parse, token, "hasEditorMaterial", MTL_TOOLFLAG_HAS_EDITOR_MATERIAL, &s_compile->material.hasEditorMaterialGiven );
}

/*
=============
Material_ParseSort
=============
*/
static int Material_ParseSort( Parser *parse, Token *token )
{
	int sort;

	if ( s_compile->material.sortGiven )
		Parse_FatalError( &parse->m_info, "sort already given" );
	s_compile->material.sortGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_EvalInteger( &parse->m_info, &sort );
	if ( sort < 0 || sort > 63 )
		Parse_FatalError( &parse->m_info, va( "sort value %i not in range [0, 63]\n", sort ) );
	s_compile->material.sort = sort;
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseStencil
=============
*/
static int Material_ParseStencil( Parser *parse, Token *token )
{
	static const EnumName s_stencilNames[] =
	{
		{ "Disable", 0 },
		{ "OneSided", GFXS1_STENCIL_FRONT_ENABLE },
		{ "TwoSided", GFXS1_STENCIL_FRONT_ENABLE | GFXS1_STENCIL_BACK_ENABLE },
	};
	TokenBuffer<256> name;

	assert( parse );
	assert( token );

	if ( s_compile->material.stencilGiven )
		Parse_Error( &parse->m_info, "'stencil' specified more than once" );
	s_compile->material.stencilGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ExpectTokenType( &parse->m_info, &name, TOKEN_NAME );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );

	s_compile->material.stateBits[1] |= StringToEnum( name.text, s_stencilNames, ARRAY_COUNT( s_stencilNames ), "unknown stencil mode '%s'" );
	return 0;
}

/*
=============
Material_StencilSide
=============
*/
static int Material_StencilSide( Parse *parse, Token *token )
{
	static const EnumName s_stencilSideNames[] =
	{
		{ "Front", 0 },
		{ "Back", 1 },
	};
	Parse_ExpectTokenType( parse, token, TOKEN_NAME );
	return StringToEnum( token->text, s_stencilSideNames, ARRAY_COUNT( s_stencilSideNames ), "stencil side '%s' should be 'Front' or 'Back'" );
}

/*
=============
Material_ParseStencilFunc
=============
*/
static int Material_ParseStencilFunc( Parser *parse, Token *token )
{
	static const EnumName s_stencilFuncNames[] =
	{
		{ "Never", 0 },
		{ "Less", 1 },
		{ "Equal", 2 },
		{ "LessEqual", 3 },
		{ "Greater", 4 },
		{ "NotEqual", 5 },
		{ "GreaterEqual", 6 },
		{ "Always", 7 },
	};
	int funcShift[2] = { 17, 29 };
	int side;
	int func;

	assert( parse );
	assert( token );

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	side = Material_StencilSide( &parse->m_info, token );
	if ( s_compile->material.stencilFuncGiven[side] )
		Parse_Error( &parse->m_info, va( "'stencilFunc' already specified for side '%s'\n", token->text ) );
	s_compile->material.stencilFuncGiven[side] = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_COMMA );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_NAME );
	func = StringToEnum( token->text, s_stencilFuncNames, ARRAY_COUNT( s_stencilFuncNames ), "unknown stencil func '%s'" );
	s_compile->material.stateBits[1] |= func << funcShift[side];
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseStencilOp
=============
*/
static int Material_ParseStencilOp( Parser *parse, Token *token )
{
	static const EnumName s_stencilOpNames[] =
	{
		{ "Keep", 0 },
		{ "Zero", 1 },
		{ "Replace", 2 },
		{ "IncrSat", 3 },
		{ "DecrSat", 4 },
		{ "Invert", 5 },
		{ "Incr", 6 },
		{ "Decr", 7 },
	};
	int opShift[2][3] = { { 11, 14, 8 }, { 23, 26, 20 } };
	int side;
	int opIndex;
	int op;

	assert( parse );
	assert( token );

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	side = Material_StencilSide( &parse->m_info, token );
	if ( s_compile->material.stencilOpGiven[side] )
		Parse_Error( &parse->m_info, va( "'stencilOp' already specified for side '%s'\n", token->text ) );
	s_compile->material.stencilOpGiven[side] = true;

	for ( opIndex = 0; opIndex < 3; opIndex++ )
	{
		Parse_ExpectTokenType( &parse->m_info, token, TOKEN_COMMA );
		Parse_ExpectTokenType( &parse->m_info, token, TOKEN_NAME );
		op = StringToEnum( token->text, s_stencilOpNames, ARRAY_COUNT( s_stencilOpNames ), "unknown stencil op '%s'" );
		s_compile->material.stateBits[1] |= op << opShift[side][opIndex];
	}
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTechniqueSet
=============
*/
static int Material_ParseTechniqueSet( Parser *parse, Token *token )
{
	if ( s_compile->material.techniqueSet )
		Parse_Error( &parse->m_info, "techniqueSet already specified" );
	parse->ReadString( token );
	s_compile->material.techniqueSet = _strdup( token->text );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTessSize
=============
*/
static int Material_ParseTessSize( Parser *parse, Token *token )
{
	if ( s_compile->material.tessSizeGiven )
		parse->FatalError( "tessSize already given" );
	s_compile->material.tessSizeGiven = true;

	parse->ExpectTokenType( token, TOKEN_LPAREN );
	parse->EvalNumber( &s_compile->material.tessSize );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTextureAtlas
=============
*/
static int Material_ParseTextureAtlas( Parser *parse, Token *token )
{
	int textureAtlasRowCount;
	int textureAtlasColumnCount;

	if ( s_compile->material.textureAtlasGiven )
		Parse_FatalError( &parse->m_info, "textureAtlas already specified" );
	s_compile->material.textureAtlasGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_EvalInteger( &parse->m_info, &textureAtlasRowCount );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_COMMA );
	Parse_EvalInteger( &parse->m_info, &textureAtlasColumnCount );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );

	assertWithInt( textureAtlasRowCount > 0, textureAtlasRowCount );
	assertWithInt( textureAtlasColumnCount > 0, textureAtlasColumnCount );
	assertWithInt( textureAtlasRowCount <= 64, textureAtlasRowCount );
	assertWithInt( textureAtlasColumnCount <= 64, textureAtlasColumnCount );

	s_compile->material.textureAtlasRowCount = textureAtlasRowCount;
	s_compile->material.textureAtlasColumnCount = textureAtlasColumnCount;
	return 0;
}

/*
=============
Material_ParseWiiFormat
=============
*/
static int Material_ParseWiiFormat( Parser *parse, Token *token )
{
	static const EnumName s_wiiFormatNames[] =
	{
		{ "<auto>", -1 },
		{ "Intensity, 4-bit", 0 },
		{ "Intensity, 8-bit", 1 },
		{ "Intensity+Alpha, 4-bit", 2 },
		{ "Intensity+Alpha, 8-bit", 3 },
		{ "RGB565", 4 },
		{ "RGB5A3", 5 },
		{ "RGBA, 32-bit", 6 },
		{ "Indexed, 4-bit", 8 },
		{ "Indexed, 8-bit", 9 },
		{ "Compressed", 14 },
	};

	if ( s_compile->material.wiiFormatGiven )
		Parse_FatalError( &parse->m_info, "wiiFormat already given" );
	s_compile->material.wiiFormatGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ReadString( &parse->m_info, token );
	s_compile->material.wiiFormat = StringToEnum( token->text, s_wiiFormatNames, ARRAY_COUNT( s_wiiFormatNames ), "unknown format '%s'" );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseWiiMaxWidth
=============
*/
static int Material_ParseWiiMaxWidth( Parser *parse, Token *token )
{
	static const EnumName s_wiiMaxWidthNames[] =
	{
		{ "<default>", -1 },
		{ "<none>", 0 },
		{ "1024", 1024 },
		{ "512", 512 },
		{ "256", 256 },
		{ "128", 128 },
	};

	if ( s_compile->material.wiiMaxWidthGiven )
		Parse_FatalError( &parse->m_info, "wiiMaxWidth already given" );
	s_compile->material.wiiMaxWidthGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ReadString( &parse->m_info, token );
	s_compile->material.wiiMaxWidth = StringToEnum( token->text, s_wiiMaxWidthNames, ARRAY_COUNT( s_wiiMaxWidthNames ), "unknown width '%s'" );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseWiiMaxHeight
=============
*/
static int Material_ParseWiiMaxHeight( Parser *parse, Token *token )
{
	static const EnumName s_wiiMaxHeightNames[] =
	{
		{ "<default>", -1 },
		{ "<none>", 0 },
		{ "1024", 1024 },
		{ "512", 512 },
		{ "256", 256 },
		{ "128", 128 },
	};

	if ( s_compile->material.wiiMaxHeightGiven )
		Parse_FatalError( &parse->m_info, "wiiMaxHeight already given" );
	s_compile->material.wiiMaxHeightGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ReadString( &parse->m_info, token );
	s_compile->material.wiiMaxHeight = StringToEnum( token->text, s_wiiMaxHeightNames, ARRAY_COUNT( s_wiiMaxHeightNames ), "unknown height '%s'" );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseWiiMaxPixels
=============
*/
static int Material_ParseWiiMaxPixels( Parser *parse, Token *token )
{
	static const EnumName s_wiiMaxPixelsNames[] =
	{
		{ "<default>", -1 },
		{ "<none>", 0 },
		{ "2048 x 1024", 2048 * 1024 },
		{ "1024 x 1024", 1024 * 1024 },
		{ "1024 x 512", 1024 * 512 },
		{ "512 x 512", 512 * 512 },
		{ "512 x 256", 512 * 256 },
		{ "256 x 256", 256 * 256 },
		{ "256 x 128", 256 * 128 },
		{ "128 x 128", 128 * 128 },
	};

	if ( s_compile->material.wiiMaxPixelsGiven )
		Parse_FatalError( &parse->m_info, "wiiMaxPixels already given" );
	s_compile->material.wiiMaxPixelsGiven = true;

	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LPAREN );
	Parse_ReadString( &parse->m_info, token );
	s_compile->material.wiiMaxPixels = StringToEnum( token->text, s_wiiMaxPixelsNames, ARRAY_COUNT( s_wiiMaxPixelsNames ), "unknown pixel count '%s'" );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseImage
=============
*/
static GfxImage *Material_ParseImage( Parse *parse, CompileTextureDef *texdef, int mapType, unsigned imageDefFlags )
{
	TokenBuffer<256> token;
	TokenBuffer<256> tileName;
	TokenBuffer<256> filterName;
	TokenBuffer<0x10000> imageName;
	int noPicmip;
	GfxImage *image;

	Parse_ExpectTokenType( parse, &token, TOKEN_LPAREN );
	Parse_ReadString( parse, &tileName );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_ReadString( parse, &filterName );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_ReadString( parse, &imageName );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalInteger( parse, &noPicmip );
	Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );

	unsigned flags;

	memset( texdef, 0, sizeof( *texdef ) );
	texdef->samplerState = Image_SamplerStateFromStrings( tileName.text, filterName.text );
	flags = imageDefFlags;
	if ( noPicmip )
		flags |= IMGDEF_NOPICMIP;
	if ( !( texdef->samplerState & SAMPLER_MIPMAP_MASK ) )
		flags |= IMGDEF_NOMIPMAPS;
	if ( texdef->samplerState & SAMPLER_CLAMP_U )
		flags |= IMGDEF_CLAMP_U;
	if ( texdef->samplerState & SAMPLER_CLAMP_V )
		flags |= IMGDEF_CLAMP_V;
	image = Material_LoadImage( imageName.text, mapType, true, flags, 0 );
	texdef->image = image;
	if ( ( ( image->width - 1 ) & image->width ) || ( ( image->height - 1 ) & image->height ) || ( ( image->depth - 1 ) & image->depth ) )
	{
		if ( ~texdef->samplerState & SAMPLER_CLAMP_MASK )
			throw Exception( va( "non-power-of-2 image '%s' must use 'no tile'", image->name ) );
		if ( !( texdef->samplerState & ( SAMPLER_FILTER_MASK | SAMPLER_MIPMAP_MASK ) ) )
			texdef->samplerState = SAMPLER_FILTER_LINEAR;
		else if ( texdef->samplerState & SAMPLER_MIPMAP_MASK )
			throw Exception( va( "non-power-of-2 image '%s' must not use a filtering method that requires mipmaps", image->name ) );
	}
	return image;
}

/*
=============
Material_GetNormalMapFlags
=============
*/
static unsigned Material_GetNormalMapFlags( unsigned imageDefFlags )
{
	imageDefFlags |= IMGDEF_NORMALMAP;
	if ( s_compile->cv->GetValue( "useLegacyNormalEncoding" )->GetInteger() )
		imageDefFlags |= IMGDEF_LEGACY_NORMALS;
	return imageDefFlags;
}

/*
=============
Material_GetTextureImage
=============
*/
static GfxImage *Material_GetTextureImage( const CompileTextureDef *texdef )
{
	assert( texdef );
	assert( texdef->semantic != TS_WATER_MAP );
	return texdef->image;
}

/*
=============
Material_GetTextureName
=============
*/
static const char *Material_GetTextureName( const CompileTextureDef *texdef )
{
	return Material_GetTextureImage( texdef )->name;
}

/*
=============
Material_ParseWaterMap
=============
*/
static void Material_ParseWaterMap( Parse *parse, CompileTextureDef *texdef )
{
	TokenBuffer<256> token;
	int M;
	float Lx;
	float Lz;
	float windvel;
	float amplitude;
	float winddir[2];

	Parse_ExpectTokenType( parse, &token, TOKEN_LPAREN );
	Parse_EvalInteger( parse, &M );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &Lx );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &Lz );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &windvel );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &amplitude );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &winddir[0] );
	Parse_ExpectTokenType( parse, &token, TOKEN_COMMA );
	Parse_EvalNumber( parse, &winddir[1] );
	Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );

	if ( M > 128 )
		Parse_Error( parse, "Water Map Texture Width cannot be any greater than 128 pixels\n" );
	if ( M & ( M - 1 ) )
		Parse_Error( parse, "Water Map Texture Width must be a power of two\n" );
	Vec2Normalize( winddir );

	memset( texdef, 0, sizeof( *texdef ) );
	texdef->samplerState = Image_SamplerStateFromStrings( "tile both", "nomip bilinear" );
	texdef->format = IMG_FORMAT_BITMAP_RGBA;
	texdef->water.M = M;
	texdef->water.Lx = Lx;
	texdef->water.Lz = Lz;
	texdef->water.windvel = windvel;
	texdef->water.amplitude = amplitude;
	for ( int i = 0; i < 2; i++ )
		texdef->water.winddir[i] = winddir[i];
}

/*
=============
Material_ParseMapType
=============
*/
static bool Material_ParseMapType( Token *token, Parse *parse, CompileTextureDef *texdef, unsigned imageDefFlags )
{
	if ( !strcmp( token->text, "map" ) )
		Material_ParseImage( parse, texdef, MAPTYPE_2D, imageDefFlags );
	else if ( !strcmp( token->text, "normalMap" ) )
		Material_ParseImage( parse, texdef, MAPTYPE_2D, Material_GetNormalMapFlags( imageDefFlags ) );
	else if ( !strcmp( token->text, "cubemap" ) )
		Material_ParseImage( parse, texdef, MAPTYPE_CUBE, imageDefFlags );
	else if ( !strcmp( token->text, "volmap" ) )
		Material_ParseImage( parse, texdef, MAPTYPE_3D, imageDefFlags );
	else if ( !strcmp( token->text, "watermap" ) )
		Material_ParseWaterMap( parse, texdef );
	else
		return false;
	return true;
}

/*
=============
Material_ParseRemapNumber
=============
*/
static float Material_ParseRemapNumber( Parse *parse )
{
	TokenBuffer<256> token;
	float number;

	Parse_GetToken( parse, &token, true );
	if ( token.type == TOKEN_INTEGER )
		return token.intValue;
	if ( token.type == TOKEN_FLOAT )
		return token.floatValue;
	if ( token.type == TOKEN_LPAREN )
	{
		Parse_EvalNumber( parse, &number );
		Parse_ExpectTokenType( parse, &token, TOKEN_RPAREN );
		return number;
	}
	Parse_ErrorExpected( parse, "a number or number expression inside ()", token.text );
	return 0.0f;
}

/*
=============
Material_BuildRemap
=============
*/
static void Material_BuildRemap( unsigned char *remap, float scale, float bias )
{
	int index;

	for ( index = 0; index < 256; index++ )
		remap[index] = min( 255, max( 0, RoundToInt( index * scale + bias ) ) );
}

/*
=============
Material_ParseImageChannel
=============
*/
static short Material_ParseImageChannel( Parser *parser, CompileTextureDef *texdef, unsigned imageDefFlags, unsigned char *remap )
{
	TokenBuffer<256> token;
	short chanIndex;
	float scale;
	float bias;

	assert( texdef );

	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_NAME );
	if ( !Material_ParseMapType( &token, &parser->m_info, texdef, imageDefFlags ) )
		Parse_ErrorExpected( &parser->m_info, "'map', etc.", token.text );

	Parse_GetToken( &parser->m_info, &token, true );
	chanIndex = -1;
	if ( token.type == TOKEN_DOT )
	{
		Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_NAME );
		if ( !_stricmp( token.text, "r" ) )
			chanIndex = 2;
		else if ( !_stricmp( token.text, "g" ) )
			chanIndex = 1;
		else if ( !_stricmp( token.text, "b" ) )
			chanIndex = 0;
		else if ( !_stricmp( token.text, "a" ) )
			chanIndex = 3;
		else
			parser->ErrorExpected( "one of 'r', 'g', 'b' or 'a'", token.text );
		Parse_GetToken( &parser->m_info, &token, true );
	}

	scale = 1.0f;
	if ( token.type == TOKEN_MULTIPLY )
	{
		scale = Material_ParseRemapNumber( &parser->m_info );
		Parse_GetToken( &parser->m_info, &token, true );
	}
	bias = 0.0f;
	if ( token.type == TOKEN_PLUS || token.type == TOKEN_ADD )
	{
		bias = Material_ParseRemapNumber( &parser->m_info );
		Parse_GetToken( &parser->m_info, &token, true );
	}
	Material_BuildRemap( remap, scale, bias );
	Parse_UngetToken( &parser->m_info );
	return chanIndex;
}

/*
=============
Material_ParseComposite
=============
*/
static GfxImage *Material_ParseComposite( Parser *parser, CompileTextureDef *texdef, unsigned imageDefFlags )
{
	TokenBuffer<256> token;
	ImageComposite composite;
	CompileTextureDef channelDefs[MAX_COMPOSITE_CHANNELS];
	ImageChannel *channel;
	unsigned char samplerState;
	int channelIndex;
	int type;

	assert( texdef );

	composite.channelCount = 0;
	channel = &composite.channels[composite.channelCount];
	channel->chanIndex = Material_ParseImageChannel( parser, &channelDefs[composite.channelCount], imageDefFlags, channel->remap );
	composite.channelCount++;

	for ( type = Parse_GetToken( &parser->m_info, &token, true ); type != TOKEN_RPAREN; type = Parse_GetToken( &parser->m_info, &token, true ) )
	{
		if ( type != TOKEN_COMMA )
			Parse_ErrorExpected( &parser->m_info, "',' or ')'", token.text );
		if ( composite.channelCount >= ARRAY_COUNT( composite.channels ) )
			Parse_Error( &parser->m_info, va( "more than %i channels in composite image", ARRAY_COUNT( composite.channels ) ) );
		channel = &composite.channels[composite.channelCount];
		channel->chanIndex = Material_ParseImageChannel( parser, &channelDefs[composite.channelCount], imageDefFlags, channel->remap );
		composite.channelCount++;
	}

	assert( composite.channelCount >= 1 && composite.channelCount <= MAX_COMPOSITE_CHANNELS );

	samplerState = channelDefs[0].samplerState;
	for ( channelIndex = 0; channelIndex < composite.channelCount; channelIndex++ )
	{
		if ( channelDefs[channelIndex].samplerState != samplerState )
			throw Exception( va( "composite images %s and %s don't have the same sampler state", Material_GetTextureName( &channelDefs[0] ), Material_GetTextureName( &channelDefs[channelIndex] ) ) );
	}
	texdef->samplerState = samplerState;
	for ( channelIndex = 0; channelIndex < composite.channelCount; channelIndex++ )
		composite.channels[channelIndex].image = Material_GetTextureImage( &channelDefs[channelIndex] );
	texdef->image = Image_CreateComposite( s_compile->cv, &composite );
	return texdef->image;
}

/*
=============
Material_ParseTextureDef
=============
*/
static void Material_ParseTextureDef( Parser *parser, CompileTextureDef *texdef )
{
	static const EnumName s_semanticNames[] =
	{
		{ "2d", TS_2D },
		{ "function", TS_FUNCTION },
		{ "colorMap", TS_COLOR_MAP },
		{ "normalMap", TS_NORMAL_MAP },
		{ "specularMap", TS_SPECULAR_MAP },
		{ "waterMap", TS_WATER_MAP },
		{ "colorMap00", TS_COLOR0_MAP },
		{ "colorMap01", TS_COLOR1_MAP },
		{ "colorMap02", TS_COLOR2_MAP },
		{ "colorMap03", TS_COLOR3_MAP },
		{ "colorMap04", TS_COLOR4_MAP },
		{ "colorMap05", TS_COLOR5_MAP },
		{ "colorMap06", TS_COLOR6_MAP },
		{ "colorMap07", TS_COLOR7_MAP },
		{ "colorMap08", TS_COLOR8_MAP },
		{ "colorMap09", TS_COLOR9_MAP },
		{ "colorMap10", TS_COLOR10_MAP },
		{ "colorMap11", TS_COLOR11_MAP },
		{ "colorMap12", TS_COLOR12_MAP },
		{ "colorMap13", TS_COLOR13_MAP },
		{ "colorMap14", TS_COLOR14_MAP },
		{ "colorMap15", TS_COLOR15_MAP },
	};
	TokenBuffer<256> token;
	unsigned imageDefFlags;

	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_NAME );
	imageDefFlags = 0;
	if ( !strcmp( token.text, "streamable" ) )
	{
		imageDefFlags = IMGDEF_STREAMING;
		Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_NAME );
		if ( !strcmp( token.text, "watermap" ) )
		{
			Parse_Error( &parser->m_info, "Cannot specify 'streamable' for 'watermap'." );
			imageDefFlags = 0;
		}
	}
	if ( !strcmp( token.text, "composite" ) )
	{
		Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_LPAREN );
		Material_ParseComposite( parser, texdef, imageDefFlags );
	}
	else if ( !Material_ParseMapType( &token, &parser->m_info, texdef, imageDefFlags ) )
	{
		Parse_ErrorExpected( &parser->m_info, "'streamable', 'composite', 'map', 'cubemap', 'volmap' or 'watermap'", token.text );
	}
	Parse_ReadString( &parser->m_info, &token );
	texdef->format = Image_FormatFromString( token.text );
	Parse_ExpectTokenType( &parser->m_info, &token, TOKEN_COLON );
	Parse_ReadString( &parser->m_info, &token );
	texdef->semantic = StringToEnum( token.text, s_semanticNames, ARRAY_COUNT( s_semanticNames ), "unknown texture semantic '%s'" );
}

/*
=============
Material_AddTexture
=============
*/
static int Material_AddTexture( Parser *parse, const char *name )
{
	TokenBuffer<256> token;
	int textureIndex;

	for ( textureIndex = 0; textureIndex < s_compile->material.textureCount; textureIndex++ )
	{
		if ( !_stricmp( name, s_compile->material.textures[textureIndex].name ) )
			parse->Error( va( "Texture '%s' already specified", s_compile->material.textures[textureIndex].name ) );
	}
	if ( s_compile->material.textureCount == MAX_MATERIAL_TEXTURES )
		parse->Error( va( "Cannot have more than %i textures in a material", MAX_MATERIAL_TEXTURES ) );

	Parse_ExpectTokenType( &parse->m_info, &token, TOKEN_ASSIGN );
	sanityCheck( textureIndex == s_compile->material.textureCount );
	Material_ParseTextureDef( parse, &s_compile.Get()->material.textures[textureIndex] );
	s_compile->material.textures[textureIndex].name = _strdup( name );
	s_compile->material.textureCount++;
	Parse_ExpectTokenType( &parse->m_info, &token, TOKEN_SEMICOLON );
	return 0;
}

/*
=============
Material_ParseTextureTable
=============
*/
static int Material_ParseTextureTable( Parser *parse, Token *token )
{
	Parse_ExpectTokenType( &parse->m_info, token, TOKEN_LBRACE );
	for ( ;; )
	{
		parse->GetToken( token );
		if ( token->type == TOKEN_RBRACE )
			break;
		if ( token->type != TOKEN_STRING )
			Parse_ErrorExpected( &parse->m_info, "a string or '}'", token->text );
		Material_AddTexture( parse, token->text );
	}
	return 0;
}

static const ParseKeyword s_keywords[] =
{
	{ "allocLightmap", Material_ParseAllocLightmap },
	{ "allocReflectionProbe", Material_ParseAllocReflectionProbe },
	{ "alphaTest", Material_ParseAlphaTest },
	{ "blendFunc", Material_ParseBlendFuncRgb },
	{ "clamp", Material_ParseClamp },
	{ "colorWrite", Material_ParseColorWrite },
	{ "constantTable", Material_ParseConstantTable },
	{ "cull", Material_ParseCullFace },
	{ "depthTest", Material_ParseDepthFunc },
	{ "depthWrite", Material_ParseDepthWrite },
	{ "forModel", Material_ParseForModel },
	{ "forWorld", Material_ParseForWorld },
	{ "hasEditorMaterial", Material_ParseHasEditorMaterial },
	{ "polygonOffset", Material_ParsePolygonOffset },
	{ "refBlend", Material_ParseRefBlend },
	{ "refCubeImage", Material_ParseRefCubeImage },
	{ "refImage", Material_ParseRefImage },
	{ "separateAlphaBlendFunc", Material_ParseSeparateAlphaBlendFunc },
	{ "sort", Material_ParseSort },
	{ "stencil", Material_ParseStencil },
	{ "stencilFunc", Material_ParseStencilFunc },
	{ "stencilOp", Material_ParseStencilOp },
	{ "techniqueSet", Material_ParseTechniqueSet },
	{ "tessSize", Material_ParseTessSize },
	{ "textureAtlas", Material_ParseTextureAtlas },
	{ "textureTable", Material_ParseTextureTable },
	{ "wiiFormat", Material_ParseWiiFormat },
	{ "wiiMaxHeight", Material_ParseWiiMaxHeight },
	{ "wiiMaxPixels", Material_ParseWiiMaxPixels },
	{ "wiiMaxWidth", Material_ParseWiiMaxWidth },
};

/*
=============
Material_ParseParenNumber
=============
*/
// Dead-code reconstruction (not original source)
void Material_ParseParenNumber( Parse *parse, Token *token, float *value )
{
	Parse_ExpectTokenType( parse, token, TOKEN_LPAREN );
	Parse_EvalNumber( parse, value );
	Parse_ExpectTokenType( parse, token, TOKEN_RPAREN );
	Parse_ExpectTokenType( parse, token, TOKEN_SEMICOLON );
}

/*
=============
Material_ParseKeyword
=============
*/
static bool Material_ParseKeyword( Parser *parse )
{
	TokenBuffer<256> token;

	if ( !parse->AtEnd() )
	{
		if ( parse->GetToken( token ) == TOKEN_NAME && !Parse_DispatchKeyword( parse, token, s_keywords, ARRAY_COUNT( s_keywords ) ) )
			return true;
		parse->UngetToken();
	}
	return false;
}

/*
=============
Material_WriteTexture
=============
*/
static void Material_WriteTexture( FileBuffer *fbuf, GfxImage *image, int format, unsigned char semantic )
{
	char imageName[MAX_ASSET_NAME];

	Material_WriteImageName( image->name, fbuf, imageName, sizeof( imageName ) );
	Image_Save( s_compile->cv, imageName, format, image, semantic );
}

/*
=============
Material_LockImages

Waits until no other converter thread is writing one of these images and
marks them as written by this thread.
=============
*/
static void Material_LockImages( const CompileTextureDef *textures, int textureCount )
{
	HANDLE threads[MAX_WAIT_THREADS];
	DWORD threadIds[MAX_WAIT_THREADS];
	int threadCount;
	int threadIndex;
	bool found;
	DWORD threadId;
	HANDLE thread;
	int textureIndex;
	const CompileTextureDef *texdef;
	std::map<std::string, DWORD>::iterator owner;

	for ( ;; )
	{
		s_imageLock.Enter();
		threadId = GetCurrentThreadId();
		threadCount = 0;
		for ( textureIndex = 0; textureIndex < textureCount; textureIndex++ )
		{
			texdef = &textures[textureIndex];
			if ( texdef->semantic == TS_WATER_MAP )
				continue;
			owner = s_imageOwners.find( texdef->image->name );
			if ( owner == s_imageOwners.end() )
			{
				s_imageOwners.insert( std::map<std::string, DWORD>::value_type( texdef->image->name, threadId ) );
			}
			else if ( owner->second != threadId )
			{
				thread = s_compile->cv->GetThreadHandle( owner->second );
				if ( thread )
				{
					found = false;
					for ( threadIndex = 0; threadIndex < threadCount; threadIndex++ )
					{
						if ( threads[threadIndex] == thread )
						{
							found = true;
							break;
						}
					}
					if ( !found )
					{
						threads[threadCount] = thread;
						threadIds[threadCount] = owner->second;
						threadCount++;
					}
				}
				else
				{
					s_imageOwners.erase( owner );
					s_imageOwners.insert( std::map<std::string, DWORD>::value_type( texdef->image->name, GetCurrentThreadId() ) );
				}
			}
		}
		s_imageLock.Leave();
		if ( !threadCount )
			break;
		WaitForMultipleObjects( threadCount, threads, TRUE, 30000 );
	}
}

/*
=============
Material_WriteTextureTable
=============
*/
static void Material_WriteTextureTable( FileBuffer *fbuf, CompileTextureDef *textures, int textureCount )
{
	int textureIndex;
	CompileTextureDef *texdef;
	int start;
	int end;
	std::map<std::string, DWORD>::iterator owner;

	Material_LockImages( textures, textureCount );

	for ( textureIndex = 0; textureIndex < textureCount; textureIndex++ )
	{
		texdef = &textures[textureIndex];
		start = fbuf->sizeUsed;
		Material_WriteAsset( fbuf, texdef->name );
		FileBuffer_WriteByte( fbuf, texdef->samplerState );
		FileBuffer_WriteByte( fbuf, texdef->semantic );
		FileBuffer_WriteByte( fbuf, 0 );
		FileBuffer_WriteByte( fbuf, 0 );
		if ( texdef->semantic == TS_WATER_MAP )
		{
			FileBuffer_WritePointer( fbuf, &texdef->water );
		}
		else
		{
			Material_WriteTexture( fbuf, texdef->image, texdef->format, texdef->semantic );
		}
		end = fbuf->sizeUsed;
		assertWithInt( end - start == sizeof( MaterialTextureDef ), end - start );
	}

	for ( textureIndex = 0; textureIndex < textureCount; textureIndex++ )
	{
		texdef = &textures[textureIndex];
		if ( texdef->semantic == TS_WATER_MAP )
		{
			FileBuffer_ResolvePointer( fbuf, &texdef->water );
			FileBuffer_WriteLong( fbuf, texdef->water.M );
			FileBuffer_WriteFloat( fbuf, texdef->water.Lx );
			FileBuffer_WriteFloat( fbuf, texdef->water.Lz );
			FileBuffer_WriteFloat( fbuf, texdef->water.windvel );
			FileBuffer_WriteFloat( fbuf, texdef->water.amplitude );
			FileBuffer_WriteFloats( fbuf, texdef->water.winddir, 2 );
			FileBuffer_WriteLong( fbuf, 0 );
		}
	}

	CriticalSectionLock lock( &s_imageLock );
	for ( textureIndex = 0; textureIndex < textureCount; textureIndex++ )
	{
		texdef = &textures[textureIndex];
		if ( texdef->semantic == TS_WATER_MAP )
			continue;
		owner = s_imageOwners.find( texdef->image->name );
		if ( owner != s_imageOwners.end() )
			s_imageOwners.erase( owner );
	}
}

/*
=============
Material_WriteAssetTable
=============
*/
static void Material_WriteAssetTable( FileBuffer *fbuf, const char (*assets)[MAX_ASSET_NAME], int assetCount )
{
	int assetIndex;
	for ( assetIndex = 0; assetIndex < assetCount; ++assetIndex )
	{
		FileBuffer_ResolvePointer( fbuf, assets[assetIndex] );
		FileBuffer_WriteString( fbuf, assets[assetIndex] );
	}
}

/*
=============
Material_AlignBuffer
=============
*/
// Dead-code reconstruction (not original source)
void Material_AlignBuffer( FileBuffer *fbuf )
{
	while ( fbuf->sizeUsed & 3 )
		FileBuffer_WriteByte( fbuf, 0 );
}

/*
=============
Material_WriteGameFlags
=============
*/
static void Material_WriteGameFlags( FileBuffer *fbuf )
{
	unsigned char gameFlags;
	gameFlags = s_compile->material.gameFlags;
	if ( s_compile->material.properties.surfaceFlags & SURF_HDRPORTAL )
		gameFlags |= MTL_GAMEFLAG_HDR_PORTAL;
	if ( s_compile->material.properties.surfaceFlags & SURF_NOMARKS )
		gameFlags |= MTL_GAMEFLAG_NO_MARKS;
	if ( s_compile->material.properties.surfaceFlags & SURF_SKY )
		gameFlags |= MTL_GAMEFLAG_SKY;
	FileBuffer_WriteByte( fbuf, gameFlags );
}

/*
=============
Material_WriteStateFlags
=============
*/
static void Material_WriteStateFlags( FileBuffer *fbuf )
{
	unsigned short stateFlags;
	stateFlags = s_compile->material.properties.toolFlags;
	if ( s_compile->material.clamp )
		stateFlags |= MTL_TOOLFLAG_CLAMP;
	FileBuffer_WriteShort( fbuf, stateFlags );
}

/*
=============
Material_Write
=============
*/
static void Material_Write( FILE *fp, const char *materialName )
{
	FileBuffer fbuf;
	char name[MAX_PATH];
	char refImageName[MAX_ASSET_NAME];

	FileBuffer_Init( &fbuf );
	fbuf.bigEndian = false;
	CopyNormalizedPath( materialName, name, sizeof( name ) );
	FileBuffer_WritePointer( &fbuf, name );
	assert( s_compile->material.refImage );
	Material_WriteImageName( s_compile->material.refImage->name, &fbuf, refImageName, sizeof( refImageName ) );
	Material_WriteGameFlags( &fbuf );
	FileBuffer_WriteByte( &fbuf, s_compile->material.sort );
	FileBuffer_WriteByte( &fbuf, s_compile->material.textureAtlasRowCount );
	FileBuffer_WriteByte( &fbuf, s_compile->material.textureAtlasColumnCount );
	FileBuffer_WriteFloat( &fbuf, s_compile->material.maxDeformMove );
	FileBuffer_WriteByte( &fbuf, s_compile->material.cameraRegion );
	FileBuffer_WriteByte( &fbuf, s_compile->material.usage );
	Material_WriteStateFlags( &fbuf );
	FileBuffer_WriteLong( &fbuf, s_compile->material.locale );
	FileBuffer_WriteShort( &fbuf, s_compile->material.width );
	FileBuffer_WriteShort( &fbuf, s_compile->material.height );
	FileBuffer_WriteFloat( &fbuf, s_compile->material.tessSize );
	FileBuffer_WriteLong( &fbuf, s_compile->material.properties.surfaceFlags );
	FileBuffer_WriteLong( &fbuf, s_compile->material.properties.contents );
	assert( fbuf.sizeUsed == sizeof( MaterialInfoRaw ) );

	FileBuffer_WriteLong( &fbuf, s_compile->material.stateBits[0] );
	FileBuffer_WriteLong( &fbuf, s_compile->material.stateBits[1] );

	FileBuffer_WriteShort( &fbuf, s_compile->material.textureCount );
	FileBuffer_WriteShort( &fbuf, s_compile->material.literalCount );

	FileBuffer_WritePointer( &fbuf, s_compile->material.techniqueSet );
	FileBuffer_WritePointer( &fbuf, s_compile->material.textures );
	FileBuffer_WritePointer( &fbuf, s_compile->material.literals );
	assert( fbuf.sizeUsed == sizeof( MaterialRaw ) );

	FileBuffer_ResolvePointer( &fbuf, s_compile->material.textures );
	Material_WriteTextureTable( &fbuf, s_compile->material.textures, s_compile->material.textureCount );
	FileBuffer_ResolvePointer( &fbuf, s_compile->material.literals );
	Material_WriteLiteralTable( &fbuf, s_compile->material.literals, s_compile->material.literalCount );
	FileBuffer_ResolvePointer( &fbuf, s_compile->material.techniqueSet );
	FileBuffer_WriteString( &fbuf, s_compile->material.techniqueSet );
	free( s_compile->material.techniqueSet );
	s_compile->material.techniqueSet = NULL;
	FileBuffer_ResolvePointer( &fbuf, name );
	FileBuffer_WriteString( &fbuf, name );
	Material_WriteAssetTable( &fbuf, s_compile->assets, s_compile->assetCount );
	s_compile->assetCount = 0;
	FileBuffer_WriteToFile( &fbuf, materialName, fp );
	FileBuffer_Free( &fbuf );
}

/*
=============
Material_SetUsage
=============
*/
void Material_SetUsage( CompileMaterial *material, ConvertValue *cv )
{
	ConvertValue *value;
	const char *usageName;

	assert( material->usage == 0 );
	assert( material->locale == 0 );

	value = cv->GetValue( "usage" );
	if ( value )
	{
		usageName = value->GetString();
		if ( usageName[0] == '-' )
			throw Exception( va( "Material usage '%s' is a separator, not a valid value", usageName ) );
		if ( strcmp( usageName, "<not in editor>" ) )
		{
			material->usage = Material_UsageForName( usageName );
			if ( !material->usage )
				throw Exception( va( "Material usage '%s' is not valid.\nEither the GDT or 'materials/usage.txt' is out of date.\n", usageName ) );
		}
	}
	material->locale = Material_GetLocale( cv );
}

/*
=============
Material_CheckKeys
=============
*/
static void Material_CheckKeys( Parse *parse )
{
	if ( !s_compile->material.techniqueSet )
		Parse_FatalError( parse, "No techniqueSet specified" );
	if ( !s_compile->material.sortGiven )
		Parse_FatalError( parse, "No sort key specified" );
	if ( !s_compile->material.clampGiven )
		Parse_FatalError( parse, "No clamp key specified" );
	if ( !s_compile->material.allocLightmapGiven )
		Parse_FatalError( parse, "No allocLightmap key specified" );
	if ( !s_compile->material.tessSizeGiven )
		Parse_FatalError( parse, "No tessSize key specified" );
	if ( !s_compile->material.textureAtlasGiven )
		Parse_FatalError( parse, "No textureAtlas key specified" );
	if ( !s_compile->material.alphaFuncGiven )
		Parse_FatalError( parse, "No alphaTest key specified" );
	if ( !s_compile->material.blendFuncRgbGiven )
		Parse_FatalError( parse, "No blendFunc key specified" );
	if ( !s_compile->material.blendFuncAlphaGiven )
		Parse_FatalError( parse, "No separateAlphaBlendFunc key specified" );
	if ( !s_compile->material.colorWriteGiven )
		Parse_FatalError( parse, "No colorWrite key specified" );
	if ( !s_compile->material.cullFaceGiven )
		Parse_FatalError( parse, "No cull key specified" );
	if ( !s_compile->material.depthFuncGiven )
		Parse_FatalError( parse, "No depthTest key specified" );
	if ( !s_compile->material.depthWriteGiven )
		Parse_FatalError( parse, "No depthWrite key specified" );
	if ( !s_compile->material.forModelGiven )
		Parse_FatalError( parse, "No forModel key specified" );
	if ( !s_compile->material.hasEditorMaterialGiven )
		Parse_FatalError( parse, "No hasEditorMaterial key specified" );
	if ( !s_compile->material.polygonOffsetGiven )
		Parse_FatalError( parse, "No polygonOffset key specified" );
	if ( !s_compile->material.stencilGiven )
		Parse_FatalError( parse, "No stencil key specified" );

	if ( s_compile->material.stateBits[1] & GFXS1_STENCIL_FRONT_ENABLE )
	{
		if ( !s_compile->material.stencilFuncGiven[0] )
			Parse_FatalError( parse, "front stencil func in use but unspecified" );
		if ( !s_compile->material.stencilOpGiven[0] )
			Parse_FatalError( parse, "front stencil func in use but unspecified" );
	}
	else
	{
		if ( s_compile->material.stencilFuncGiven[0] )
			Parse_FatalError( parse, "front stencil func unused but specified" );
		if ( s_compile->material.stencilOpGiven[0] )
			Parse_FatalError( parse, "front stencil func unused but specified" );
	}

	if ( s_compile->material.stateBits[1] & GFXS1_STENCIL_BACK_ENABLE )
	{
		if ( !s_compile->material.stencilFuncGiven[1] )
			Parse_FatalError( parse, "back stencil func in use but unspecified" );
		if ( !s_compile->material.stencilOpGiven[1] )
			Parse_FatalError( parse, "back stencil func in use but unspecified" );
	}
	else
	{
		if ( s_compile->material.stencilFuncGiven[1] )
			Parse_FatalError( parse, "back stencil func unused but specified" );
		if ( s_compile->material.stencilOpGiven[1] )
			Parse_FatalError( parse, "back stencil func unused but specified" );
	}
}

/*
=============
Material_Compile
=============
*/
void Material_Compile( FILE *fp, const char *text, ConvertValue *cv )
{
	Parser parser;
	char *materialName;

	assert( text );
	s_compile.Create();
	Image_CreateThreadGlobals();
	materialName = NULL;
	try
	{
		s_compile->cv = cv;
		memset( &s_compile->material, 0, sizeof( s_compile->material ) );
		Material_SetInfoParms( &s_compile->material.properties, cv );
		Material_SetUsage( &s_compile->material, cv );
		parser.SetText( text );
		parser.SetName( NULL );
		parser.SetRawWords( false );
		parser.SetAllowComments( false );
		parser.SetEvaluate( false );
		parser.SetAllowFunctions( true );
		parser.SetAllowConstants( true );
		parser.SetAllowEscapes( false );
		parser.SetUseExceptions( 1 );
		while ( Material_ParseKeyword( &parser ) )
			;
		Material_CheckKeys( &parser.m_info );
		materialName = _strdup( Image_GetNameWithoutDirPrefix( cv ) );
		Material_Write( fp, materialName );
		free( materialName );
		s_compile.Destroy();
	}
	catch ( Exception &e )
	{
		s_compile.Destroy();
		free( materialName );
		throw e;
	}
}
