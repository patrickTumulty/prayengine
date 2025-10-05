
#include "common_random.h"
#include <stdint.h>
#include <stdlib.h>

/**
 * @brief random float 
 *
 * @param[[in]] min min inclusive 
 * @param[[in]] max max exclusive 
 * @return random float 
 */
float randomFloat(float min, float max)
{
    float normalized = (float) random() / (float) RAND_MAX;
    return min + (normalized * (max - min));
}

/**
 * @brief random int 
 *
 * @param[[in]] min min inclusive 
 * @param[[in]] max max exclusive 
 * @return random int
 */
int randomInt(int min, int max)
{
    double normalized = (double) random() / ((double) RAND_MAX + 1.0);
    return (int) (min + (normalized * (max - min)));
}
