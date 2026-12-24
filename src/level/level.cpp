#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <setjmp.h>
#include "../convert_value.h"
#include "../shared/buildnumber.h"
#include "q_shared.h"
#include "level.h"


#include "../material_common/material_raw.h"

static jmp_buf errorJump;
static TechniqueSetInfo unknownTechniqueSet;
static char errorMessage[8192];

__declspec(noreturn) void Com_Error(errorParm_t code, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    _vsnprintf(errorMessage, sizeof(errorMessage), format, args);
    va_end(args);
    longjmp(errorJump, 1);
}

void Com_PrintError(int channel, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    _vsnprintf(errorMessage, sizeof(errorMessage), format, args);
    va_end(args);
    printf("ERROR: %s\n", errorMessage);
}

void Com_Printf(int channel, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    _vsnprintf(errorMessage, sizeof(errorMessage), format, args);
    va_end(args);
    printf("%s", errorMessage);
}

static unsigned AddUniqueString(const char *text, unsigned length, char **strings, unsigned count)
{
    for (unsigned index = 0; index < count; ++index)
    {
        if (!strcmp(text, strings[index]))
            return count;
    }
    strings[count] = _strdup(text);
    return count + 1;
}

static unsigned AddTechniqueSetWithoutLayer(char layer, const char *name, char **names, unsigned count)
{
    char stripped[MAX_TECHNIQUE_SET_NAME];
    unsigned strippedLength = 0;
    unsigned index = 0;
    for (;;)
    {
        if (name[index] == layer && isdigit(name[index + 1]))
        {
            index += 2;
            continue;
        }
        char c;
        do
        {
            c = name[index];
            stripped[strippedLength++] = c;
            ++index;
            if (!c)
            {
                if (strippedLength == index)
                    return count;
                return AddUniqueString(stripped, strippedLength, names, count);
            }
        }
        while (c > '9' ? c != '_' : c < '0');
    }
}

static const char strippedLayers[] = "snd";

static unsigned AddTechniqueSetsWithoutLayers(char **names, unsigned count)
{
    for (unsigned layerIndex = 0; layerIndex < sizeof(strippedLayers) - 1; ++layerIndex)
    {
        unsigned nameCount = count;
        for (unsigned index = 0; index < nameCount; ++index)
        {
            char layer = strippedLayers[layerIndex];
            count = AddTechniqueSetWithoutLayer(layer, names[index], names, count);
        }
    }
    return count;
}

static const TechniqueSetInfo *FindTechniqueSet(const char *name)
{
    unsigned first = 0;
    unsigned last = sizeof(techniqueSets) / sizeof(techniqueSets[0]);
    while (first < last)
    {
        unsigned middle = (first + last) / 2;
        int compare = I_strcmp(name, techniqueSets[middle].name);
        if (compare < 0)
            last = middle;
        else if (compare > 0)
            first = middle + 1;
        else
            return &techniqueSets[middle];
    }
    return &unknownTechniqueSet;
}

static const TechniqueSetInfo *LoadMaterialTechniqueSet(const char *materialName, ConvertValue *cv)
{
    char filename[1024];
    cv->AddSourceAsset("materials/", materialName, "");
    sprintf(filename, "%s%smaterials/%s", cv->GetSourceRootDirectory(),
            cv->GetTargetPlatformRootDirectory(), materialName);
    FILE *file = fopen(filename, "rb");
    if (!file)
    {
        printf("Couldn't open material %s at %s\n", materialName, filename);
        return &unknownTechniqueSet;
    }
    fseek(file, 0, SEEK_END);
    unsigned fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *data = new char[fileSize];
    if (fread(data, fileSize, 1, file) != 1 || fileSize < sizeof(MaterialInfoRaw))
    {
        fclose(file);
        Com_Error(ERR_FATAL, "Material %s at %s seems to be corrupt", materialName, filename);
    }
    fclose(file);
    const MaterialRaw *material = reinterpret_cast<const MaterialRaw *>(data);
    const TechniqueSetInfo *result = FindTechniqueSet(data + material->techniqueSet);
    delete[] data;
    return result;
}

static inline unsigned AppendTechniqueSetName(char *name, unsigned length, const char *text, char layer)
{
    while (*text)
    {
        if (length == MAX_TECHNIQUE_SET_NAME - 1)
        {
            name[MAX_TECHNIQUE_SET_NAME - 1] = 0;
            Com_Error(ERR_FATAL, "technique set name %s%s is too long", name, text);
        }
        name[length++] = *text == '0' ? layer : *text;
        ++text;
    }
    name[length] = 0;
    return length;
}

