#ifndef A15285BC_497A_47AA_A8D2_18E704E1EC6E
#define A15285BC_497A_47AA_A8D2_18E704E1EC6E

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    uint8_t *buffer;
    uint16_t size;

    volatile uint16_t head;
    volatile uint16_t tail;

} RingBuffer;

void RingBuffer_Init(
    RingBuffer *rb,
    uint8_t *buffer,
    uint16_t size
);

bool RingBuffer_Write(RingBuffer *rb, uint8_t data);
bool RingBuffer_Read(RingBuffer *rb, uint8_t *data);

uint16_t RingBuffer_Available(const RingBuffer *rb);

#endif /* A15285BC_497A_47AA_A8D2_18E704E1EC6E */
