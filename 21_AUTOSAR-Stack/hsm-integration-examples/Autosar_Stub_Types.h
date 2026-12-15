/* Minimal AUTOSAR-like types for a HOST build of the examples.
 * Names and values follow the public AUTOSAR SWS (Std_Types, Crypto_GeneralTypes,
 * Dcm). In a real ECU these come from your BSW vendor's headers. */
#ifndef AUTOSAR_STUB_TYPES_H
#define AUTOSAR_STUB_TYPES_H
#include <stdint.h>
#include <stddef.h>

typedef uint8_t  uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;
typedef uint8    boolean;
#define TRUE  1u
#define FALSE 0u

typedef uint8 Std_ReturnType;
#define E_OK     ((Std_ReturnType)0x00u)
#define E_NOT_OK ((Std_ReturnType)0x01u)

/* Crypto_GeneralTypes */
typedef uint8 Crypto_OperationModeType;
#define CRYPTO_OPERATIONMODE_START      ((Crypto_OperationModeType)0x01u)
#define CRYPTO_OPERATIONMODE_UPDATE     ((Crypto_OperationModeType)0x02u)
#define CRYPTO_OPERATIONMODE_FINISH     ((Crypto_OperationModeType)0x04u)
#define CRYPTO_OPERATIONMODE_SINGLECALL ((Crypto_OperationModeType)0x07u)

typedef uint8 Crypto_VerifyResultType;
#define CRYPTO_E_VER_OK     ((Crypto_VerifyResultType)0x00u)
#define CRYPTO_E_VER_NOT_OK ((Crypto_VerifyResultType)0x01u)

/* Dcm types */
typedef uint8 Dcm_OpStatusType;
#define DCM_INITIAL ((Dcm_OpStatusType)0x00u)
#define DCM_PENDING ((Dcm_OpStatusType)0x01u)
typedef uint8 Dcm_NegativeResponseCodeType;
#define DCM_E_INVALIDKEY                   ((Dcm_NegativeResponseCodeType)0x35u)
#define DCM_E_EXCEEDNUMBEROFATTEMPTS       ((Dcm_NegativeResponseCodeType)0x36u)
#define DCM_E_REQUIREDTIMEDELAYNOTEXPIRED  ((Dcm_NegativeResponseCodeType)0x37u)
#define DCM_E_CONDITIONSNOTCORRECT         ((Dcm_NegativeResponseCodeType)0x22u)
#define DCM_E_COMPARE_KEY_FAILED ((Std_ReturnType)0x0Bu)  /* return value of CompareKey */

#endif
