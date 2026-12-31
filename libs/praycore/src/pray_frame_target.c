#include "pray_frame_target.h"

#if defined(GRAPHICS_API_OPENGL_33) || defined(GRAPHICS_API_OPENGL_43)

#include "glad.h" // Goes before the other OpenGL headers
#include "logging_facade.h"
#include "rlgl.h"

typedef struct
{
    bool isSupported;
    int windowSamples;
    int samples;
    GLenum colorFormat;

    GLuint framebuffer;
    GLuint color;
    GLuint depth;
    int width;
    int height;
} FrameTarget;

static FrameTarget target = {0};

static void deleteBuffers(void)
{
    glDeleteFramebuffers(1, &target.framebuffer);
    glDeleteRenderbuffers(1, &target.color);
    glDeleteRenderbuffers(1, &target.depth);
    target.framebuffer = 0;
    target.color = 0;
    target.depth = 0;
    target.width = 0;
    target.height = 0;
}

static GLuint createBuffer(GLenum format)
{
    GLuint buffer = 0;
    glGenRenderbuffers(1, &buffer);
    glBindRenderbuffer(GL_RENDERBUFFER, buffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, target.samples, format, target.width, target.height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    return buffer;
}

static bool createBuffers(int width, int height)
{
    deleteBuffers();
    target.width = width;
    target.height = height;
    target.color = createBuffer(target.colorFormat);
    target.depth = createBuffer(GL_DEPTH_COMPONENT32F);
    glGenFramebuffers(1, &target.framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, target.color);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, target.depth);
    bool isComplete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return isComplete;
}

static void copyToWindow(void)
{
    int right = target.width;
    int top = target.height;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, target.framebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, right, top, 0, 0, right, top, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

static void discardErrors(void)
{
    const int MOST_ERRORS = 32; // Without a limit, a lost context would never end
    for (int i = 0; i < MOST_ERRORS && glGetError() != GL_NO_ERROR; i++)
    {
    }
}

// Which formats can be copied to the window depends on the driver, so this tries it
static bool canCopyToWindow(void)
{
    const int TEST_SIZE = 16;
    discardErrors();
    bool isComplete = createBuffers(TEST_SIZE, TEST_SIZE);
    if (isComplete)
    {
        copyToWindow();
    }
    deleteBuffers();
    return glGetError() == GL_NO_ERROR && isComplete;
}

void prayFrameTargetInit(void)
{
    target = (FrameTarget){0};
    GLint alphaBits = 0;
    glGetFramebufferAttachmentParameteriv(GL_FRAMEBUFFER,
                                          GL_BACK_LEFT,
                                          GL_FRAMEBUFFER_ATTACHMENT_ALPHA_SIZE,
                                          &alphaBits);
    target.colorFormat = alphaBits > 0 ? GL_RGBA8 : GL_RGB8;
    glGetIntegerv(GL_SAMPLES, &target.windowSamples);
    target.samples = target.windowSamples;
    target.isSupported = canCopyToWindow();
}

void prayFrameTargetDestroy(void)
{
    deleteBuffers();
    target = (FrameTarget){0};
}

void prayFrameTargetSetSamples(int samples)
{
    if (target.windowSamples > 0)
    {
        lfLogWarn("The window is smoothed already, because of FLAG_MSAA_4X_HINT");
        return;
    }
    GLint most = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &most);
    target.samples = samples < most ? samples : most;
    target.isSupported = canCopyToWindow();
    if (!target.isSupported)
    {
        lfLogWarn("Unable to smooth edges with %d samples", target.samples);
        target.samples = 0;
        target.isSupported = canCopyToWindow();
    }
}

int prayFrameTargetGetSamples(void)
{
    return target.samples;
}

bool prayFrameTargetIsSupported(void)
{
    return target.isSupported;
}

void prayFrameTargetBegin(Color background)
{
    rlDrawRenderBatchActive();
    int width = GetRenderWidth();
    int height = GetRenderHeight();
    bool hasNewSize = width != target.width || height != target.height;
    if (hasNewSize && !createBuffers(width, height))
    {
        lfLogError("Unable to create a buffer of %dx%d to draw into", width, height);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer);
    ClearBackground(background);
}

void prayFrameTargetEnd(void)
{
    rlDrawRenderBatchActive();
    copyToWindow();
}

#else

void prayFrameTargetInit(void)
{
}

void prayFrameTargetDestroy(void)
{
}

void prayFrameTargetSetSamples(int samples)
{
    (void)samples;
}

int prayFrameTargetGetSamples(void)
{
    return 0;
}

bool prayFrameTargetIsSupported(void)
{
    return false;
}

void prayFrameTargetBegin(Color background)
{
    (void)background;
}

void prayFrameTargetEnd(void)
{
}

#endif
