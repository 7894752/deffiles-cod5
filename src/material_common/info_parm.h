/* Material surface-property table entries. */
#ifndef MATERIAL_INFO_PARM_H
#define MATERIAL_INFO_PARM_H

struct infoParm_t
{
	const char *name;
	int clearSolid;
	int surfaceFlags;
	int contents;
	int toolFlags;
};

#endif
