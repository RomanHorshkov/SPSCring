/**
 * @file spscring.h
 * @brief Single-producer single-consumer (SPSC) ring buffer API.
 *
 * Constraints:
 * - Exactly one producer thread and one consumer thread.
 * - Capacity must be a power of two.
 * - Elements stored are `int` values.
 * - Indices are 64-bit and wrap-safe when used through this API.
 * - Initialization rejects targets where either 64-bit atomic counter is not lock-free.
 *
 * Correctness:
 * - Empty when `head == tail`.
 * - Full when `(tail - head) == size`.
 * - Indexing uses `index & (size - 1)` only for addressing.
 *
 * Threading:
 * - `spsc_ring_init` and `spsc_ring_destroy` are not thread-safe.
 * - `spsc_ring_push` is producer-only.
 * - `spsc_ring_pop` is consumer-only.
 * - `spsc_ring_size` is a snapshot and may change concurrently.
 * - `spsc_ring_reset` is not thread-safe.
 *
 * Lock-free target policy:
 * - `spsc_ring_init` checks the two actual `_Atomic uint64_t` objects with C11
 *   `atomic_is_lock_free` and returns NULL if either is lock-backed.
 * - Project production builds define `SPSC_REQUIRE_ALWAYS_LOCK_FREE`; GCC/Clang
 *   then reject an unsupported target while compiling the library.
 *
 * @author  Roman Horshkov <https://github.com/RomanHorshkov>
 * @date    november 2025
 */
#ifndef SPSC_RING_H
#define SPSC_RING_H

/*****************************************************************************************************************************************
 * INCLUDES
 *****************************************************************************************************************************************
 */

#include <stdint.h>

/*****************************************************************************************************************************************
 * PUBLIC TYPES
 *****************************************************************************************************************************************
 */

/**
 * @brief Opaque ring buffer handle.
 */
typedef struct spsc_ring spsc_ring_t;

/*****************************************************************************************************************************************
 * PUBLIC FUNCTION DECLARATIONS
 *****************************************************************************************************************************************
 */

/**
 * @brief Create and initialize a ring buffer.
 *
 * @param capacity Number of elements the ring can hold. Must be a power of two.
 * @return Pointer to a new ring on success, or NULL on invalid capacity,
 *         allocation failure, or a target without lock-free 64-bit atomics.
 *
 * @note `capacity` must fit into platform allocation limits
 *       (i.e., `capacity * sizeof(int)` must fit in `size_t`).
 */
spsc_ring_t* spsc_ring_init(uint64_t capacity);

/**
 * @brief Push an element into the ring (producer-side).
 *
 * @param ring Ring buffer instance.
 * @param fd   Value to store.
 * @return 0 on success, -1 if the ring is full or the ring pointer is NULL.
 *
 * @note Must be called only by the single producer thread.
 */
int spsc_ring_push(spsc_ring_t* ring, int fd);

/**
 * @brief Pop an element from the ring (consumer-side).
 *
 * @param ring   Ring buffer instance.
 * @param out_fd Output location for the value. May be NULL to discard.
 * @return 0 on success, -1 if the ring is empty or the ring pointer is NULL.
 *
 * @note Must be called only by the single consumer thread.
 */
int spsc_ring_pop(spsc_ring_t* ring, int* out_fd);

/**
 * @brief Check whether the ring is empty.
 *
 * @param ring Ring buffer instance.
 * @return 1 if empty, 0 otherwise. Returns 1 if `ring` is NULL (nothing to pop), matching MPSCring.
 */
int spsc_ring_is_empty(spsc_ring_t* ring);

/**
 * @brief Check whether the ring is full.
 *
 * @param ring Ring buffer instance.
 * @return 1 if full, 0 otherwise. Returns 0 if `ring` is NULL.
 */
int spsc_ring_is_full(spsc_ring_t* ring);

/**
 * @brief Return the fixed capacity of the ring.
 *
 * @param ring Ring buffer instance.
 * @return Capacity, or 0 if `ring` is NULL.
 */
uint64_t spsc_ring_capacity(const spsc_ring_t* ring);

/**
 * @brief Return the current number of stored elements.
 *
 * @param ring Ring buffer instance.
 * @return Current size, or 0 if `ring` is NULL.
 *
 * @note The value is a snapshot and may change concurrently.
 */
uint64_t spsc_ring_size(const spsc_ring_t* ring);

/**
 * @brief Reset the ring to an empty state.
 *
 * @param ring Ring buffer instance. Safe to pass NULL.
 *
 * @note Not thread-safe. Call only when producer/consumer are stopped.
 */
void spsc_ring_reset(spsc_ring_t* ring);

/**
 * @brief Destroy a ring buffer and set the caller's pointer to NULL.
 *
 * @param ring Pointer to the ring pointer. Safe to pass NULL.
 */
void spsc_ring_destroy(spsc_ring_t** ring);

#endif /* SPSC_RING_H */
