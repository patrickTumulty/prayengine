
#include "common_utils.h"
#include "tmem.h"
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void hexdump(uint8_t *buf, uint32_t bufLen)
{
    constexpr int cols = 16;
    int rows = bufLen / cols;
    if (bufLen % 16 != 0)
        rows++;
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            int index = (i * 16) + j;
            char repr[4] = {0};
            if (index < bufLen)
            {
                snprintf(repr, sizeof(repr), "%02X ", buf[index]);
            }
            else
            {
                snprintf(repr, sizeof(repr), "   ");
            }
            printf("%s", repr);
        }
        printf("\n");
    }
}

bool inBounds(int v, int min, int max)
{
    return min <= v && v < max;
}

const char *rc2str(rc_t rc)
{
    switch ((int)rc)
    {
    case RC_OK:
        return "OK";
    case RC_ERROR:
        return "ERROR";
    case RC_NOT_INITIALIZED:
        return "NOT_INITIALIZED";
    case RC_MEM_ALLOC_ERROR:
        return "MEM_ALLOC_ERROR";
    case RC_BAD_INPUT_ARG:
        return "BAD_INPUT_ARG";
    case RC_OUT_OF_BOUNDS:
        return "OUT_OF_BOUNDS";
    case RC_NOT_FOUND:
        return "NOT_FOUND";
    case RC_NOT_ALLOWED:
        return "NOT_ALLOWED";
    case RC_ALREADY_DONE:
        return "ALREADY_DONE";
    case RC_STILL_IN_USE:
        return "STILL_IN_USE";
    default:
        return "UNKNOWN";
    }
}

bool feq(float f1, float f2)
{
    return fabs(f1 - f2) < FLT_EPSILON;
}

void *allocateMatrix(int height, int width, int cellSize)
{
    u32 totalBytes = cellSize * ((u64)width * height);
    totalBytes += height * sizeof(void *);

    u8 *data = tmemcalloc(1, totalBytes);
    if (data == nullptr)
    {
        return nullptr;
    }

    u8 **mat = (u8 **)data;
    u8 *cells = data + (sizeof(void *) * height);
    for (u64 i = 0; i < height; i++)
    {
        mat[i] = &cells[i * width * cellSize];
    }

    return (void *)mat;
}
