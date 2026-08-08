
#ifndef PRAY_ENTITY_UTILS_H
#define PRAY_ENTITY_UTILS_H

#include "common_types.h"
#include "logging_facade.h"

constexpr u32 MAX_COMPONENT_COUNT = 10;

#define parseIds(FIRST_ARG, CONTAINER, CONTAINER_COUNT, RET)                                                                \
    va_list args;                                                                                                      \
    va_start(args, (FIRST_ARG));                                                                                       \
    u32 cidTmp = 0;                                                                                                    \
    while ((cidTmp = va_arg(args, u32)) != 0)                                                                          \
    {                                                                                                                  \
        (CONTAINER)[(CONTAINER_COUNT)++] = cidTmp;                                                                     \
        if ((CONTAINER_COUNT) == MAX_COMPONENT_COUNT && cidTmp != 0)                                                   \
        {                                                                                                              \
            lfLogError("Unable to initialize entity with more than %d components", MAX_COMPONENT_COUNT);               \
            return (RET);                                                                                            \
        }                                                                                                              \
    }                                                                                                                  \
    va_end(args);

#endif // PRAY_ENTITY_UTILS_H
