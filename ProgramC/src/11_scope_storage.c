/*
 * Topic 11 - Scope, storage duration, linkage, qualifiers
 * -------------------------------------------------------
 * Concepts:
 *   Scope (where a name is visible): block { }, function, file
 *   Storage duration (how long it lives):
 *       automatic  - local variables, live until the block ends (stack)
 *       static     - whole program run (globals, 'static' locals)
 *       allocated  - malloc until free (heap)
 *   Linkage (can other .c files see it?):
 *       external   - global variables and functions (default)
 *       internal   - 'static' at file level: private to the file
 *       none       - local variables
 *   Qualifiers:
 *       const    - read-only through this name
 *       volatile - value may change outside the program's control (hardware register, ISR);
 *                  the compiler must re-read it every time (topic 20)
 *       register - historical hint, ignored by modern compilers
 *
 *    main.c / 11_scope_storage.c          11_scope_helper.c
 *    extern int shared_counter;  ------>  int shared_counter;        (external linkage)
 *                                         static int private_counter (internal: hidden)
 */
#include "topics.h"

static int file_private = 5;                 /* internal linkage */

static int counter_with_static(void) { static int n; return ++n; }
static int counter_with_auto(void)   { int n = 0;    return ++n; }

void topic_11_scope_storage(void)
{
    int x = 1;
    int r1, r2;

    title("11 Scope and storage");

    sub("block scope and shadowing");
    {
        int x = 2;                           /* shadows the outer x (compilers can warn: /W4) */
        printf("  inner x = %d\n", x);
        EXPECT(x == 2);
    }
    printf("  outer x = %d\n", x);
    EXPECT(x == 1);

    sub("static vs automatic local");
    counter_with_static(); r1 = counter_with_static();
    counter_with_auto();   r2 = counter_with_auto();
    printf("  static counter after 2 calls: %d, auto counter: %d\n", r1, r2);
    EXPECT(r1 == 2 && r2 == 1);

    sub("external linkage across files");
    helper_increment();
    helper_increment();
    printf("  shared_counter (defined in 11_scope_helper.c) = %d\n", shared_counter);
    EXPECT(shared_counter >= 2);

    sub("file-level static");
    printf("  file_private = %d (no other file can use this name)\n", file_private);

    sub("const");
    {
        const int limit = 10;
        /* limit = 11;  -> compile error: assignment of read-only variable */
        EXPECT(limit == 10);
    }
}
