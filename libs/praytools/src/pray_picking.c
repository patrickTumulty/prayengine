#include "pray_picking.h"
#include "raymath.h"

bool prayRayHitsBox(Ray ray, Vector3 center, Quaternion rotation, Vector3 halfSize, float *distance)
{
    Quaternion toBox = QuaternionInvert(rotation);
    Vector3 origin = Vector3RotateByQuaternion(Vector3Subtract(ray.position, center), toBox);
    Vector3 direction = Vector3RotateByQuaternion(ray.direction, toBox);
    const float from[] = {origin.x, origin.y, origin.z};
    const float along[] = {direction.x, direction.y, direction.z};
    const float half[] = {halfSize.x, halfSize.y, halfSize.z};
    float entry = 0;
    float exit = INFINITY;
    for (int i = 0; i < 3; i++)
    {
        if (fabsf(along[i]) < EPSILON)
        {
            if (fabsf(from[i]) > half[i])
            {
                return false;
            }
            continue;
        }
        float a = (-half[i] - from[i]) / along[i];
        float b = (half[i] - from[i]) / along[i];
        entry = fmaxf(entry, fminf(a, b));
        exit = fminf(exit, fmaxf(a, b));
    }
    *distance = entry;
    return entry <= exit;
}

bool prayRayHitsPlane(Ray ray, Vector3 point, Vector3 normal, float *distance)
{
    const float ALMOST_PARALLEL = 1e-4f;
    float approach = Vector3DotProduct(ray.direction, normal);
    if (fabsf(approach) < ALMOST_PARALLEL)
    {
        return false;
    }
    *distance = Vector3DotProduct(Vector3Subtract(point, ray.position), normal) / approach;
    return *distance >= 0;
}

float prayRayDistanceToSegment(Ray ray, Vector3 from, Vector3 to, float *along)
{
    Vector3 segment = Vector3Subtract(to, from);
    Vector3 between = Vector3Subtract(ray.position, from);
    float lengthSquared = Vector3LengthSqr(segment);
    float alignment = Vector3DotProduct(ray.direction, segment);
    float start = Vector3DotProduct(between, segment);
    float forward = Vector3DotProduct(between, ray.direction);
    float spread = lengthSquared - (alignment * alignment);
    float place = 0;
    if (spread > EPSILON * lengthSquared)
    {
        place = Clamp((start - (alignment * forward)) / spread, 0, 1);
    }
    *along = fmaxf((place * alignment) - forward, 0);
    Vector3 onRay = Vector3Add(ray.position, Vector3Scale(ray.direction, *along));
    Vector3 onSegment = Vector3Add(from, Vector3Scale(segment, place));
    return Vector3Distance(onRay, onSegment);
}
