#include "utils.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EM_JS(size_t, used_memory, (), {
  return HEAP8.buffer.byteLength;
});
#else
size_t used_memory() { return (10 * 1024 * 1024); } // 10 MB
#endif

void strmerge_list(char **dest, const char **src, size_t src_num, size_t *buf_size) {
    size_t offset = strlen(*dest);

    for (size_t i = 0; i < src_num; i++) {
        const size_t len = strlen(src[i]);
        const size_t required = offset + len + 1;

        if (required >= *buf_size) {
            *buf_size = required * 2;
            char *tmp = realloc(*dest, *buf_size);
            *dest = tmp;
        }
        memcpy(*dest + offset, src[i], len);
        offset += len;
    }
    (*dest)[offset] = '\0';
}
