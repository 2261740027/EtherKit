#ifndef RINGBUFFER_H_
#define RINGBUFFER_H_

#include <stdbool.h>
#include <stdint.h>

/* Single producer, single consumer. Initialize before enabling the producer.
 * Storage is caller-owned; one byte is reserved to distinguish full from empty. */
typedef struct
{
    uint8_t * data;
    uint32_t capacity;
    uint32_t head;
    uint32_t tail;
} ringbuffer_t;

bool ringbuffer_init(ringbuffer_t * ring, uint8_t * storage, uint32_t capacity);
bool ringbuffer_push(ringbuffer_t * ring, uint8_t byte);
bool ringbuffer_pop(ringbuffer_t * ring, uint8_t * byte);

#endif /* RINGBUFFER_H_ */