static unsigned AddLayeredTechniqueSet(ConvertValue *cv, int bspVersion, dmaterial_t *materials,
    const TechniqueSetInfo **materialTechniqueSets, const char *materialName, char **names, unsigned nameCount)
{
    const char *cursor = materialName + 1;
    char name[MAX_TECHNIQUE_SET_NAME];
    unsigned length = 0;
    char layer = '0';
    for (;;)
    {
        unsigned materialIndex = 0;
        while (isdigit(*cursor))
        {
            materialIndex = materialIndex * 10 + *cursor - '0';
            ++cursor;
        }
        if (!materialTechniqueSets[materialIndex])
            materialTechniqueSets[materialIndex] = LoadMaterialTechniqueSet(materials[materialIndex].material, cv);
        if (materialTechniqueSets[materialIndex] == &unknownTechniqueSet)
            return nameCount;

        bool hasNormalMap;
        if (bspVersion >= 10)
        {
            hasNormalMap = *cursor == 'n';
            if (hasNormalMap)
                ++cursor;
        }
        else
        {
            hasNormalMap = *cursor == 'n';
            cursor += 7;
        }

        if (cv->GetPlatform() != CONVERTER_PLATFORM_WII)
        {
            bool techniqueHasNormalMap = strchr(materialTechniqueSets[materialIndex]->layerName, 'n') != NULL;
            if (hasNormalMap != techniqueHasNormalMap)
            {
                Com_PrintError(1, "material '%s' %s expected to have a normal map... recompile the bsp to fix\n",
                    materials[materialIndex].material, hasNormalMap ? "was" : "was not");
                return nameCount;
            }
        }

        if (layer == '0')
        {
            if (materialTechniqueSets[materialIndex]->layeredPrefix)
                length = AppendTechniqueSetName(name, length, materialTechniqueSets[materialIndex]->layeredPrefix, layer);
            else
                Com_Error(ERR_FATAL, "material '%s' uses an invalid blend for the bottom layer of a layered material... recompile the bsp to fix\n",
                    materials[materialIndex].material);
        }
        else
        {
            if (strchr(materialTechniqueSets[materialIndex]->layerName, 'r'))
                Com_Error(ERR_FATAL, "opaque material '%s' is not the bottom-most layer in a layered material... recompile the bsp to fix\n",
                    materials[materialIndex].material);
            length = AppendTechniqueSetName(name, length, "_", layer);
        }
        length = AppendTechniqueSetName(name, length, materialTechniqueSets[materialIndex]->layerName, layer);
        if (!*cursor)
            break;
        ++cursor;
        ++layer;
    }
    return AddUniqueString(name, length, names, nameCount);
}

static void MakeAssetName(const char *source, char *dest)
{
    unsigned index;
    for (index = 0; source[index]; ++index)
    {
        char c = source[index];
        if (!isalnum(c))
            c = '_';
        dest[index] = c;
    }
    dest[index] = 0;
}

static void WriteMaterialFactories(const char *levelName, ConvertValue *cv, char **names, unsigned count)
{
    char assetName[1024];
    char filename[1024];
    for (unsigned index = 0; index < count; ++index)
    {
        MakeAssetName(names[index], assetName);
        sprintf(filename, "%ssub_assets\\%s.gdt", cv->GetSourceRootDirectory(), assetName);
        cv->AddTargetFile(filename);
        FILE *file = fopen(filename, "wt");
        if (!file)
            Com_Error(ERR_FATAL, "Couldn't write '%s'\n", filename);

        fprintf(file, "\n{\n");
        fprintf(file, "\t\"%s\" ( \"materialfactory.gdf\" )\n", assetName);
        fprintf(file, "\t{\n");
        fprintf(file, "\t\t\"csvFilename\" \"=INCLUDE,layers_common_setup.csv\\n\\n%s\"\n", names[index]);
        fprintf(file, "\t\t\"outputDir\" \"\"\n");
        fprintf(file, "\t\t\"prependText\" \"\"\n");
        fprintf(file, "\t}\n");
        fprintf(file, "\t\"PC:%s_sm2\" ( \"materialfactory.gdf\" )\n", assetName);
        fprintf(file, "\t{\n");
        fprintf(file, "\t\t\"csvFilename\" \"=INCLUDE,layers_common_setup.csv\\n\\n%s\"\n", names[index]);
        fprintf(file, "\t\t\"outputDir\" \"techsets/sm2\"\n");
        fprintf(file, "\t\t\"prependText\" \"$define SHADER_MODEL = 2\"\n");
        fprintf(file, "\t}\n");
        fprintf(file, "}\n");
        fclose(file);
    }
}

static int CompareStrings(const void *first, const void *second)
{
    return strcmp(*(const char *const *)first, *(const char *const *)second);
}

