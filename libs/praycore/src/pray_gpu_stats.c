
#include "pray_gpu_stats.h"

#if defined(GRAPHICS_API_OPENGL_21) || defined(GRAPHICS_API_OPENGL_33) || defined(GRAPHICS_API_OPENGL_43)

#include "common_types.h"
#include "glad.h" // Goes before the other OpenGL headers
#include "praystats.h"
#include "rlgl.h"

#define MAX_TIMINGS 128 // In a frame. Any more are ignored
// How long the GPU has to finish a frame. Waiting for it would slow down what is being measured.
#define FRAMES_IN_FLIGHT 4
#define NO_TIMING (-1)

typedef struct
{
    GLuint queries[MAX_TIMINGS * 2]; // The start and the end of each timing
    int sectionIds[MAX_TIMINGS];
    int timingCount;
    GLuint lastQuery;
} FrameTimings;

typedef struct
{
    bool canTime;
    FrameTimings frames[FRAMES_IN_FLIGHT];
    int currentFrame;

    bool isCounting;
    i64 drawCalls;
    i64 triangles;

    // raylib doesn't count what it draws, so these are replaced by functions that do while collecting
    bool isReplaced;
    PFNGLDRAWARRAYSPROC drawArrays;
    PFNGLDRAWELEMENTSPROC drawElements;
    PFNGLDRAWARRAYSINSTANCEDPROC drawArraysInstanced;
    PFNGLDRAWELEMENTSINSTANCEDPROC drawElementsInstanced;
} GpuStats;

static GpuStats gpu = {0};

// ---------------------------------------------------------------- Counting

static void countDraw(GLenum mode, GLsizei vertices, GLsizei instances)
{
    if (!gpu.isCounting)
    {
        return;
    }
    gpu.drawCalls++;
    if (mode == GL_TRIANGLES)
    {
        gpu.triangles += (i64)(vertices / 3) * instances;
    }
    else if (mode == GL_TRIANGLE_STRIP || mode == GL_TRIANGLE_FAN)
    {
        gpu.triangles += (i64)(vertices - 2) * instances;
    }
}

static void GLAD_API_PTR countDrawArrays(GLenum mode, GLint first, GLsizei count)
{
    countDraw(mode, count, 1);
    gpu.drawArrays(mode, first, count);
}

static void GLAD_API_PTR countDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices)
{
    countDraw(mode, count, 1);
    gpu.drawElements(mode, count, type, indices);
}

static void GLAD_API_PTR countDrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instances)
{
    countDraw(mode, count, instances);
    gpu.drawArraysInstanced(mode, first, count, instances);
}

static void GLAD_API_PTR
countDrawElementsInstanced(GLenum mode, GLsizei count, GLenum type, const void *indices, GLsizei instances)
{
    countDraw(mode, count, instances);
    gpu.drawElementsInstanced(mode, count, type, indices, instances);
}

static void replaceDrawFunctions(void)
{
    if (gpu.isReplaced)
    {
        return;
    }
    gpu.isReplaced = true;
    gpu.drawArrays = glad_glDrawArrays;
    gpu.drawElements = glad_glDrawElements;
    gpu.drawArraysInstanced = glad_glDrawArraysInstanced;
    gpu.drawElementsInstanced = glad_glDrawElementsInstanced;
    glad_glDrawArrays = countDrawArrays;
    glad_glDrawElements = countDrawElements;
    glad_glDrawArraysInstanced = countDrawArraysInstanced;
    glad_glDrawElementsInstanced = countDrawElementsInstanced;
}

static void restoreDrawFunctions(void)
{
    if (!gpu.isReplaced)
    {
        return;
    }
    gpu.isReplaced = false;
    glad_glDrawArrays = gpu.drawArrays;
    glad_glDrawElements = gpu.drawElements;
    glad_glDrawArraysInstanced = gpu.drawArraysInstanced;
    glad_glDrawElementsInstanced = gpu.drawElementsInstanced;
}

void prayGpuStatsPauseCounting(void)
{
    rlDrawRenderBatchActive();
    gpu.isCounting = false;
}

void prayGpuStatsResumeCounting(void)
{
    rlDrawRenderBatchActive();
    gpu.isCounting = true;
}

// ---------------------------------------------------------------- Timing

