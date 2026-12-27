#include <errno.h>
#include <stdlib.h>

void *memalign(size_t alignment, size_t size);

#define MEMALIGN_MAX_ALIGNMENT ((size_t)1 << 24)

void *
aligned_alloc(size_t alignment, size_t size)
{
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        errno = EINVAL;
        return NULL;
    }

    /* malloc() guarantees 4-byte alignment. */
    if (alignment <= 4) {
        return malloc(size);
    }

    /* Keep this limit in sync with library/malloc.c. */
    if (alignment > MEMALIGN_MAX_ALIGNMENT) {
        errno = ENOMEM;
        return NULL;
    }

    return memalign(alignment, size);
}
