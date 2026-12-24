/* Per-thread collision check counts and the temporary box hull. */

#ifndef CONVERTER_TRACE_THREAD_H
#define CONVERTER_TRACE_THREAD_H

struct TraceCheckCount
{
	int global;
	int *edges;
	int *verts;
	unsigned short *partitions;
};
struct TraceThreadInfo
{
	TraceCheckCount checkcount;
	struct cbrush_t *box_brush;
	struct cmodel_t *box_model;
	struct PhysGeomList **geoms;
};

#endif
