#include "pray_fly_camera.h"
#include "raymath.h"

void prayFlyCameraUpdate(PrayFlyCamera *camera, const PrayFlyInput *input, float deltaTime)
{
    const float RADIANS_PER_PIXEL = 0.0032f;
    const float STEEPEST = 1.55f; // Almost straight up, where left and right would swap
    const float SPEED_PER_STEP = 1.2f;
    const float FAST = 4;
    const float LONGEST_FRAME = 0.1f;
    camera->yaw = remainderf(camera->yaw - (input->look.x * RADIANS_PER_PIXEL), 2 * PI);
    camera->pitch = Clamp(camera->pitch - (input->look.y * RADIANS_PER_PIXEL), -STEEPEST, STEEPEST);
    camera->speed *= powf(SPEED_PER_STEP, input->speedSteps);

    Vector3 forward = prayFlyCameraForward(camera);
    Vector3 right = {cosf(camera->yaw), 0, -sinf(camera->yaw)};
    Vector3 direction = Vector3Add(Vector3Scale(forward, input->forward), Vector3Scale(right, input->right));
    direction.y += input->up;
    float distance = camera->speed * (input->isFast ? FAST : 1) * fminf(deltaTime, LONGEST_FRAME);
    camera->position = Vector3Add(camera->position, Vector3Scale(Vector3ClampValue(direction, 0, 1), distance));
}

Vector3 prayFlyCameraForward(const PrayFlyCamera *camera)
{
    float level = cosf(camera->pitch);
    return (Vector3){-sinf(camera->yaw) * level, sinf(camera->pitch), -cosf(camera->yaw) * level};
}

void prayFlyCameraLookAt(PrayFlyCamera *camera, Vector3 target)
{
    Vector3 direction = Vector3Normalize(Vector3Subtract(target, camera->position));
    camera->pitch = asinf(Clamp(direction.y, -1, 1));
    if (direction.x != 0 || direction.z != 0)
    {
        camera->yaw = atan2f(-direction.x, -direction.z);
    }
}

void prayFlyCameraFrame(PrayFlyCamera *camera, Vector3 center, float radius)
{
    const float MARGIN = 1.4f;
    float distance = MARGIN * radius / sinf(camera->fovy * DEG2RAD * 0.5f);
    camera->position = Vector3Subtract(center, Vector3Scale(prayFlyCameraForward(camera), distance));
}

Camera3D prayFlyCameraView(const PrayFlyCamera *camera)
{
    return (Camera3D){
        .position = camera->position,
        .target = Vector3Add(camera->position, prayFlyCameraForward(camera)),
        .up = {0, 1, 0},
        .fovy = camera->fovy,
        .projection = CAMERA_PERSPECTIVE,
    };
}
