#ifndef ROCKY_ARENA_H
#define ROCKY_ARENA_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct ArenaBlock ArenaBlock;
struct ArenaBlock {
    ArenaBlock* previous;
    char* buf;
};

typedef struct {
    char* buf;
    size_t used;
    size_t cap;
    ArenaBlock* previous;
} Arena;

static inline void arena_init(Arena* a, size_t cap) {
    *a = (Arena){.buf = malloc(cap), .cap = cap};
}

static inline void* arena_alloc(Arena* a, size_t size) {
    if (size > SIZE_MAX - 7) {
        fprintf(stderr, "error: arena allocation is too large\n");
        exit(1);
    }
    size = (size + 7) & ~(size_t)7;
    if (!a->buf || size > a->cap - a->used) {
        // Old blocks must stay in place because the tree stores pointers into them.
        size_t capacity = size > a->cap ? size : a->cap;
        ArenaBlock* previous = malloc(sizeof(*previous));
        char* buf = malloc(capacity);
        if (!previous || !buf) {
            fprintf(stderr, "error: out of memory\n");
            exit(1);
        }
        *previous = (ArenaBlock){a->previous, a->buf};
        *a = (Arena){.buf = buf, .cap = capacity, .previous = previous};
    }
    void* ptr = a->buf + a->used;
    a->used += size;
    return ptr;
}

static inline void arena_free(Arena* a) {
    free(a->buf);
    ArenaBlock* block = a->previous;
    while (block) {
        ArenaBlock* previous = block->previous;
        free(block->buf);
        free(block);
        block = previous;
    }
    *a = (Arena){0};
}

#endif
