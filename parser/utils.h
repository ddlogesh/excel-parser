#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define count(arr) (sizeof(arr)/sizeof(arr[0]))

#define throw_error(msg) fprintf(stderr, "ERR: %s\n", msg)

#define strmerge(dest, buf_size, ...)                           \
    do {                                                        \
        const char *origin[] = { __VA_ARGS__ };                 \
        strmerge_list(dest, origin, count(origin), buf_size);   \
    } while (0)

size_t used_memory();
void strmerge_list(char **dest, const char **origin, size_t origin_size, size_t *buf_size);

#endif
