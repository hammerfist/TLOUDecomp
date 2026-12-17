// Reconstruction of TU 1020 (0x98de20..0x98e169, 7 functions) by o55-weap-1.
// No source-path string; the TU follows ndlib/net/facebook.cpp (TU 1019), whose requests use
// these helpers.  The ndlib per-TU helper pair and the HTTP form-field list (Unk_HttpForm,
// unk/sce-net.h): clear, add (at most 16 fields; further adds are ignored), sort by name, and
// a signature: the sorted fields as "name=value" pairs plus a secret, hashed by sub_0c68570
// and printed as two hex qwords.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/sce-net.h"   // Unk_HttpForm, sub_098e000, sub_098e010, sub_0c68570
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

// @func 0x0098de20 sym=_ZL11sub_098de20PcmPKcz
// @func 0x0098dee0 sym=_ZL11sub_098dee0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_098de20, sub_098dee0)

// @func 0x0098e000
void sub_098e000(Unk_HttpForm *pForm)
{
    pForm->count = 0;
}

// @func 0x0098e010
void sub_098e010(Unk_HttpForm *pForm, const char *name, const char *value)
{
    if (pForm->count < 16) {
        pForm->fields[pForm->count].name = name;
        pForm->fields[pForm->count].value = value;
        pForm->count++;
    }
}

// @func 0x0098e030
// qsort comparator: by field name.  External linkage: the image loads its address through
// the GOT before the other arguments [V 0x98e040].
int sub_098e030(const void *a, const void *b)
{
    return strcmp(((const Unk_HttpFormField *)a)->name, ((const Unk_HttpFormField *)b)->name);
}

// @func 0x0098e040
// No recorded callers.
void sub_098e040(Unk_HttpForm *pForm)
{
    qsort(pForm->fields, pForm->count, sizeof(Unk_HttpFormField), sub_098e030);
}

// @func 0x0098e060
// No recorded callers.  pOut receives the digest as "%llx%llx".
void sub_098e060(Unk_HttpForm *pForm, char *pOut, const char *secret)
{
    char buf[0x400];
    memset(buf, 0, sizeof(buf));
    qsort(pForm->fields, pForm->count, sizeof(Unk_HttpFormField), sub_098e030);
    for (int64_t i = 0; i < pForm->count; i++) {
        strcat(buf, pForm->fields[i].name);
        strcat(buf, "=");
        strcat(buf, pForm->fields[i].value);
    }
    strcat(buf, secret);
    uint64_t digest[2];
    sub_0c68570(buf, (uint32_t)strlen(buf), (uint8_t *)digest);
    sprintf(pOut, "%llx%llx", digest[0], digest[1]);
}
