/* White-box regression for the private ECHO image ownership helpers. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int alloc_calls;
static unsigned int free_calls;
static int fail_alloc;
static void *owner;

static void *test_malloc(size_t size)
{
    ++alloc_calls;
    if (fail_alloc)
        return NULL;
    assert(owner == NULL);
    owner = malloc(size);
    return owner;
}

static void test_free(void *ptr)
{
    assert(ptr != NULL && ptr == owner);
    ++free_calls;
    free(ptr);
    owner = NULL;
}

#define malloc test_malloc
#define free test_free
#include "../src/core/echo_transfer.c"
#undef malloc
#undef free

int main(void)
{
    struct echo_image image = {0};

    free_image(&image);
    assert(free_calls == 0U);
    assert(allocate_image(&image) == ECHO_TRANSFER_ERR_ARGUMENT);
    image.range_count = ECHO_MAX_RANGES + 1U;
    assert(allocate_image(&image) == ECHO_TRANSFER_ERR_ARGUMENT);

    image.range_count = 3U;
    image.ranges[0].length = 8UL;
    image.ranges[1].length = 0UL;
    image.ranges[2].length = 4UL;
    assert(allocate_image(&image) == ECHO_TRANSFER_ERR_PROTOCOL);
    image.ranges[0].length = ULONG_MAX;
    image.ranges[1].length = 1UL;
    assert(allocate_image(&image) == ECHO_TRANSFER_ERR_PROTOCOL);
    assert(alloc_calls == 0U);

    image.ranges[0].length = 8UL;
    image.ranges[1].length = 16UL;
    fail_alloc = 1;
    assert(allocate_image(&image) == ECHO_TRANSFER_ERR_MEMORY);
    assert(image.storage == NULL);
    free_image(&image);
    assert(free_calls == 0U);

    fail_alloc = 0;
    assert(allocate_image(&image) == ECHO_TRANSFER_OK);
    assert(alloc_calls == 2U);
    assert(image.ranges[0].data == image.storage);
    assert(image.ranges[1].data == image.storage + 8U);
    assert(image.ranges[2].data == image.storage + 24U);
    image.ranges[2].data[3] = 0x5aU;
    assert(image.storage[27] == 0x5aU);
    assert(allocate_image(&image) == ECHO_TRANSFER_ERR_ARGUMENT);
    free_image(&image);
    assert(image.storage == NULL && owner == NULL);
    assert(image.ranges[0].data == NULL);
    assert(image.ranges[1].data == NULL);
    assert(image.ranges[2].data == NULL);
    free_image(&image);
    assert(free_calls == 1U);
    puts("ECHO image ownership tests passed");
    return 0;
}
