/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005) - dependency
 * source reconstruction of pal_Vqinit.obj: the PNN codebook designer (nvVQ.h) and nvDXTCompression::vqinit.
 */

#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "NV_Common.h"
#include "nvVQ.h"
#include <dds/nvdxt_options.h>


nvVQ::nvVQ()
{
    codebook_length = 4096;
    block_height = 4;
    block_width = 4;
    pixel_depth = 3;
}


nvVQ::~nvVQ()
{
}


void nvDXTCompression::vqinit(unsigned char *image, nvCodeData *codeData, long rows, long cols, long depth,
                              long blockWidth, long blockHeight, long codebookLength)
{
    nvVQ vq;
    nvVQKDTree *root;

    long bw = (cols < blockWidth) ? cols : blockWidth;
    long bh = (rows < blockHeight) ? rows : blockHeight;

    vq.Initialize(image, codeData, rows, cols, depth, bw, bh, codebookLength);
    root = vq.build_tree();
    root = vq.pnn(root);
    vq.wt_codebook(root);
    vq.freenode(root);
}


nvVQKDTree *nvVQ::build_tree()
{
    nvVQKDTree *root = NULL;
    unsigned char **lines;
    unsigned char *s;
    int *vector, *t;
    long lineLength, blockLength, usedLength;
    long i, j, x, y, n, d, ny;

    n_nodes = 0;
    n_clusters = 0;
    ny = n_rows / block_height;
    n_vectors = ny * (n_cols / block_width);
    blockLength = block_width * pixel_depth;
    n_dim = blockLength * block_height;

    lineLength = n_cols * pixel_depth;
    usedLength = lineLength - lineLength % blockLength;

    vector = new int[n_dim];
    lines = new unsigned char *[block_height];
    for (i = 0; i < block_height; i++)
        lines[i] = new unsigned char[lineLength];

    for (y = ny; y; y--)
    {
        for (i = 0; i < block_height; i++)
        {
            memcpy(lines[i], image, lineLength);
            image += lineLength;
        }

        for (x = 0; x < usedLength; x += blockLength)
        {
            t = vector;
            for (j = 0; j < block_height; j++)
            {
                s = lines[j] + x;
                for (n = block_width; n; n--)
                    for (d = pixel_depth; d; d--)
                        *t++ = *s++;
            }
            root = insert(root, 1, 0, vector);
        }
    }

    for (i = 0; i < block_height; i++)
    {
        delete [] lines[i];
        lines[i] = NULL;
    }
    delete [] lines;
    delete [] vector;

    return root;
}


nvVQKDTree *nvVQ::insert(nvVQKDTree *p, long count, long error, int *v)
{
    long i;

    if (p == NULL)
    {
        p = newnode(VQ_BUCKET);
        p->n = 1;
        p->clusters[0] = newcluster(count, error, v);
        memcpy(p->max, v, n_dim * sizeof(int));
        memcpy(p->min, v, n_dim * sizeof(int));
    }
    else if (p->type == VQ_BUCKET)
    {
        i = match(p, v);
        if (i >= 0)
        {
            p->clusters[i]->count += count;
            p->clusters[i]->error += error;
        }
        else if (p->n < VQ_BUCKET_SIZE)
            append(p, count, error, v);
        else
            p = insert(split(p), count, error, v);
    }
    else if (p->type == VQ_SPLIT)
    {
        if (v[p->discrim] > p->partition)
            p->right = insert(p->right, count, error, v);
        else
            p->left = insert(p->left, count, error, v);
    }
    else
        return NULL;

    return p;
}


nvVQKDTree *nvVQ::newnode(VQNodeType type)
{
    nvVQKDTree *p = new nvVQKDTree;

    p->type = type;
    switch (type)
    {
    case VQ_BUCKET:
        p->n = 0;
        p->max = new int[n_dim];
        p->min = new int[n_dim];
        p->clusters = new VQCluster *[VQ_BUCKET_SIZE];
        n_nodes++;
        return p;

    case VQ_SPLIT:
        p->discrim = -1;
        p->left = NULL;
        p->right = NULL;
        return p;

    default:
        return NULL;
    }
}


VQCluster *nvVQ::newcluster(long count, long error, int *v)
{
    VQCluster *c = new VQCluster;

    c->count = count;
    c->error = error;
    c->v = new int[n_dim];
    memcpy(c->v, v, n_dim * sizeof(int));
    n_clusters++;
    return c;
}


