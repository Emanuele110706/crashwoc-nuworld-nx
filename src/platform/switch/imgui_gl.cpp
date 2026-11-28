/* Dear ImGui's OpenGL 3 backend on the Switch: GL through switch-glad, not imgui's dlopen loader. */
#include <glad/glad.h>

#include <SDL3/SDL.h>

#define IMGUI_IMPL_OPENGL_LOADER_CUSTOM
#include "imgui_impl_opengl3.cpp"

extern "C" bool nw_switch_glad_load(void)
{
    return gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress) != 0;
}
