/**
 * @file arena.h
 * @brief Allocate many compiler objects and release them as one unit.
 * @ingroup Core
 *
 * An arena keeps earlier allocations at stable addresses. This makes it
 * useful for syntax trees, where one node stores pointers to other nodes.
 */

#ifndef ROCKY_ARENA_H
#define ROCKY_ARENA_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/** Name for a retained buffer from a previous allocation block. */
typedef struct ArenaBlock ArenaBlock;
/** One previous arena buffer retained until the arena is freed. */
struct ArenaBlock {
    ArenaBlock* previous; /**< Older buffer block, or NULL. */
    char* buf;            /**< Buffer owned by this block. */
};

/** Storage for aligned allocations with a shared lifetime. */
typedef struct {
    char* buf;            /**< Current allocation buffer. */
    size_t used;          /**< Bytes used in the current buffer. */
    size_t cap;           /**< Total bytes in the current buffer. */
    ArenaBlock* previous; /**< Older buffers kept for stable pointers. */
} Arena;

/** @brief Starts an arena with an initial buffer capacity. */
static inline void arena_init(Arena* a, size_t cap) {
    *a = (Arena){.buf = malloc(cap), .cap = cap};
}

/**
 * @brief Reserves aligned storage in the arena.
 * @param a Arena that owns the allocation.
 * @param size Requested size in bytes.
 * @return Pointer to uninitialized storage that stays valid until arena_free.
 *
 * The returned address is aligned to 8 bytes. When the current buffer is full,
 * the arena allocates another buffer and keeps the old one in place.
 */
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

/** @brief Frees all buffers and resets the arena to an empty state. */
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
