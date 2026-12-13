/*
 * Topic 09 - Structs, unions, enums, bit-fields
 * ---------------------------------------------
 * Concepts:
 *   - struct: groups fields of different types. Access with '.' or '->' (through a pointer)
 *   - typedef gives a type a shorter name
 *   - Padding/alignment: the compiler inserts gaps so each field is aligned. Order fields
 *     from largest to smallest to save space. offsetof() shows where each field lives.
 *   - union: all members share the same memory (size = largest member)
 *   - Tagged union = enum tag + union: a simple "variant" type
 *   - enum: named integer constants
 *   - Bit-fields: pack flags into bits (layout is compiler-specific; avoid for hardware registers
 *     that must match exactly - use masks instead, see topic 17)
 *   - Flexible array member: struct with a variable-size tail
 *
 *   struct Bad { char a; int b; char c; }   ->  a . . . b b b b c . . .   (12 bytes)
 *   struct Good{ int b; char a; char c; }   ->  b b b b a c . .           (8 bytes)
 */
#include "topics.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

struct Bad  { char a; int b; char c; };
struct Good { int b; char a; char c; };

typedef struct {
    char name[16];
    int  id;
    double salary;
} Employee;

typedef enum { SHAPE_CIRCLE, SHAPE_RECT } ShapeKind;

typedef struct {
    ShapeKind kind;                  /* the tag says which union member is valid */
    union {
        struct { double r; } circle;
        struct { double w, h; } rect;
    } u;
} Shape;

static double area(const Shape *s)
{
    switch (s->kind) {
    case SHAPE_CIRCLE: return 3.14159265 * s->u.circle.r * s->u.circle.r;
    case SHAPE_RECT:   return s->u.rect.w * s->u.rect.h;
    }
    return 0.0;
}

typedef struct {
    unsigned int ready   : 1;
    unsigned int error   : 1;
    unsigned int mode    : 2;        /* 0..3 */
    unsigned int counter : 4;        /* 0..15 */
} StatusBits;

typedef struct {
    size_t len;
    char data[];                     /* flexible array member */
} Packet;

void topic_09_structs_unions_enums(void)
{
    Employee e = { "Asha", 7, 55000.0 };
    Employee *pe = &e;
    Employee team[2] = { { "Ravi", 1, 40000.0 }, { .name = "Meena", .id = 2 } };
    Shape shapes[2];
    union { float f; uint32_t bits; } pun;
    StatusBits st = { 0 };
    Packet *pk;

    title("09 Structs, unions, enums");

    sub("struct access with . and ->");
    pe->salary += 5000;
    printf("  %s (id %d) earns %.0f\n", e.name, pe->id, e.salary);
    EXPECT(e.salary == 60000.0);
    EXPECT(team[1].salary == 0.0);           /* unnamed fields are zeroed */

    sub("padding and offsetof");
    printf("  sizeof Bad=%zu  Good=%zu\n", sizeof(struct Bad), sizeof(struct Good));
    printf("  offsetof(Bad, b)=%zu offsetof(Bad, c)=%zu\n", offsetof(struct Bad, b), offsetof(struct Bad, c));
    EXPECT(sizeof(struct Good) <= sizeof(struct Bad));

    sub("tagged union");
    shapes[0].kind = SHAPE_CIRCLE; shapes[0].u.circle.r = 1.0;
    shapes[1].kind = SHAPE_RECT;   shapes[1].u.rect.w = 2.0; shapes[1].u.rect.h = 3.0;
    printf("  circle area %.3f, rect area %.1f\n", area(&shapes[0]), area(&shapes[1]));
    EXPECT(area(&shapes[1]) == 6.0);

    sub("union: see the bits of a float (allowed in C)");
    pun.f = 1.0f;
    printf("  1.0f = 0x%08X (sign 0, exponent 127, mantissa 0)\n", (unsigned)pun.bits);
    EXPECT(pun.bits == 0x3F800000u);

    sub("enum values");
    printf("  SHAPE_CIRCLE=%d SHAPE_RECT=%d\n", SHAPE_CIRCLE, SHAPE_RECT);

    sub("bit-fields");
    st.ready = 1; st.mode = 3; st.counter = 15;
    st.counter++;                             /* wraps within 4 bits */
    printf("  ready=%u mode=%u counter=%u sizeof=%zu\n", st.ready, st.mode, st.counter, sizeof st);
    EXPECT(st.counter == 0 && st.mode == 3);

    sub("flexible array member");
    pk = malloc(sizeof *pk + 6);
    if (pk) {
        pk->len = 6;
        memcpy(pk->data, "CANFD", 6);
        printf("  packet len %zu data %s\n", pk->len, pk->data);
        EXPECT(strcmp(pk->data, "CANFD") == 0);
        free(pk);
    }

    sub("compound literal");
    e = (Employee){ "Kiran", 9, 1.0 };
    EXPECT(e.id == 9);
}
