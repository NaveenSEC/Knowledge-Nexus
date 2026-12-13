/* 11_scope_helper.c - a second translation unit used by topic 11 to show linkage. */
#include "topics.h"

int shared_counter = 0;              /* external linkage: visible to other files via 'extern' */
static int private_counter = 0;      /* internal linkage: only this file can see it          */

int helper_increment(void)
{
    private_counter++;
    return ++shared_counter;
}
