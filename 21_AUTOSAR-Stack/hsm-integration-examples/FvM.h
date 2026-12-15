/* Freshness Value Manager (FVM): implements the SecOC freshness callouts.
 * Prototypes as in the AUTOSAR SWS SecOC (SecOCQueryFreshnessValue = CFUNC). */
#ifndef FVM_H
#define FVM_H
#include "Autosar_Stub_Types.h"

#define FVM_NUM_IDS          2u
#define FVM_TRUNC_BITS       8u        /* SecOCFreshnessValueTruncLength */
#define FVM_ACCEPT_WINDOW    0x400u    /* max distance a received FV may be ahead */

Std_ReturnType SecOC_GetTxFreshness(uint16 SecOCFreshnessValueID,
                                    uint8* SecOCFreshnessValue,
                                    uint32* SecOCFreshnessValueLength);
Std_ReturnType SecOC_GetRxFreshness(uint16 SecOCFreshnessValueID,
                                    const uint8* SecOCTruncatedFreshnessValue,
                                    uint32 SecOCTruncatedFreshnessValueLength,
                                    uint16 SecOCAuthVerifyAttempts,
                                    uint8* SecOCFreshnessValue,
                                    uint32* SecOCFreshnessValueLength);
/* Called after successful MAC verification (via SecOC verification-status callout) */
void FvM_RxVerified(uint16 id, const uint8 fv[8]);
/* NvM hooks: counters must survive resets */
void FvM_NvMRestore(uint16 id, uint64 txCounter, uint64 rxLatest);
void FvM_NvMGet(uint16 id, uint64* txCounterOut, uint64* rxLatestOut);
#endif
