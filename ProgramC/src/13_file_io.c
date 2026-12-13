/*
 * Topic 13 - File I/O
 * -------------------
 * Concepts:
 *   - FILE * from fopen(path, mode). Modes: "r" "w" "a" "r+" ... add "b" for binary
 *   - Always check fopen's result; always fclose
 *   - Text: fprintf / fputs / fgets / fscanf
 *   - Binary: fwrite / fread (exact bytes; struct layout and endianness are platform-specific)
 *   - Position: fseek / ftell / rewind; errors: ferror, feof, perror
 *
 *   program --fwrite--> [ buffer in FILE ] --fflush/fclose--> disk
 */
#include "topics.h"
#include <string.h>
#include <stdlib.h>

typedef struct {
    unsigned id;
    double value;
} Record;

void topic_13_file_io(void)
{
    const char *text_path = "learn_c_demo.txt";
    const char *bin_path = "learn_c_demo.bin";
    FILE *f;
    char line[128];
    int lines = 0, total = 0, n;
    Record out[3] = { { 1, 1.5 }, { 2, 2.5 }, { 3, 3.5 } }, in[3];
    long size;
    size_t got;

    title("13 File I/O");

    sub("write a text file");
    f = fopen(text_path, "w");
    if (!f) { perror("  fopen"); EXPECT(0); return; }
    fprintf(f, "sensor,value\n");
    for (n = 1; n <= 3; n++) fprintf(f, "s%d,%d\n", n, n * 10);
    fclose(f);

    sub("read it back line by line");
    f = fopen(text_path, "r");
    if (!f) { perror("  fopen"); EXPECT(0); return; }
    while (fgets(line, sizeof line, f)) {
        int v;
        lines++;
        line[strcspn(line, "\n")] = '\0';            /* strip newline */
        printf("  line %d: %s\n", lines, line);
        if (sscanf(line, "s%*d,%d", &v) == 1) total += v;
    }
    fclose(f);
    EXPECT(lines == 4 && total == 60);

    sub("binary write and read of structs");
    f = fopen(bin_path, "wb");
    if (!f) { perror("  fopen"); EXPECT(0); return; }
    got = fwrite(out, sizeof out[0], 3, f);
    fclose(f);
    EXPECT(got == 3);

    f = fopen(bin_path, "rb");
    if (!f) { perror("  fopen"); EXPECT(0); return; }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    rewind(f);
    got = fread(in, sizeof in[0], 3, f);
    fclose(f);
    printf("  file size %ld bytes = 3 x %zu, read %zu records, last value %.1f\n", size, sizeof(Record), got, in[2].value);
    EXPECT(got == 3 && in[2].id == 3 && in[2].value == 3.5);

    sub("error handling: missing file");
    f = fopen("does/not/exist.txt", "r");
    if (!f) perror("  expected error");
    EXPECT(f == NULL);

    remove(text_path);
    remove(bin_path);
}
