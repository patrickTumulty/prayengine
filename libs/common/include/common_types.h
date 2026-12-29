
#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include "crox_types.h"
#include <stddef.h>
#include <stdint.h>

typedef struct
{
    int x;
    int y;
} Position;

typedef struct
{
    int x;
    int y;
} Point2;

#define POINT2(X, Y) ((Point2){.x = (X), .y = (Y)})
#define POINT2_EQ(P1, P2) (((P1).x == (P2).x) && ((P1).y == (P2).y))

typedef struct
{
    int x;
    int y;
    int z;
} Point3;

#define POINT3(X, Y, Z) ((Point3){.x = (X), .y = (Y), .z = (Z)})
#define PIONT3_EQ(P1, P2) (((P1).x == (P2).x) && ((P1).y == (P2).y) && ((P1).z == (P2).z))

typedef struct
{
    int min;
    int max;
} IntRange;

#define INT_RANGE(MIN, MAX) ((IntRange){.min = (MIN), .max = (MAX)})

typedef struct
{
    float min;
    float max;
} FloatRange;

#define FLOAT_RANGE(MIN, MAX) ((FloatRange){.min = (MIN), .max = (MAX)})

/*
 * Base integer types and rc_t come from crox. These are the extra return codes
 * the engine needs. They start well past the crox values so that crox can add
 * codes without colliding.
 */
#define RC_OUT_OF_BOUNDS ((rc_t)1000)
#define RC_NOT_FOUND ((rc_t)1001)
#define RC_STILL_IN_USE ((rc_t)1002)

#define RETURN_IF_ERROR(RC)                                                                                            \
    if ((RC) != RC_OK)                                                                                                 \
    return (RC)

typedef void (*Consumer)(void *);

#endif
