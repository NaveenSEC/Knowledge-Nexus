/*
 * Topic 25 - C17 / C18 (ISO/IEC 9899:2018)
 * ----------------------------------------
 * A "bug-fix" release: NO new language features. It clarified about 50 defect reports
 * from C11 (for example ATOMIC_VAR_INIT became obsolescent, the meaning of some
 * __STDC_* macros, and details of realloc(ptr, 0)).
 * Why it matters: C17 is the default standard of current GCC/Clang (-std=gnu17) and what
 * Visual Studio's /std:c17 selects. MISRA C:2012 Amendment 4 / MISRA C:2023 cover C11/C17.
 *   __STDC_VERSION__ == 201710L
 *
 * This topic shows how a program can DETECT the standard and optional features at
 * compile time - the portable way to write code for many compilers.
 */
#include "topics.h"

void topic_25_c17(void)
{
    long v = 0;
    title("25 C17 / C18");

#if defined(__STDC_VERSION__)
    v = (long)__STDC_VERSION__;
#endif
    sub("which standard is this build using?");
    printf("  __STDC_VERSION__ = %ld -> %s\n", v,
           v >= 202311L ? "C23" : v >= 201710L ? "C17" : v >= 201112L ? "C11" : v >= 199901L ? "C99" : "C89/C90");
#if defined(_MSC_VER)
    printf("  Microsoft compiler: set C Language Standard = ISO C17 in project properties (/std:c17)\n");
#endif

    sub("optional C11 features this compiler leaves out");
#ifdef __STDC_NO_VLA__
    printf("  __STDC_NO_VLA__      : variable-length arrays NOT supported\n");
#else
    printf("  VLAs                 : supported\n");
#endif
#ifdef __STDC_NO_ATOMICS__
    printf("  __STDC_NO_ATOMICS__  : <stdatomic.h> NOT supported\n");
#else
    printf("  atomics              : supported\n");
#endif
#ifdef __STDC_NO_THREADS__
    printf("  __STDC_NO_THREADS__  : <threads.h> NOT supported\n");
#else
    printf("  <threads.h>          : supported\n");
#endif
#ifdef __STDC_NO_COMPLEX__
    printf("  __STDC_NO_COMPLEX__  : <complex.h> NOT supported\n");
#else
    printf("  complex numbers      : supported\n");
#endif
#ifdef __STDC_IEC_559__
    printf("  __STDC_IEC_559__     : float/double are IEEE 754\n");
#endif
#ifdef __STDC_UTF_16__
    printf("  __STDC_UTF_16__      : char16_t is UTF-16\n");
#endif

    sub("hosted or freestanding?");
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 1
    printf("  hosted implementation (full library, e.g. Windows/Linux)\n");
#else
    printf("  freestanding implementation (bare metal: only a few headers guaranteed)\n");
#endif
    EXPECT(v == 0 || v >= 199409L);
}
