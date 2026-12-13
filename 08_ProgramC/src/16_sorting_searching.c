/*
 * Topic 16 - Sorting and searching
 * --------------------------------
 * Concepts:
 *   - Bubble / insertion sort: O(n^2), simple, fine for tiny arrays
 *   - Quicksort: O(n log n) average, divide and conquer around a pivot
 *   - qsort() from <stdlib.h> takes a comparator function pointer:
 *        int cmp(const void *a, const void *b)  -> <0, 0, >0
 *   - Binary search: O(log n) on SORTED data; bsearch() in the library
 *
 *   Binary search for 23 in [2 5 8 12 16 23 38 56 72 91]
 *     lo=0 hi=9 mid=4 (16) -> go right
 *     lo=5 hi=9 mid=7 (56) -> go left
 *     lo=5 hi=6 mid=5 (23) -> found
 */
#include "topics.h"
#include <stdlib.h>
#include <string.h>

static void insertion_sort(int *a, int n)
{
    int i;
    for (i = 1; i < n; i++) {
        int key = a[i], j = i - 1;
        while (j >= 0 && a[j] > key) { a[j + 1] = a[j]; j--; }
        a[j + 1] = key;
    }
}

static void quick_sort(int *a, int lo, int hi)
{
    int i = lo, j = hi, pivot;
    if (lo >= hi) return;
    pivot = a[lo + (hi - lo) / 2];
    while (i <= j) {
        while (a[i] < pivot) i++;
        while (a[j] > pivot) j--;
        if (i <= j) { int t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; }
    }
    quick_sort(a, lo, j);
    quick_sort(a, i, hi);
}

static int binary_search(const int *a, int n, int key, int *steps)
{
    int lo = 0, hi = n - 1;
    *steps = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;              /* avoids (lo+hi) overflow */
        (*steps)++;
        if (a[mid] == key) return mid;
        if (a[mid] < key) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);                      /* no overflow, unlike x - y */
}

typedef struct { const char *name; int score; } Player;
static int by_score_desc(const void *a, const void *b)
{
    const Player *p = a, *q = b;
    return (q->score > p->score) - (q->score < p->score);
}

static int sorted(const int *a, int n) { int i; for (i = 1; i < n; i++) if (a[i - 1] > a[i]) return 0; return 1; }

void topic_16_sorting_searching(void)
{
    int a[] = { 38, 5, 91, 12, 72, 2, 56, 16, 23, 8 };
    int b[10], c[10], steps, idx, key = 23, *found;
    Player team[] = { { "Asha", 70 }, { "Ravi", 95 }, { "Meena", 82 } };

    title("16 Sorting and searching");
    memcpy(b, a, sizeof a);
    memcpy(c, a, sizeof a);

    insertion_sort(a, 10);
    quick_sort(b, 0, 9);
    qsort(c, 10, sizeof c[0], cmp_int);
    printf("  sorted: ");
    for (idx = 0; idx < 10; idx++) printf("%d ", c[idx]);
    printf("\n");
    EXPECT(sorted(a, 10) && sorted(b, 10) && sorted(c, 10));

    idx = binary_search(c, 10, key, &steps);
    printf("  binary search for %d -> index %d in %d steps\n", key, idx, steps);
    EXPECT(idx == 5 && steps <= 4);

    found = bsearch(&key, c, 10, sizeof c[0], cmp_int);
    EXPECT(found && *found == 23);

    qsort(team, 3, sizeof team[0], by_score_desc);
    printf("  leaderboard: %s %d, %s %d, %s %d\n", team[0].name, team[0].score, team[1].name, team[1].score,
           team[2].name, team[2].score);
    EXPECT(strcmp(team[0].name, "Ravi") == 0);
}
