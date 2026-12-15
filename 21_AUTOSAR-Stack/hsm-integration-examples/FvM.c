#include "FvM.h"

static uint64 txCounter[FVM_NUM_IDS];   /* persisted in NvM at POST_RUN */
static uint64 rxLatest[FVM_NUM_IDS];    /* latest ACCEPTED freshness per ID */

static void put64(uint8* b, uint64 v) { for (int i = 7; i >= 0; i--) { b[i] = (uint8)v; v >>= 8; } }
static uint64 get64(const uint8* b) { uint64 v = 0; for (int i = 0; i < 8; i++) { v = (v << 8) | b[i]; } return v; }

void FvM_NvMRestore(uint16 id, uint64 tx, uint64 rx) { if (id < FVM_NUM_IDS) { txCounter[id] = tx; rxLatest[id] = rx; } }

void FvM_NvMGet(uint16 id, uint64* tx, uint64* rx) { if (id < FVM_NUM_IDS) { *tx = txCounter[id]; *rx = rxLatest[id]; } }

Std_ReturnType SecOC_GetTxFreshness(uint16 id, uint8* fv, uint32* fvLenBits)
{
    if (id >= FVM_NUM_IDS || *fvLenBits < 64u) { return E_NOT_OK; }
    txCounter[id]++;                                   /* never reuse a value */
    put64(fv, txCounter[id]);
    *fvLenBits = 64u;
    return E_OK;
}

Std_ReturnType SecOC_GetRxFreshness(uint16 id, const uint8* trunc, uint32 truncBits,
                                    uint16 attempt, uint8* fv, uint32* fvLenBits)
{
    uint64 latest, cand, mask;
    if (id >= FVM_NUM_IDS || truncBits != FVM_TRUNC_BITS || *fvLenBits < 64u) { return E_NOT_OK; }
    latest = rxLatest[id];
    mask = (1ull << FVM_TRUNC_BITS) - 1u;
    cand = (latest & ~mask) | (uint64)(trunc[0] & mask);   /* replace LSBs */
    if (cand <= latest) { cand += (mask + 1u); }            /* LSBs wrapped */
    cand += (uint64)attempt * (mask + 1u);                  /* next candidate per retry */
    if (cand <= latest || (cand - latest) > FVM_ACCEPT_WINDOW) { return E_NOT_OK; } /* replay / too far */
    put64(fv, cand);
    *fvLenBits = 64u;
    return E_OK;
}

void FvM_RxVerified(uint16 id, const uint8 fv[8])
{
    uint64 v = get64(fv);
    if (id < FVM_NUM_IDS && v > rxLatest[id]) { rxLatest[id] = v; }   /* only moves forward */
}