static void ConvertBsp(FILE *file, ConvertValue *cv)
{
    unsigned ident;
    unsigned materialOffset;
    unsigned version = 0;
    Lump lump;
    Chunk chunk;
    unsigned chunkCount;
    unsigned materialSize = 0;
    if (fread(&ident, sizeof(ident), 1, file) != 1 || fread(&version, sizeof(version), 1, file) != 1)
        Com_Error(ERR_FATAL, "Couldn't read bsp header");
    if (ident != BSP_IDENT)
        Com_Error(ERR_FATAL, "File doesn't appear to be a BSP");
    if (version < 6)
        Com_Error(ERR_FATAL, "BSP has old version %i", version);
    if (version <= 18)
    {
        if (fread(&lump, sizeof(lump), 1, file) != 1)
            Com_Error(ERR_FATAL, "Couldn't read materials lump");
        materialSize = lump.length;
        materialOffset = lump.offset;
    }
    else
    {
        if (fread(&chunkCount, sizeof(chunkCount), 1, file) != 1)
            Com_Error(ERR_FATAL, "Couldn't read the chunk count");
        materialOffset = sizeof(unsigned) * 3 + chunkCount * sizeof(Chunk);
        for (unsigned index = 0; index < chunkCount; ++index)
        {
            if (fread(&chunk, sizeof(chunk), 1, file) != 1)
                Com_Error(ERR_FATAL, "Couldn't read the chunk headers");
            if (chunk.type == 0)
            {
                materialSize = chunk.length;
                break;
            }
            materialOffset += (chunk.length + 3) & ~3;
        }
    }
    if (!materialSize)
        Com_Error(ERR_FATAL, "BSP doesn't have a material lump");
    unsigned materialCount = materialSize / sizeof(dmaterial_t);
    if (materialSize % sizeof(dmaterial_t))
        Com_Error(ERR_FATAL, "material lump has funny size");
    unsigned maxNameCount = materialCount * 8;
    char **names = new char *[maxNameCount];
    const TechniqueSetInfo **materialTechniqueSets = new const TechniqueSetInfo *[maxNameCount];
    memset(materialTechniqueSets, 0, maxNameCount * sizeof(*materialTechniqueSets));
    dmaterial_t *materials = new dmaterial_t[materialCount];
    fseek(file, materialOffset, SEEK_SET);
    if (fread(materials, sizeof(*materials), materialCount, file) != materialCount)
        Com_Error(ERR_FATAL, "Couldn't read material lump");
    unsigned nameCount = 0;
    for (unsigned index = 0; index < materialCount; ++index)
    {
        if (materials[index].material[0] == '*')
            nameCount = AddLayeredTechniqueSet(cv, version, materials, materialTechniqueSets,
                materials[index].material, names, nameCount);
    }
    nameCount = AddTechniqueSetsWithoutLayers(names, nameCount);
    qsort(names, nameCount, sizeof(*names), CompareStrings);
    WriteMaterialFactories(cv->GetName(), cv, names, nameCount);
    delete[] materials;
    delete[] materialTechniqueSets;
    delete[] names;
}

static const char *const uiCsvVariables[] = {"victoryBackdrop", "defeatBackdrop", "levelBriefing"};

static void WriteUiCsv(ConvertValue *cv)
{
    char filename[1024];
    sprintf(filename, "%s%s.csv", cv->GetTargetDirectory(0), cv->GetName());
    cv->AddTargetFile(filename);
    FILE *file = fopen(filename, "wt");
    if (!file)
        Com_Error(ERR_FATAL, "Couldn't write '%s'\n", filename);
    for (const char *const *entry = uiCsvVariables; entry != uiCsvVariables + sizeof(uiCsvVariables) / sizeof(uiCsvVariables[0]); ++entry)
    {
        const char *variable = *entry;
        ConvertValue *value = cv->GetValue(variable);
        if (!value)
            Com_Error(ERR_FATAL, "No value for variable \"%s\"\n", variable);
        const char *text = value->GetString();
        if (strchr(text, '"') || strchr(text, ' ') || strchr(text, '\t') || strchr(text, ','))
            Com_Error(ERR_FATAL, "UI CSV-destined variable \"%s\", with value \"%s\" contained quote, space, or comma.\n", variable, text);
        fprintf(file, "%s,%s\n", variable, text);
    }
    fclose(file);
}

extern "C" __declspec(dllexport) int Convert(ConvertValue *cv)
{
    static char bspPath[1024];
    if (!cv->CheckBuildVersion(getBuildVersion()))
    {
        fprintf(stderr, "\nERROR: ");
        fprintf(stderr, "level dll version number does not match converter version");
        return 1;
    }
    CheckConvertValueVersion(cv);
    FILE *file = NULL;
    int result;
    if (setjmp(errorJump))
    {
        printf("\nERROR: ");
        printf("%s\n", errorMessage);
        result = 1;
    }
    else
    {
        const char *bspName = cv->GetValue("bspName")->GetString();
        sprintf(bspPath, "%sraw\\maps\\%s.d3dbsp", cv->GetSourceRootDirectory(), bspName);
        file = fopen(bspPath, "rb");
        if (!file)
        {
            sprintf(bspPath, "%sdevraw\\maps\\%s.d3dbsp", cv->GetSourceRootDirectory(), bspName);
            file = fopen(bspPath, "rb");
            if (!file)
                Com_Error(ERR_FATAL, "Couldn't find bsp '%s' in raw/maps or devraw/maps", bspName);
        }
        cv->AddSourceFile(bspPath);
        ConvertBsp(file, cv);
        WriteUiCsv(cv);
        result = 0;
    }
    if (file)
        fclose(file);
    fflush(stdout);
    return result;
}
