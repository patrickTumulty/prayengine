#include "pray_frame_target.h"
#include "pray_full_screen.h"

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

// For shaders, see pray_full_screen.h
typedef struct
{
    GLuint framebuffer;
    Texture2D texture;
} FrameCopy;

static FrameTarget target = {0};
static FrameCopy copy = {0};

static void deleteCopy(void)
{
    glDeleteFramebuffers(1, &copy.framebuffer);
    glDeleteTextures(1, &copy.texture.id);
    copy = (FrameCopy){0};
}

// Smoothed buffers can only be copied to one of the same format on some drivers
static void createCopy(int width, int height)
{
    deleteCopy();
    PixelFormat format =
        target.colorFormat == GL_RGBA8 ? PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 : PIXELFORMAT_UNCOMPRESSED_R8G8B8;
    copy.texture = (Texture2D){
        .id = rlLoadTexture(NULL, width, height, format, 1),
        .width = width,
        .height = height,
        .mipmaps = 1,
        .format = format,
    };
    SetTextureWrap(copy.texture, TEXTURE_WRAP_CLAMP);
    glGenFramebuffers(1, &copy.framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, copy.framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, copy.texture.id, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        lfLogError("Unable to create a texture of %dx%d for a copy of the frame", width, height);
    }
}

Texture2D prayFrameCopy(void)
{
    rlDrawRenderBatchActive();
    GLint drawn = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawn);
    int width = GetRenderWidth();
    int height = GetRenderHeight();
    if (width != copy.texture.width || height != copy.texture.height)
    {
        createCopy(width, height);
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)drawn);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, copy.framebuffer);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)drawn);
    return copy.texture;
}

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
    deleteCopy();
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

Texture2D prayFrameCopy(void)
{
    return (Texture2D){0};
}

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

void prayDrawFullScreen(Texture2D picture, Shader shader)
{
    if (picture.id == 0)
    {
        return;
    }
    Rectangle all = {0, 0, (float)picture.width, (float)-picture.height}; // OpenGL starts at the bottom
    Rectangle window = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
    BeginShaderMode(shader);
    DrawTexturePro(picture, all, window, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
}
