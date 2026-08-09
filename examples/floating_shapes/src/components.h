
#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "common_type.h"

typedef struct FloatingObject
{
    float frequency;
    float amplitude;
    float phase;
} FloatingObject;

DECLARE_TYPE(FloatingObject);

void registerComponents();

#endif // COMPONENTS_H
