#include "ringbuffer.h"

void RingBuffer_Init(
    RingBuffer *rb,
    uint8_t *buffer,
    uint16_t size)
{
    rb->buffer = buffer;
    rb->size = size;
    rb->head = 0;
    rb->tail = 0;
}

bool RingBuffer_Write(RingBuffer *rb, uint8_t data)
{
    uint16_t next = (rb->head + 1) % rb->size;

    if (next == rb->tail)
    {
        return false;
    }

    rb->buffer[rb->head] = data;

    rb->head = next;

    return true;
}

bool RingBuffer_Read(RingBuffer *rb, uint8_t *data)
{
    if (rb->head == rb->tail)
    {
        return false;
    }

    *data = rb->buffer[rb->tail];

    rb->tail = (rb->tail + 1) % rb->size;

    return true;
}

uint16_t RingBuffer_Available(const RingBuffer *rb){
    uint16_t head = rb->head;
    uint16_t tail = rb->tail;

    if (head >= tail)
    {
        return head - tail;
    }
    else
    {
        return rb->size - (tail - head);
    }
}