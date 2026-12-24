/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction: the pairwise-nearest-neighbour (PNN) vector quantiser codebook designer of the palette code
 * (pal_Vqinit.obj): image blocks are inserted into a bucket k-d tree of clusters, which is balanced and merged pairwise
 * until codebook_length clusters remain.  Class, member names and signatures from the 7.83 objects' symbols (the stand
 * alone VQ programs' globals block_width, block_height, pixel_depth, n_rows, n_cols, codebook_length survive in
 * pal_Vq.obj / pal_Vqcmap.obj); the data layouts (12-byte clusters, 16-byte candidates, 20-byte nodes, the nvVQ members
 * at +0..+0x2C) are measured from the code.
 */

#ifndef NVVQ_H
#define NVVQ_H

#include "nvDXTCompression.h"


#define VQ_BUCKET_SIZE 8


/* a quantised image: one code book index per block */
class nvVQData
{
public:
    long serial;
    long width;                     /* blocks per row */
    long height;                    /* block rows */
    nvVector<int> codes;            /* width * height code book indices */
};


enum VQNodeType
{
    VQ_BUCKET,
    VQ_SPLIT
};


struct VQCluster
{
    long count;                     /* number of input vectors merged into this cluster */
    long error;                     /* accumulated merge error */
    int *v;                         /* centroid */
};


struct nvVQKDTree
{
    VQNodeType type;
    union
    {
        struct
        {
            long n;                 /* clusters in the bucket */
            int *max;               /* bounding box of the bucket */
            int *min;
            VQCluster **clusters;
        };
        struct
        {
            long discrim;
            long partition;
            nvVQKDTree *left;
            nvVQKDTree *right;
        };
    };
};


struct VQCandidate
{
    nvVQKDTree *node;
    long error;
    long i, j;
};


class nvVQ
{
public:
    long n_dim;                     /* vector dimension: block_width * block_height * pixel_depth */
    long codebook_length;
    long block_height;
    long block_width;
    long n_nodes;                   /* buckets in the tree */
    long n_clusters;
    long n_cols;
    long n_rows;
    long n_vectors;
    long pixel_depth;
    unsigned char *image;
    nvCodeData *codeData;

    nvVQ();

    ~nvVQ();

    nvVQKDTree *newnode(VQNodeType type);
    VQCluster *newcluster(long count, long error, int *v);
    long match(nvVQKDTree *p, int *v);
    void updmaxmin(int *max, int *min, int *v);
    void freecluster(VQCluster *c);
    long sqerr(VQCluster *a, VQCluster *b);
    static int compare_candidates(const void *a, const void *b);
    void merge(VQCandidate *c);
    void setmaxmin(nvVQKDTree *p);
    void freenode(nvVQKDTree *p);
    long candidate(nvVQKDTree *p, long *pi, long *pj);
    nvVQKDTree *split(nvVQKDTree *p);
    void append(nvVQKDTree *p, long count, long error, int *v);
    VQCandidate *find_candidates(nvVQKDTree *p, VQCandidate *c);
    void traverse_tree(nvVQKDTree *p);
    void Initialize(unsigned char *image, nvCodeData *codeData, long rows, long cols, long depth, long blockWidth,
                    long blockHeight, long codebookLength);
    nvVQKDTree *insert(nvVQKDTree *p, long count, long error, int *v);
    nvVQKDTree *balance(nvVQKDTree *p);
    void wt_codebook(nvVQKDTree *p);
    nvVQKDTree *build_tree();
    nvVQKDTree *pnn(nvVQKDTree *p);
};


#endif
