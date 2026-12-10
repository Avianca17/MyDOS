#include "malloc.h"
#include <string.h>

#define MYDOS_HEAP_SIZE (16u * 1024u * 1024u)
#define MYDOS_ALLOC_ALIGN 8u
#define MYDOS_BLOCK_MAGIC 0x4D594448u

typedef struct malloc_block
{
    size_t size;
    size_t magic;
    struct malloc_block *previous;
    struct malloc_block *next;
    int free;
    size_t reserved;
} malloc_block_t;

static unsigned char malloc_arena[MYDOS_HEAP_SIZE] __attribute__((aligned(MYDOS_ALLOC_ALIGN)));
static malloc_block_t *malloc_first;

static size_t malloc_align(size_t size)
{
    if (size > (size_t)-MYDOS_ALLOC_ALIGN)
    {
        return 0;
    }
    return (size + (MYDOS_ALLOC_ALIGN - 1u)) & ~(size_t)(MYDOS_ALLOC_ALIGN - 1u);
}

static void malloc_init(void)
{
    if (malloc_first != 0)
    {
        return;
    }

    malloc_first = (malloc_block_t *)(void *)malloc_arena;
    malloc_first->size = sizeof(malloc_arena) - sizeof(malloc_block_t);
    malloc_first->magic = MYDOS_BLOCK_MAGIC;
    malloc_first->previous = 0;
    malloc_first->next = 0;
    malloc_first->free = 1;
}

static void malloc_split(malloc_block_t *block, size_t size)
{
    size_t remaining = block->size - size;
    if (remaining <= sizeof(malloc_block_t) + MYDOS_ALLOC_ALIGN)
    {
        return;
    }

    malloc_block_t *split = (malloc_block_t *)(void *)((unsigned char *)(block + 1) + size);
    split->size = remaining - sizeof(malloc_block_t);
    split->magic = MYDOS_BLOCK_MAGIC;
    split->previous = block;
    split->next = block->next;
    split->free = 1;

    if (block->next != 0)
    {
        block->next->previous = split;
    }
    block->size = size;
    block->next = split;
}

static void malloc_merge_next(malloc_block_t *block)
{
    malloc_block_t *next = block->next;
    if (next == 0 || !next->free)
    {
        return;
    }

    block->size += sizeof(malloc_block_t) + next->size;
    block->next = next->next;
    if (next->next != 0)
    {
        next->next->previous = block;
    }
    next->magic = 0;
}

void *malloc(size_t size)
{
    if (size == 0)
    {
        size = 1;
    }
    size = malloc_align(size);
    if (size == 0)
    {
        return 0;
    }

    malloc_init();
    malloc_block_t *block = malloc_first;
    while (block != 0)
    {
        if (block->magic == MYDOS_BLOCK_MAGIC &&
            block->free && block->size >= size)
        {
            malloc_split(block, size);
            block->free = 0;
            return block + 1;
        }
        block = block->next;
    }
    return 0;
}

void free(void *pointer)
{
    if (pointer == 0)
    {
        return;
    }

    malloc_block_t *block = ((malloc_block_t *)pointer) - 1;
    if ((unsigned char *)block < malloc_arena ||
        (unsigned char *)block >= malloc_arena + sizeof(malloc_arena) ||
        block->magic != MYDOS_BLOCK_MAGIC ||
        block->free)
    {
        return;
    }

    block->free = 1;
    if (block->next != 0 && block->next->free)
    {
        malloc_merge_next(block);
    }
    if (block->previous != 0 && block->previous->free)
    {
        malloc_merge_next(block->previous);
    }
}

void *calloc(size_t count, size_t size)
{
    if (size != 0 && count > (size_t)-1 / size)
    {
        return 0;
    }

    size_t total = count * size;
    void *result = malloc(total);
    if (result != 0)
    {
        memset(result, 0, total);
    }
    return result;
}

void *realloc(void *pointer, size_t size)
{
    if (pointer == 0)
    {
        return malloc(size);
    }
    if (size == 0)
    {
        free(pointer);
        return 0;
    }

    size = malloc_align(size);
    if (size == 0)
    {
        return 0;
    }

    malloc_block_t *block = ((malloc_block_t *)pointer) - 1;
    if ((unsigned char *)block < malloc_arena ||
        (unsigned char *)block >= malloc_arena + sizeof(malloc_arena) ||
        block->magic != MYDOS_BLOCK_MAGIC ||
        block->free)
    {
        return 0;
    }

    if (block->size >= size)
    {
        malloc_split(block, size);
        if (block->next != 0 && block->next->free)
        {
            malloc_merge_next(block->next);
        }
        return pointer;
    }

    if (block->next != 0 && block->next->free &&
        block->size + sizeof(malloc_block_t) + block->next->size >= size)
    {
        malloc_merge_next(block);
        malloc_split(block, size);
        return pointer;
    }

    void *replacement = malloc(size);
    if (replacement == 0)
    {
        return 0;
    }
    memcpy(replacement, pointer, block->size < size ? block->size : size);
    free(pointer);
    return replacement;
}
