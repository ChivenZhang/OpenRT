/*=================================================
* Copyright © 2020-2026 ChivenZhang.
* All Rights Reserved.
* =====================Note=========================
*
*
* ====================History=======================
* Created by chivenzhang@gmail.com.
*
* =================================================*/
#define OPENRTX_IMPLEMENTATION
#include "../../OpenRTX.h"
#include <SDL3/SDL.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

static void present(int width, int height, rt_texture_t& color)
{
    GLuint name = color.default_view.native ? *static_cast<GLuint*>(color.default_view.native) : 0;
    if (!name) return;
    GLuint readFbo = 0;
    glGenFramebuffers(1, &readFbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, readFbo);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, name, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &readFbo);
}

void frame(int width, int height)
{
    constexpr auto VS = R"(
        #version 460
        layout(location = 0) in vec3 in_vertex;
        layout(location = 1) in vec3 in_normal;
        layout(location = 2) in vec2 in_uv;
        out vec3 vertex;
        out vec3 normal;
        out vec2 uv;

        void main()
        {
            vertex = in_vertex;
            normal = in_normal;
            uv = in_uv;
            gl_Position = vec4(in_vertex, 1.0);
        }
    )";
    constexpr auto FS = R"(
        #version 460
        in vec3 vertex;
        in vec3 normal;
        in vec2 uv;
        out vec4 final;

        layout(binding = 0) uniform sampler2D texture0;

        void main()
        {
            final = texture(texture0, uv);
        }
    )";

    static auto layout = rt_create_layout({
        .entry = {{.binding = 0, .type = RT_BINDING_TEXTURE}},
    });
    static auto module = rt_create_module_render({
        .layout = layout,
        .vshader = {VS}, .fshader = {FS},
        .colors = {{.format = RT_TEXTURE_RGBA8UNORM,}},
        .depth = {.write = true, .func = RT_LEQUAL,},
        .vertex = {rt_vertex_vertex, rt_vertex_normal, rt_vertex_uv,},
    });

    static auto texture0 = []()
    {
        auto image = rt_load_image_file("../../Earth.png");
        auto imageWidth = image.width;
        auto imageHeight = image.height;
        auto texture = rt_load_texture(image);
        rt_destroy_image(image);

        // Copy Texture To Buffer

        auto buffer = rt_create_buffer({.size = imageWidth * imageHeight * 4,});
        {
            rt_pass_transfer_t pass = {};
            rt_begin_transfer(pass);
            rt_copy_buffer_texture(
                {.texture = texture,},
                {.buffer = buffer, .bytesPerRow = imageWidth * 4, .rowsPerImage = imageHeight,},
                {imageWidth, imageHeight, 1});
            rt_end_transfer(pass);
        }
        rt_destroy_texture(texture);

        // Copy Buffer To Texture

        texture = rt_create_texture({.width = imageWidth, .height = imageHeight, .format = RT_TEXTURE_RGBA8UNORM, });
        {
            rt_pass_transfer_t pass = {};
            rt_begin_transfer(pass);
            rt_copy_texture_buffer(
                {.buffer = buffer, .bytesPerRow = imageWidth * 4, .rowsPerImage = imageHeight,},
                {.texture = texture,},
                {imageWidth, imageHeight, 1});
            rt_end_transfer(pass);
        }
        rt_destroy_buffer(buffer);

        return texture;
    }();
    static auto binding = rt_create_binding({
        .layout = layout,
        .entry = {{.binding = 0, .texture = texture0.default_view}},
    });

    static auto pass_color = rt_create_texture_color(width, height);
    {
        rt_pass_render_t pass = {.colors = {{.texture = pass_color.default_view, .clear = true,}},};
        rt_begin_render(pass);
        rt_bind_module_render(module);

        rt_bind_binding(binding);

        static auto mesh = rt_create_mesh_screen();
        rt_draw_mesh(mesh);

        rt_end_render(pass);
    }

    present(width, height, pass_color);
    rt_submit();
}

int main()
{
    int w = 1000, h = 600;
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    auto window = SDL_CreateWindow("OpenGL-Transfer", w, h, SDL_WINDOW_OPENGL);
    auto context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, context);
    SDL_GL_SetSwapInterval(1);

    rt_load_library();

    bool running = true;
    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_QUIT) running = false;
        // ====================================================================

        frame(w, h);

        // ====================================================================
        SDL_GL_SwapWindow(window);
    }

    rt_unload_library();

    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}