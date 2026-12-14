// TU 1130, ndlib/anim/ik. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a11100 sym=_ZL11sub_0a11100PcmPKcz


// @func 0x00a111c0 sym=_ZL11sub_0a111c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a11100, sub_0a111c0)

#include "unk/job.h"
#include "unk/msg.h"
#include "unk/startup.h"
#include <string.h>

struct Unk_IkMatrix {
    float* elems;
    int16_t rows,cols;
    int count() const { return rows*cols; }
    float& at(int i,int j) const { return elems[i*cols+j]; }
};

Unk_Allocator* sub_0c7d340();
using Matrix = Unk_IkMatrix;

// @func 0x00a112e0
void sub_0a112e0(Matrix* m,int rows,int cols)
{
    m->rows = rows;
    m->cols = cols;
    m->elems = new float[m->count()];
}

// @func 0x00a11330
void sub_0a11330(Matrix* m,const Matrix* src)
{
    sub_0a112e0(m,src->rows,src->cols);
    memcpy(m->elems,src->elems,m->count()*sizeof(float));
}

// @func 0x00a113a0
void sub_0a113a0(Matrix* m)
{
    auto id = GetActiveJobId();
    Unk_AllocContext ctx = {11};
    auto* temp = sub_0c7d170(&ctx);
    auto* job = id>=0 ? sub_0c79540(id) : nullptr;
    auto* active = sub_0c7d340();
    if (active!=temp && (void*)active!=job && m->elems) {
        delete[] m->elems;
        m->elems = nullptr;
    }
}

// @func 0x00a11410
void sub_0a11410(Matrix* m) { sub_0a113a0(m); }

// @func 0x00a11480
Matrix* sub_0a11480(Matrix* dst,const Matrix* src)
{
    if (dst->count()!=src->count()) {
        sub_0a113a0(dst);
        dst->elems = new float[src->count()];
    }
    dst->rows = src->rows;
    dst->cols = src->cols;
    memcpy(dst->elems,src->elems,dst->count()*sizeof(float));
    return dst;
}

// @func 0x00a11580
float sub_0a11580(const Matrix* m,int i,int j) { return m->at(i,j); }

// @func 0x00a115a0
void sub_0a115a0(Matrix* m,int i,int j,float value) { m->at(i,j)=value; }

// @func 0x00a115c0
void sub_0a115c0(const Matrix* src,Matrix* dst)
{
    for (int i=0; i<src->rows; ++i)
        for (int j=0; j<src->cols; ++j)
            dst->at(j,i) = src->at(i,j);
}

// @func 0x00a11650
void sub_0a11650(Matrix* m,float value)
{
    for (int i=0; i<m->rows; ++i) m->at(i,i) += value;
}

// @func 0x00a11690
void sub_0a11690(Matrix* m)
{
    auto reduce = [m](int i,int pivot) {
        float factor = m->at(i,pivot);
        for (int j=0; j<m->cols; ++j)
            m->at(i,j) -= factor*m->at(pivot,j);
    };
    for (int i=0; i<m->rows; ++i) {
        int pivot = i;
        for (int k=i+1; k<m->rows; ++k)
            if (__builtin_fabsf(m->at(k,i))>__builtin_fabsf(m->at(pivot,i))) pivot = k;
        if (pivot!=i) {
            for (int j=0; j<m->cols; ++j) {
                float v = m->at(i,j);
                m->at(i,j) = m->at(pivot,j);
                m->at(pivot,j) = v;
            }
        }
        for (int k=0; k<i; ++k) reduce(i,k);
        float scale = 1.0f/m->at(i,i);
        for (int j=0; j<m->cols; ++j) m->at(i,j) *= scale;
    }
    for (int i=0; i<m->rows; ++i)
        for (int k=i+1; k<m->rows; ++k) reduce(i,k);
}

// @func 0x00a11dd0
void sub_0a11dd0(Matrix* dst,const Matrix* src,float scale)
{
    for (int i=0; i<dst->rows; ++i)
        for (int j=0; j<dst->cols; ++j)
            dst->at(i,j) = scale*src->at(i,j);
}

// @func 0x00a11e60
void sub_0a11e60(Matrix* dst,const Matrix* src,float scale)
{
    sub_0a11dd0(dst,src,scale);
}

// @func 0x00a11ef0
void sub_0a11ef0(Matrix* dst,const Matrix* a,const Matrix* b)
{
    for (int i=0; i<dst->rows; ++i) {
        for (int j=0; j<dst->cols; ++j) {
            float sum = 0;
            for (int k=0; k<a->cols; ++k) sum += a->at(i,k)*b->at(k,j);
            dst->at(i,j) = sum;
        }
    }
}
