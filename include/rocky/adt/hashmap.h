/** @file hashmap.h
 * @brief Map caller-owned keys to caller-owned values.
 * @ingroup Core
 *
 * Each bucket holds a linked list of entries. Keys can be C strings or byte
 * slices. The caller keeps key bytes and values alive while the map uses them.
 */

#ifndef ROCKY_ADT_HASHMAP_H
#define ROCKY_ADT_HASHMAP_H

#include <stdbool.h>
#include <stddef.h>

/** A key made from a byte range. The map does not copy the bytes. */
typedef struct {
	const void* data; /**< First key byte. May be NULL for an empty key. */
	size_t length;    /**< Number of bytes to hash and compare. */
} HashMapKey;

/** One key-value entry in a hash map bucket. */
typedef struct HashMapNode {
	HashMapKey key;           /**< Key byte range; the caller keeps it alive. */
	void* value;              /**< Value pointer; ownership stays with caller. */
	struct HashMapNode* next; /**< Next entry that hashes to this bucket. */
} HashMapNode;

/** Hash table with separate chaining for keys that share a bucket. */
typedef struct HashMap {
	int size;               /**< Number of keys in the map. */
	int capacity;           /**< Number of buckets. */
	HashMapNode** buckets;  /**< Bucket heads; each head starts a linked list. */
} HashMap;

/**
 * @brief Creates an empty map.
 * @param capacity Number of buckets; values at or below zero use 16.
 * @return New map, or NULL if allocation fails.
 */
HashMap* create_hashmap(int capacity);

/**
 * @brief Frees the map, its entries, and its bucket array.
 *
 * This does not free key bytes or value pointers. The caller owns them.
 */
void free_hashmap(HashMap* map);

/**
 * @brief Looks up a key by its length and byte contents.
 * @return Stored value, or NULL for a missing key or invalid input.
 *
 * Use @ref hashmap_contains_key to distinguish a stored NULL from a missing key.
 */
void* hashmap_get_key(HashMap* map, HashMapKey key);

/** Returns 1 for a stored key, even if its value is NULL, and 0 otherwise. */
int hashmap_contains_key(HashMap* map, HashMapKey key);

/**
 * @brief Inserts a byte range as a key or updates the value of an existing key.
 * @return false for invalid input or allocation failure, otherwise true.
 *
 * The map keeps the original key pointer on update. Keep the stored bytes
 * valid and unchanged until you remove the key or free the map.
 */
bool hashmap_set_key(HashMap* map, HashMapKey key, void* value);

/**
 * @brief Removes the entry without freeing the key bytes or value.
 * @return Previous value, or NULL for a missing key, a NULL value, or invalid input.
 */
void* hashmap_delete_key(HashMap* map, HashMapKey key);

/**
 * @brief Gets the value for a null-terminated string key.
 * @return Stored value, or NULL if the key is missing or its value is NULL.
 *
 * Use @ref hashmap_contains to tell a missing key from a stored NULL value.
 */
void* hashmap_get(HashMap* map, const char* key);

/** @brief Returns non-zero when a string key is present, even if its value is NULL. */
int hashmap_contains(HashMap* map, const char* key);

/**
 * @brief Inserts a string key or replaces its current value.
 *
 * The map stores the key pointer and value pointer. The caller keeps both
 * alive and frees them when appropriate. Allocation failure leaves the map
 * unchanged.
 */
void hashmap_set(HashMap* map, const char* key, void* value);

/**
 * @brief Removes a string key from the map.
 * @return Removed value, or NULL if the key is missing or stores NULL.
 *
 * Ownership of a removed value remains with the caller.
 */
void* hashmap_delete(HashMap* map, const char* key);

#endif
