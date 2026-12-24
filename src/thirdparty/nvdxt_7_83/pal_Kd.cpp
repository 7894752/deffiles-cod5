/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of pal_Kd.obj: the bucket k-d tree (nvKDTree.h) the palette vector quantiser uses to find the
 * nearest code vector.
 */

#include <stdlib.h>

#include "NV_Common.h"
#include "nvKDTree.h"
#include <dds/nvdxt_options.h>


long key;


void nvKDTree::freenode(nvKDTreeNode *p)
{
    if (p == NULL)
        return;

    switch (p->type)
    {
    case KD_BUCKET:
        break;

    case KD_SPLIT:
        freenode(p->split.left);
        freenode(p->split.right);
        break;

    default:
        return;
    }

    delete p;
}


nvKDTreeNode *nvKDTree::newbucket(nvCodeBook book)
{
    nvKDTreeNode *p = new nvKDTreeNode;

    p->type = KD_BUCKET;
    p->bucket.n = book.n;
    p->bucket.codes = book.codes;
    return p;
}


long nvKDTree::spreadof(long d, nvCodeBook book)
{
    long i, min, max;

    max = min = book.codes[0].v[d];
    for (i = 1; i < book.n; i++)
    {
        long c = book.codes[i].v[d];

        if (c > max)
            max = c;
        else if (c < min)
            min = c;
    }
    return max - min;
}


int nvKDTree::cmpr(const void *a, const void *b)
{
    return ((nvCode *)a)->v[key] - ((nvCode *)b)->v[key];
}


long nvKDTree::medianof(long d, nvCodeBook book)
{
    long m;

    key = d;
    qsort(book.codes, book.n, sizeof(nvCode), cmpr);

    for (m = book.n / 2 + 1; m > 0; m--)
        if (book.codes[m].v[d] != book.codes[m - 1].v[d])
            break;
    return m - 1;
}


nvKDTreeNode *nvKDTree::newsplit(long d, long p, nvKDTreeNode *left, nvKDTreeNode *right)
{
    nvKDTreeNode *node = new nvKDTreeNode;

    node->type = KD_SPLIT;
    node->split.discrim = d;
    node->split.partition = p;
    node->split.left = left;
    node->split.right = right;
    return node;
}


nvCodeBook nvKDTree::split_left(long m, nvCodeBook book)
{
    nvCodeBook left;

    left.n = m + 1;
    left.codes = book.codes;
    return left;
}


nvCodeBook nvKDTree::split_right(long m, nvCodeBook book)
{
    nvCodeBook right;

    right.n = book.n - m - 1;
    right.codes = book.codes + m + 1;
    return right;
}


long nvKDTree::dist(long d, unsigned char *a, unsigned char *b)
{
    long t = a[d] - b[d];

    return t * t;
}


long nvKDTree::bob(unsigned char * const x)
{
    long d, sum, ok;

    if (x[0] < lo[0])
        sum = dist(0, x, lo);
    else if (x[0] > hi[0])
        sum = dist(0, x, hi);
    else
        sum = 0;

    for (d = 1; (ok = (sum < bestDist)) && d < k; d++)
    {
        if (x[d] < lo[d])
            sum += dist(d, x, lo);
        else if (x[d] > hi[d])
            sum += dist(d, x, hi);
    }
    return ok;
}


long nvKDTree::bwb(unsigned char * const x)
{
    long d = k, ok;

    while (d-- && (ok = (dist(d, x, lo) > bestDist && dist(d, x, hi) > bestDist)))
        ;
    return ok;
}


long nvKDTree::discrim(nvCodeBook book)
{
    long d, s, max, best = 0;

    max = spreadof(0, book);
    for (d = 1; d < k; d++)
    {
        s = spreadof(d, book);
        if (s > max)
        {
            best = d;
            max = s;
        }
    }
    return best;
}


long nvKDTree::search(unsigned char * const x, nvKDTreeNode *p)
{
    long i, j, sum, d, part, ok;
    unsigned char saved;
    nvCode *code;

    if (p->type == KD_BUCKET)
    {
        code = p->bucket.codes;
        for (i = 0; i < p->bucket.n; i++, code++)
        {
            sum = dist(0, x, code->v);
            for (j = 1; (ok = (sum < bestDist)) && j < k; j++)
                sum += dist(j, x, code->v);
            if (ok)
            {
                bestDist = sum;
                bestCode = code;
            }
        }
    }
    else
    {
        d = p->split.discrim;
        part = p->split.partition;
        if (x[d] <= part)
        {
            saved = hi[d];
            hi[d] = (unsigned char)part;
            if (ok = search(x, p->split.left))
                return ok;
            hi[d] = saved;

            saved = lo[d];
            lo[d] = (unsigned char)part;
            if (bob(x) && (ok = search(x, p->split.right)))
                return ok;
            lo[d] = saved;
        }
        else
        {
            saved = lo[d];
            lo[d] = (unsigned char)part;
            if (ok = search(x, p->split.right))
                return ok;
            lo[d] = saved;

            saved = hi[d];
            hi[d] = (unsigned char)part;
            if (bob(x) && (ok = search(x, p->split.left)))
                return ok;
            hi[d] = saved;
        }
    }
    return bwb(x);
}


nvCode *nvKDTree::match(unsigned char * const x, nvKDTreeNode *root)
{
    long d;

    bestCode = NULL;
    bestDist = 0x7fffffff;
    for (d = 0; d < k; d++)
    {
        hi[d] = 255;
        lo[d] = 0;
    }
    search(x, root);
    return bestCode;
}


nvKDTreeNode *nvKDTree::build_tree(nvCodeBook book)
{
    long d, m, p;

    if (book.n <= KD_BUCKET_SIZE)
        return newbucket(book);

    d = discrim(book);
    m = medianof(d, book);
    if (m < 0)
        return newbucket(book);

    p = book.codes[m].v[d];
    return newsplit(d, p, build_tree(split_left(m, book)), build_tree(split_right(m, book)));
}
