/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction: the k-d tree nearest code vector search of the palette vector quantiser (pal_Kd.obj: the
 * Friedman / Bentley / Finkel bucket k-d tree with bounds-overlap-ball / ball-within-bounds tests).  Class, member names
 * and signatures from the 7.83 objects' symbols; the data layouts (nvCode 8 bytes, nvCodeBook passed by value as
 * { count, codes }, 20-byte nodes, the search state at +0..+0x10) are measured from the code, member names are guesses.
 */

#ifndef NVKDTREE_H
#define NVKDTREE_H


/* one code vector */
class nvCode
{
public:
    long index;
    unsigned char *v;
};


/* a run of code vectors */
class nvCodeBook
{
public:
    long n;
    nvCode *codes;
};


enum { KD_BUCKET = 0, KD_SPLIT = 1 };

#define KD_BUCKET_SIZE 8


class nvKDTreeNode
{
public:
    long type;                      /* KD_BUCKET or KD_SPLIT */
    union
    {
        struct
        {
            long n;
            nvCode *codes;
        } bucket;
        struct
        {
            long discrim;
            long partition;
            nvKDTreeNode *left;
            nvKDTreeNode *right;
        } split;
    };
};


extern long key;


class nvKDTree
{
public:
    long k;                         /* vector dimension */
    long bestDist;                  /* search state */
    nvCode *bestCode;
    unsigned char *hi;              /* current cell bounds */
    unsigned char *lo;

    void freenode(nvKDTreeNode *p);
    nvKDTreeNode *newbucket(nvCodeBook book);
    long spreadof(long d, nvCodeBook book);
    static int cmpr(const void *a, const void *b);
    long medianof(long d, nvCodeBook book);
    nvKDTreeNode *newsplit(long d, long p, nvKDTreeNode *left, nvKDTreeNode *right);
    nvCodeBook split_left(long m, nvCodeBook book);
    nvCodeBook split_right(long m, nvCodeBook book);
    long dist(long d, unsigned char *a, unsigned char *b);
    long bob(unsigned char * const x);
    long bwb(unsigned char * const x);
    long discrim(nvCodeBook book);
    long search(unsigned char * const x, nvKDTreeNode *p);
    nvCode *match(unsigned char * const x, nvKDTreeNode *root);
    nvKDTreeNode *build_tree(nvCodeBook book);
};


#endif