long nvVQ::match(nvVQKDTree *p, int *v)
{
    long i, j;

    for (i = 0; i < p->n; i++)
    {
        for (j = 0; j < n_dim; j++)
            if (p->clusters[i]->v[j] != v[j])
                break;
        if (j == n_dim)
            return i;
    }
    return -1;
}


nvVQKDTree *nvVQ::split(nvVQKDTree *p)
{
    nvVQKDTree *q;
    long i, d, spread, part, nl, nr;

    d = 0;
    spread = p->max[0] - p->min[0];
    for (i = 1; i < n_dim; i++)
    {
        if (p->max[i] - p->min[i] > spread)
        {
            d = i;
            spread = p->max[i] - p->min[i];
        }
    }

    if (spread == 0)
    {
        /* every cluster of the bucket is the same vector: fold them into the first one */
        for (i = 1; i < p->n; i++)
        {
            p->clusters[0]->count += p->clusters[i]->count;
            p->clusters[0]->error += p->clusters[i]->error;
            freecluster(p->clusters[i]);
        }
        p->n = 1;
        return p;
    }

    part = (p->min[d] + p->max[d]) / 2;

    q = newnode(VQ_SPLIT);
    q->discrim = d;
    q->partition = part;
    q->left = newnode(VQ_BUCKET);
    q->right = newnode(VQ_BUCKET);

    nl = nr = 0;
    for (i = 0; i < p->n; i++)
        if (p->clusters[i]->v[d] > part)
            q->right->clusters[nr++] = newcluster(p->clusters[i]->count, p->clusters[i]->error, p->clusters[i]->v);
        else
            q->left->clusters[nl++] = newcluster(p->clusters[i]->count, p->clusters[i]->error, p->clusters[i]->v);
    q->left->n = nl;
    q->right->n = nr;

    setmaxmin(q->left);
    setmaxmin(q->right);
    freenode(p);
    return q;
}


void nvVQ::append(nvVQKDTree *p, long count, long error, int *v)
{
    long i = p->n++;

    p->clusters[i] = newcluster(count, error, v);
    if (i == 0)
        setmaxmin(p);
    else
        updmaxmin(p->max, p->min, v);
}


void nvVQ::setmaxmin(nvVQKDTree *p)
{
    long i;

    if (p->n <= 0)
        return;

    memcpy(p->max, p->clusters[0]->v, n_dim * sizeof(int));
    memcpy(p->min, p->clusters[0]->v, n_dim * sizeof(int));
    for (i = 1; i < p->n; i++)
        updmaxmin(p->max, p->min, p->clusters[i]->v);
}


void nvVQ::updmaxmin(int *max, int *min, int *v)
{
    long i;

    for (i = 0; i < n_dim; i++)
    {
        if (v[i] > max[i])
            max[i] = v[i];
        else if (v[i] < min[i])
            min[i] = v[i];
    }
}


nvVQKDTree *nvVQ::pnn(nvVQKDTree *p)
{
    VQCandidate *candidates;
    long i, n, m;

    while (n_clusters > codebook_length)
    {
        p = balance(p);

        candidates = new VQCandidate[n_nodes];
        n = find_candidates(p, candidates) - candidates;
        qsort(candidates, n, sizeof(VQCandidate), compare_candidates);

        m = (n_clusters - codebook_length < n / 2) ? n_clusters - codebook_length : n / 2;
        for (i = 0; i < m; i++)
            merge(&candidates[i]);

        delete [] candidates;
    }
    return p;
}


nvVQKDTree *nvVQ::balance(nvVQKDTree *p)
{
    nvVQKDTree *left, *right;
    long i;

    if (p->type == VQ_SPLIT)
    {
        left = p->left;
        right = p->right;

        if (left->type == VQ_BUCKET && left->n < VQ_BUCKET_SIZE / 2)
        {
            for (i = 0; i < left->n; i++)
                right = insert(right, left->clusters[i]->count, left->clusters[i]->error, left->clusters[i]->v);
            p->right = NULL;
            freenode(p);
            return right;
        }

        if (right->type == VQ_BUCKET && right->n < VQ_BUCKET_SIZE / 2)
        {
            for (i = 0; i < right->n; i++)
                left = insert(left, right->clusters[i]->count, right->clusters[i]->error, right->clusters[i]->v);
            p->left = NULL;
            freenode(p);
            return left;
        }

        p->left = balance(left);
        p->right = balance(right);
        return p;
    }
    return p;
}