static void writeTimestamp(FrameTimings *frame, GLuint query)
{
    // raylib collects 2D drawing, and would submit it in a later section
    rlDrawRenderBatchActive();
    glQueryCounter(query, GL_TIMESTAMP);
    frame->lastQuery = query;
}

static int beginTiming(int sectionId)
{
    FrameTimings *frame = &gpu.frames[gpu.currentFrame];
    if (frame->timingCount == MAX_TIMINGS)
    {
        return NO_TIMING;
    }
    int timing = frame->timingCount++;
    frame->sectionIds[timing] = sectionId;
    writeTimestamp(frame, frame->queries[timing * 2]);
    return timing;
}

static void endTiming(int timing)
{
    if (timing != NO_TIMING)
    {
        FrameTimings *frame = &gpu.frames[gpu.currentFrame];
        writeTimestamp(frame, frame->queries[(timing * 2) + 1]);
    }
}

static u64 readTimestamp(GLuint query)
{
    GLuint64 nanoseconds = 0;
    glGetQueryObjectui64v(query, GL_QUERY_RESULT, &nanoseconds);
    return nanoseconds;
}

static void readTimings(const FrameTimings *frame)
{
    if (frame->timingCount == 0)
    {
        return;
    }
    // They finish in order
    GLint isFinished = 0;
    glGetQueryObjectiv(frame->lastQuery, GL_QUERY_RESULT_AVAILABLE, &isFinished);
    if (!isFinished)
    {
        return;
    }
    for (int i = 0; i < frame->timingCount; i++)
    {
        u64 start = readTimestamp(frame->queries[i * 2]);
        u64 end = readTimestamp(frame->queries[(i * 2) + 1]);
        prayStatsAddGpuTime(frame->sectionIds[i], end > start ? (double)(end - start) / 1e6 : 0);
    }
}

// ---------------------------------------------------------------- Engine

void prayGpuStatsInit(void)
{
    gpu = (GpuStats){0};
    GLint timestampBits = 0;
    if (glad_glQueryCounter != NULL && glad_glGetQueryObjectui64v != NULL)
    {
        glGetQueryiv(GL_TIMESTAMP, GL_QUERY_COUNTER_BITS, &timestampBits);
    }
    gpu.canTime = timestampBits > 0;
    if (gpu.canTime)
    {
        for (int i = 0; i < FRAMES_IN_FLIGHT; i++)
        {
            glGenQueries(MAX_TIMINGS * 2, gpu.frames[i].queries);
        }
        prayStatsSetGpuTimer((PrayStatsGpuTimer){beginTiming, endTiming});
    }
}

void prayGpuStatsDestroy(void)
{
    restoreDrawFunctions();
    prayStatsSetGpuTimer((PrayStatsGpuTimer){0});
    if (gpu.canTime)
    {
        for (int i = 0; i < FRAMES_IN_FLIGHT; i++)
        {
            glDeleteQueries(MAX_TIMINGS * 2, gpu.frames[i].queries);
        }
    }
    gpu = (GpuStats){0};
}

void prayGpuStatsFrameBegin(void)
{
    if (!prayStatsIsCollecting())
    {
        restoreDrawFunctions();
        for (int i = 0; i < FRAMES_IN_FLIGHT; i++)
        {
            gpu.frames[i].timingCount = 0; // The sections that they belong to can be gone later
        }
        return;
    }
    replaceDrawFunctions();
    gpu.isCounting = true;
    gpu.drawCalls = 0;
    gpu.triangles = 0;
    gpu.currentFrame = (gpu.currentFrame + 1) % FRAMES_IN_FLIGHT;
    FrameTimings *oldest = &gpu.frames[gpu.currentFrame];
    readTimings(oldest);
    oldest->timingCount = 0;
}

void prayGpuStatsFrameEnd(void)
{
    prayStatsSet("Draw calls", (double)gpu.drawCalls);
    prayStatsSet("Triangles", (double)gpu.triangles);
}

#else

void prayGpuStatsInit(void)
{
}

void prayGpuStatsDestroy(void)
{
}

void prayGpuStatsFrameBegin(void)
{
}

void prayGpuStatsFrameEnd(void)
{
}

void prayGpuStatsPauseCounting(void)
{
}

void prayGpuStatsResumeCounting(void)
{
}

#endif
