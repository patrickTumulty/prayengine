#include "pray_reversed_depth.h"
#include "pray_frame_target.h"

Matrix prayReversedDepthProjection(Matrix projection)
{
    bool isPerspective = projection.m15 == 0;
    if (isPerspective)
    {
        float nearPlane = projection.m14 / (projection.m10 - 1);
        projection.m2 = 0;
        projection.m6 = 0;
        projection.m10 = 0;
        projection.m14 = nearPlane;
        return projection;
    }
    // From -1 at the near plane and 1 at the far plane, to 1 and 0
    projection.m2 = (projection.m3 - projection.m2) / 2;
    projection.m6 = (projection.m7 - projection.m6) / 2;
    projection.m10 = (projection.m11 - projection.m10) / 2;
    projection.m14 = (projection.m15 - projection.m14) / 2;
    return projection;
}

#if defined(GRAPHICS_API_OPENGL_33) || defined(GRAPHICS_API_OPENGL_43)

#include "glad.h" // Goes before the other OpenGL headers
#include "logging_facade.h"
#include "rlgl.h"

// The glad of raylib is for OpenGL 3.3 and doesn't have these
#ifndef GL_NEGATIVE_ONE_TO_ONE
#define GL_NEGATIVE_ONE_TO_ONE 0x935E
#endif
#ifndef GL_ZERO_TO_ONE
#define GL_ZERO_TO_ONE 0x935F
#endif
typedef void(GLAD_API_PTR *ClipControl)(GLenum origin, GLenum depth);

static ClipControl clipControl = NULL;

// Some drivers return a function for any name, so its address alone proves nothing
static bool hasClipControl(void)
{
    GLint major = 0;
    GLint minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    if (major > 4 || (major == 4 && minor >= 5))
    {
        return true;
    }
    GLint count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; i++)
    {
        if (TextIsEqual((const char *)glGetStringi(GL_EXTENSIONS, (GLuint)i), "GL_ARB_clip_control"))
        {
            return true;
        }
    }
    return false;
}

void prayReversedDepthInit(void)
{
    clipControl = hasClipControl() ? (ClipControl)rlGetProcAddress("glClipControl") : NULL;
    if (!prayReversedDepthIsSupported())
    {
        lfLogInfo("No reversed depth on this system, scenes use standard depth");
    }
}

bool prayReversedDepthIsSupported(void)
{
    return clipControl != NULL && prayFrameTargetIsSupported();
}

void prayReversedDepthBegin(Camera3D camera)
{
    rlDrawRenderBatchActive();
    clipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);
    glDepthFunc(GL_GEQUAL);
    glClearDepth(0);
    glClear(GL_DEPTH_BUFFER_BIT);
    BeginMode3D(camera);
    rlSetMatrixProjection(prayReversedDepthProjection(rlGetMatrixProjection()));
}

void prayReversedDepthEnd(void)
{
    EndMode3D();
    clipControl(GL_LOWER_LEFT, GL_NEGATIVE_ONE_TO_ONE);
    glDepthFunc(GL_LEQUAL);
    glClearDepth(1);
}

#else

void prayReversedDepthInit(void)
{
}

bool prayReversedDepthIsSupported(void)
{
    return false;
}

void prayReversedDepthBegin(Camera3D camera)
{
    BeginMode3D(camera);
}

void prayReversedDepthEnd(void)
{
    EndMode3D();
}

#endif
