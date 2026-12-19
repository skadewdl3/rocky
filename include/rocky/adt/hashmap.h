/** @file hashmap.h
 * @brief Map string keys to caller-owned values.
 * @ingroup Core
 *
 * Each bucket holds a linked list of entries. A lookup hashes the string to
 * find a bucket, then compares full keys in that list.
 */

#ifndef ROCKY_ADT_HASHMAP_H
#define ROCKY_ADT_HASHMAP_H

#include <stddef.h>

/** One key-value entry in a hash map bucket. */
typedef struct HashMapNode {
	const char* key;          /**< Key string; the caller keeps it alive. */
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
 * This does not free key strings or value pointers. The caller owns them.
 */
void free_hashmap(HashMap* map);

/**
 * @brief Gets the value for a key.
 * @return Stored value, or NULL if the key is missing or its value is NULL.
 *
 * Use @ref hashmap_contains to tell a missing key from a stored NULL value.
 */
void* hashmap_get(HashMap* map, const char* key);

/** @brief Returns non-zero when a key is present, even if its value is NULL. */
int hashmap_contains(HashMap* map, const char* key);

/**
 * @brief Inserts a key or replaces its current value.
 *
 * The map stores the key pointer and value pointer. The caller keeps both
 * alive and frees them when appropriate. Allocation failure leaves the map
 * unchanged.
 */
void hashmap_set(HashMap* map, const char* key, void* value);

/**
 * @brief Removes a key from the map.
 * @return Removed value, or NULL if the key is missing or stores NULL.
 *
 * Ownership of a removed value remains with the caller.
 */
void* hashmap_delete(HashMap* map, const char* key);

#endif