void nvVQ::freenode(nvVQKDTree *p)
{
    long i;

    if (p == NULL)
        return;

    switch (p->type)
    {
    case VQ_BUCKET:
        for (i = 0; i < p->n; i++)
            freecluster(p->clusters[i]);
        delete [] p->clusters;
        p->clusters = NULL;
        delete [] p->max;
        p->max = NULL;
        delete [] p->min;
        p->min = NULL;
        delete p;
        if (--n_nodes < 0)
            n_nodes = 0;
        break;

    case VQ_SPLIT:
        freenode(p->left);
        freenode(p->right);
        delete p;
        break;
    }
}


void nvVQ::freecluster(VQCluster *c)
{
    delete [] c->v;
    c->v = NULL;
    delete c;
    n_clusters--;
}


VQCandidate *nvVQ::find_candidates(nvVQKDTree *p, VQCandidate *c)
{
    if (p == NULL)
        return NULL;

    switch (p->type)
    {
    case VQ_BUCKET:
        if (p->n > 1)
        {
            c->node = p;
            c->error = candidate(p, &c->i, &c->j);
            c++;
        }
        break;

    case VQ_SPLIT:
        c = find_candidates(p->left, c);
        c = find_candidates(p->right, c);
        break;

    default:
        return NULL;
    }

    return c;
}


long nvVQ::candidate(nvVQKDTree *p, long *pi, long *pj)
{
    VQCluster **clusters = p->clusters;
    long n = p->n;
    long i, j, err, best = 0x7fffffff;

    for (i = 0; i < n - 1; i++)
    {
        for (j = i + 1; j < n; j++)
        {
            err = sqerr(clusters[i], clusters[j]);
            if (err < best)
            {
                best = err;
                *pi = i;
                *pj = j;
            }
        }
    }
    return best;
}


long nvVQ::sqerr(VQCluster *a, VQCluster *b)
{
    long i, d, err = 0;

    for (i = 0; i < n_dim; i++)
    {
        d = a->v[i] - b->v[i];
        err += d * d;
    }
    return err * a->count * b->count / (a->count + b->count);
}


int nvVQ::compare_candidates(const void *a, const void *b)
{
    return ((VQCandidate *)a)->error - ((VQCandidate *)b)->error;
}


void nvVQ::merge(VQCandidate *c)
{
    VQCluster *a, *b;
    long i, n;

    if (c->j <= c->i)
        return;

    a = c->node->clusters[c->i];
    b = c->node->clusters[c->j];
    n = a->count + b->count;
    for (i = 0; i < n_dim; i++)
        a->v[i] = (a->v[i] * a->count + b->count * b->v[i]) / n;
    a->count = n;
    a->error = c->error;

    freecluster(b);

    c->node->n--;
    for (i = c->j; i < c->node->n; i++)
        c->node->clusters[i] = c->node->clusters[i + 1];
}


void nvVQ::wt_codebook(nvVQKDTree *p)
{
    codeData->type = time(NULL);
    codeData->vectorWidth = block_height;
    codeData->vectorHeight = block_width;
    codeData->nComponents = pixel_depth;
    codeData->nCodes = n_clusters;
    traverse_tree(p);
}


void nvVQ::traverse_tree(nvVQKDTree *p)
{
    long i, j;

    if (p->type == VQ_SPLIT)
    {
        traverse_tree(p->left);
        traverse_tree(p->right);
        return;
    }

    for (i = 0; i < p->n; i++)
    {
        VQCluster *c = p->clusters[i];

        for (j = 0; j < n_dim; j++)
            codeData->codes.push_back(c->v[j]);
    }
}


void nvVQ::Initialize(unsigned char *image, nvCodeData *codeData, long rows, long cols, long depth, long blockWidth,
                      long blockHeight, long codebookLength)
{
    this->image = image;
    this->codeData = codeData;
    codeData->codes.clear();

    n_rows = rows;
    n_cols = cols;
    block_width = blockWidth;
    block_height = blockHeight;
    pixel_depth = depth;
    codebook_length = codebookLength;
}
