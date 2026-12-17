#include "ringbuffer.h"
#include <stddef.h>

bool ringbuffer_init(ringbuffer_t * ring, uint8_t * storage, uint32_t capacity)
{
    if ((NULL == ring) || (NULL == storage) || (capacity < 2U))
    {
        return false;
    }

    ring->data = storage;
    ring->capacity = capacity;
    ring->head = 0U;
    ring->tail = 0U;
    return true;
}

static uint32_t advance(uint32_t index, uint32_t capacity)
{
    return (index + 1U == capacity) ? 0U : index + 1U;
}

/* C99: use GCC atomics so each side publishes its index only after accessing
 * the slot. The other side acquires that index before reusing the slot. */
bool ringbuffer_push(ringbuffer_t * ring, uint8_t byte)
{
    uint32_t head = __atomic_load_n(&ring->head, __ATOMIC_RELAXED);
    uint32_t next = advance(head, ring->capacity);
    if (next == __atomic_load_n(&ring->tail, __ATOMIC_ACQUIRE))
    {
        return false;
    }

    ring->data[head] = byte;
    __atomic_store_n(&ring->head, next, __ATOMIC_RELEASE);
    return true;
}

bool ringbuffer_pop(ringbuffer_t * ring, uint8_t * byte)
{
    uint32_t tail = __atomic_load_n(&ring->tail, __ATOMIC_RELAXED);
    if (tail == __atomic_load_n(&ring->head, __ATOMIC_ACQUIRE))
    {
        return false;
    }

    *byte = ring->data[tail];
    __atomic_store_n(&ring->tail, advance(tail, ring->capacity), __ATOMIC_RELEASE);
    return true;
}
