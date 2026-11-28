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
    constexpr auto MS = R"(
        #version 460
        #extension GL_NV_mesh_shader : require

        layout(local_size_x = 1) in;
        layout(max_vertices=256, max_primitives=126) out;
        layout(triangles) out;

        struct vec2_t { float x, y; };
        struct vec3_t { float x, y, z; };
        struct vec4_t { float x, y, z, w; };

        out PerVertexData
        {
            vec3 vertex;
            vec3 normal;
            vec2 uv;
        }  ms_out[];

        layout(binding = 1) uniform sampler2D texture1;

        uniform float height;
        uniform mat4 projMat, viewMat, meshMat;

        layout(std430, binding = 0) buffer Vertices
        {
            vec3_t vertices[];
        };

        layout(std430, binding = 1) buffer Normals
        {
            vec3_t normals[];
        };

        layout(std430, binding = 2) buffer UVs
        {
            vec2_t uvs[];
        };

        layout(std430, binding = 3) buffer Indices
        {
            uint indices[];
        };

        void tessellate(
            vec3 in_vertex[3], vec2 in_uv[3],
            out vec3 out_vertex[3], out vec2 out_uv[3])
        {
            for(uint i = 0; i < 3; ++i)
            {
                out_vertex[i] = 0.5 * (in_vertex[i] + in_vertex[(i+1) % 3]);
                out_uv[i] = 0.5 * (in_uv[i] + in_uv[(i+1) % 3]);
            }
        }

        // LOD 0：直接输出
        void assembleLOD0(vec3 in_vertex[3], vec2 in_uv[3], inout uint vid, inout uint iid)
        {
            for(uint i = 0; i < 3; ++i)
            {
                ms_out[vid + i].vertex = in_vertex[i];
                ms_out[vid + i].normal = normalize(cross(in_vertex[1] - in_vertex[0], in_vertex[2] - in_vertex[0]));
                ms_out[vid + i].uv = in_uv[i];
                gl_MeshVerticesNV[vid + i].gl_Position = projMat * viewMat * vec4(in_vertex[i], 1);
                gl_PrimitiveIndicesNV[iid + i] = vid + i;
                gl_MeshVerticesNV[vid + i].gl_Position = projMat * viewMat * vec4(in_vertex[i], 1);
                gl_PrimitiveIndicesNV[iid + i] = vid + i;
            }
            vid += 3;
            iid += 3;
        }

        // LOD 1：细分一次
        void assembleLOD1(vec3 in_vertex[3], vec2 in_uv[3], inout uint vid, inout uint iid)
        {
            vec3 out_vertex[3];
            vec2 out_uv[3];
            tessellate(in_vertex, in_uv, out_vertex, out_uv);

            for(uint i = 0; i < 3; ++i)
                out_vertex[i].y = texture(texture1, out_uv[i]).r * height;

            // 4个子三角形
            vec3 v0[3] = vec3[3](in_vertex[0], out_vertex[0], out_vertex[2]);
            vec2 uv0[3] = vec2[3](in_uv[0], out_uv[0], out_uv[2]);
            assembleLOD0(v0, uv0, vid, iid);

            vec3 v1[3] = vec3[3](in_vertex[1], out_vertex[1], out_vertex[0]);
            vec2 uv1[3] = vec2[3](in_uv[1], out_uv[1], out_uv[0]);
            assembleLOD0(v1, uv1, vid, iid);

            vec3 v2[3] = vec3[3](in_vertex[2], out_vertex[2], out_vertex[1]);
            vec2 uv2[3] = vec2[3](in_uv[2], out_uv[2], out_uv[1]);
            assembleLOD0(v2, uv2, vid, iid);

            vec3 v3[3] = vec3[3](out_vertex[0], out_vertex[1], out_vertex[2]);
            vec2 uv3[3] = vec2[3](out_uv[0], out_uv[1], out_uv[2]);
            assembleLOD0(v3, uv3, vid, iid);
        }

        // LOD 2：细分两次
        void assembleLOD2(vec3 in_vertex[3], vec2 in_uv[3], inout uint vid, inout uint iid)
        {
            vec3 out_vertex[3];
            vec2 out_uv[3];
            tessellate(in_vertex, in_uv, out_vertex, out_uv);

            for(uint i = 0; i < 3; ++i)
                out_vertex[i].y = texture(texture1, out_uv[i]).r * height;

            vec3 v0[3] = vec3[3](in_vertex[0], out_vertex[0], out_vertex[2]);
            vec2 uv0[3] = vec2[3](in_uv[0], out_uv[0], out_uv[2]);
            assembleLOD1(v0, uv0, vid, iid);

            vec3 v1[3] = vec3[3](in_vertex[1], out_vertex[1], out_vertex[0]);
            vec2 uv1[3] = vec2[3](in_uv[1], out_uv[1], out_uv[0]);
            assembleLOD1(v1, uv1, vid, iid);

            vec3 v2[3] = vec3[3](in_vertex[2], out_vertex[2], out_vertex[1]);
            vec2 uv2[3] = vec2[3](in_uv[2], out_uv[2], out_uv[1]);
            assembleLOD1(v2, uv2, vid, iid);

            vec3 v3[3] = vec3[3](out_vertex[0], out_vertex[1], out_vertex[2]);
            vec2 uv3[3] = vec2[3](out_uv[0], out_uv[1], out_uv[2]);
            assembleLOD1(v3, uv3, vid, iid);
        }

        // LOD 3：细分三次
        void assembleLOD3(vec3 in_vertex[3], vec2 in_uv[3], inout uint vid, inout uint iid)
        {
            vec3 out_vertex[3];
            vec2 out_uv[3];
            tessellate(in_vertex, in_uv, out_vertex, out_uv);

            for(uint i = 0; i < 3; ++i)
                out_vertex[i].y = texture(texture1, out_uv[i]).r * height;

            vec3 v0[3] = vec3[3](in_vertex[0], out_vertex[0], out_vertex[2]);
            vec2 uv0[3] = vec2[3](in_uv[0], out_uv[0], out_uv[2]);
            assembleLOD2(v0, uv0, vid, iid);

            vec3 v1[3] = vec3[3](in_vertex[1], out_vertex[1], out_vertex[0]);
            vec2 uv1[3] = vec2[3](in_uv[1], out_uv[1], out_uv[0]);
            assembleLOD2(v1, uv1, vid, iid);

            vec3 v2[3] = vec3[3](in_vertex[2], out_vertex[2], out_vertex[1]);
            vec2 uv2[3] = vec2[3](in_uv[2], out_uv[2], out_uv[1]);
            assembleLOD2(v2, uv2, vid, iid);

            vec3 v3[3] = vec3[3](out_vertex[0], out_vertex[1], out_vertex[2]);
            vec2 uv3[3] = vec2[3](out_uv[0], out_uv[1], out_uv[2]);
            assembleLOD2(v3, uv3, vid, iid);
        }

        void main()
        {
            uint meshlet_id = gl_WorkGroupID.x;

            ivec2 isize = textureSize(texture1, 0);
            vec2 size = vec2(float(isize.x), float(isize.y));

            vec3 in_vertex[3];
            vec2 in_uv[3];

            uint vid = 0, iid = 0;
            for(uint i=0; i<3; ++i)
            {
                uint index = indices[meshlet_id * 3 + i];
                vec2 uv = vec2(uvs[index].x, uvs[index].y);
                vec3 vertex = vec3(vertices[index].x, vertices[index].y, vertices[index].z);
                in_vertex[i] = vec3(meshMat * vec4(vertex, 1));
                in_uv[i] = uv;
                in_vertex[i].y = texture(texture1, uv).r * height;
            }
            assembleLOD3(in_vertex, in_uv, vid, iid);

            gl_PrimitiveCountNV = iid / 3;
            gl_PrimitiveCountNV = iid / 3;
        }
    )";
    constexpr auto FS = R"(
        #version 460

        in PerVertexData
        {
            vec3 vertex;
            vec3 normal;
            vec2 uv;
        }  fs_in;
        out vec4 final;

        layout(binding = 0) uniform sampler2D texture0;
        layout(binding = 1) uniform sampler2D texture1;

        // 光源属性
        const vec3 LIGHT_POSITION = vec3(5.0, 5.0, 5.0);
        const vec3 LIGHT_COLOR = vec3(1.0, 0.98, 0.94);       // 暖白色太阳光
        const float LIGHT_INTENSITY = 1.5;                     // 太阳光强度

        // 材质属性
        const vec3 AMBIENT_COLOR = vec3(0.1, 0.1, 0.1);
        const vec3 DIFFUSE_COLOR = vec3(1.0, 1.0, 1.0);
        const vec3 SPECULAR_COLOR = vec3(0.5, 0.5, 0.5);
        const float SHININESS = 32.0;

        // 相机位置（用于计算观察方向）
        const vec3 CAMERA_POSITION = vec3(0.0, 0.0, 10.0);

        void main()
        {
            // 归一化法线
            vec3 N = normalize(fs_in.normal);

            // 计算光照方向
            vec3 L = normalize(LIGHT_POSITION - fs_in.vertex);

            // 计算观察方向
            vec3 V = normalize(CAMERA_POSITION - fs_in.vertex);

            // 计算半程向量（Blinn-Phong 的核心）
            vec3 H = normalize(L + V);

            // ===== 环境光 =====
            vec3 ambient = AMBIENT_COLOR;

            // ===== 漫反射 =====
            float diff = max(dot(N, L), 0.0);
            vec3 diffuse = diff * DIFFUSE_COLOR * texture(texture0, fs_in.uv).rgb;

            // ===== 镜面反射（Blinn-Phong）=====
            float spec = pow(max(dot(N, H), 0.0), SHININESS);
            vec3 specular = spec * SPECULAR_COLOR;

            // ===== 组合光照 =====
            vec3 result = ambient + LIGHT_INTENSITY * LIGHT_COLOR * (diffuse + specular);

            // 输出最终颜色
            final = vec4(result, 1.0);
        }
    )";

    static auto layout = rt_create_layout({
        .entry = {{.binding = 0, .type = RT_BINDING_TEXTURE}, {.binding = 1, .type = RT_BINDING_TEXTURE}},
    });
    static auto module = rt_create_module_render({.layout = layout, .mshader = {MS}, .fshader = {FS}, .colors = {{.format = RT_TEXTURE_RGBA8UNORM,}}, .depth = {.write = true, .func = RT_LEQUAL,}, .vertex = {rt_vertex_vertex, rt_vertex_normal, rt_vertex_uv,}, .fill_mode = RT_FILL,});
    static auto pass_color = rt_create_texture_color(width, height);
    static auto pass_depth = rt_create_texture_depth(width, height);
    {
        rt_pass_render_t pass = {.colors = {{.texture = pass_color.default_view, .clear = true,}}, .depth = {.texture = pass_depth.default_view, .clear = true,},};
        rt_begin_render(pass);
        rt_bind_module_render(module);

        auto projMat = glm::perspective(glm::radians(60.0f), (float)width / (float)height, 0.1f, 100.0f);
        auto viewMat = glm::lookAt(glm::vec3(0, 2, 5), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
        auto meshMat = glm::rotate(glm::mat4(1.0f), (float)SDL_GetTicks() / 2000.0f, glm::vec3(0, 1, 0));

        rt_push_const_float("height", 2.5f);
        rt_push_const_mat4("projMat", &projMat[0][0]);
        rt_push_const_mat4("viewMat", &viewMat[0][0]);
        rt_push_const_mat4("meshMat", &meshMat[0][0]);

        static auto texture0 = rt_load_texture_file("../../DiffuseTerrain.png");
        static auto texture1 = rt_load_texture_file("../../HeightTerrain.png");
        static auto binding = rt_create_binding({
            .layout = layout,
            .entry = {
                {.binding = 0, .texture = texture0.default_view},
                {.binding = 1, .texture = texture1.default_view},
            },
        });
        rt_bind_binding(binding);

        static auto meshlet = rt_create_mesh_plane(5, 100);
        rt_draw_meshlet(meshlet);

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
    auto window = SDL_CreateWindow("OpenGL-Meshlet", w, h, SDL_WINDOW_OPENGL);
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