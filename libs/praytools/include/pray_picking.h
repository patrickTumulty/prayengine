#ifndef PRAY_PICKING_H
#define PRAY_PICKING_H

#include "raylib.h"
#include <stdbool.h>

/*
 * What a ray hits first, to select things with the mouse. Get the ray from
 * raylib's GetScreenToWorldRay. Its direction has to have a length of 1.
 */

// A box that is turned. Starts at no distance if the ray begins inside of it.
bool prayRayHitsBox(Ray ray, Vector3 center, Quaternion rotation, Vector3 halfSize, float *distance);
bool prayRayHitsPlane(Ray ray, Vector3 point, Vector3 normal, float *distance);
// How close the ray gets to a line between two points, and how far along the ray that is
float prayRayDistanceToSegment(Ray ray, Vector3 from, Vector3 to, float *along);

#endif // PRAY_PICKING_H
