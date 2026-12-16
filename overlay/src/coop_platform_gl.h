#ifndef COOP_PLATFORM_GL_H
#define COOP_PLATFORM_GL_H

#include <stdint.h>

#ifdef _WIN32
#include <malloc.h>
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <gl/GL.h>
static inline uint32_t coop_platform_ticks_ms(void) {
    return (uint32_t)GetTickCount();
}
#else
#include <SDL.h>
#ifdef __APPLE__
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl3.h>
#else
#include <GL/glew.h>
#endif
static inline uint32_t coop_platform_ticks_ms(void) {
    return (uint32_t)SDL_GetTicks();
}
#endif

#endif
