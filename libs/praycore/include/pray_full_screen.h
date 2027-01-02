#ifndef PRAY_FULL_SCREEN_H
#define PRAY_FULL_SCREEN_H

#include "raylib.h"

/*
 * Shaders over the whole picture, such as colors, blur or a vignette. They can't read from what they draw into, so they
 * need a copy of it:
 *
 * void tint(void) // renderPostProcess of a plugin, or renderUpdateScreenSpace
 * {
 *     SetShaderValue(shader, colorLocation, &color, SHADER_UNIFORM_VEC3);
 *     prayDrawFullScreen(prayFrameCopy(), shader);
 * }
 */

/*
 * What was drawn in this frame so far, with smoothed edges. The engine owns the texture, and the next call replaces
 * what is in it. Like all textures that were drawn into, it is upside down, which prayDrawFullScreen takes care of. Its
 * id is 0 if the system can't do it.
 */
Texture2D prayFrameCopy(void);

// Covers the window with it. Set the shader's uniforms first. Does nothing with a texture whose id is 0.
void prayDrawFullScreen(Texture2D picture, Shader shader);

#endif // PRAY_FULL_SCREEN_H
