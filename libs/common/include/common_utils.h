
#ifndef UTILS_H
#define UTILS_H

#include "common_types.h"
#include <stddef.h>
#include <stdint.h>

#define MIN(V1, V2) ((V1) < (V2) ? (V1) : (V2))
#define MAX(V1, V2) ((V1) > (V2) ? (V1) : (V2))
#define CLAMP(VAL, MIN_VAL, MAX_VAL) (MIN((MAX_VAL), MAX((MIN_VAL), (VAL))))
#define BOOL2STR(B) ((B) ? "True" : "False")

typedef void (*Callback)(void);
typedef void (*ConsumerCallback)(void *ptr);
typedef void *(*ProducerCallback)(void);
typedef void *(*ProducerConsumerCallback)(void *ptr);

bool feq(float f1, float f2);

void hexdump(uint8_t *buf, uint32_t bufLen);

bool inBounds(int v, int min, int max);

const char *rc2str(rc_t rc);

void *allocateMatrix(int height, int width, int cellSize);

#endif // UTILS_H
