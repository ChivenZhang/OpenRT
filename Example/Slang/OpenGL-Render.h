#pragma once
// Generated from Example/Slang/Render.slang
// GLSL 460 from slangc -target glsl -profile glsl_460 -matrix-layout-column-major -DOPENRT_OPENGL.
// Frame matrices are a uniform block at binding 3. The sampled texture is a combined sampler2D at binding 0.
constexpr auto VS = R"rt(
#version 460
layout(row_major) uniform;
layout(row_major) buffer;

#line 16 0
struct Frame_0
{
    mat4x4 projView_0;
    mat4x4 meshMat_0;
};


layout(binding = 3)
layout(std140) uniform block_Frame_0
{
    mat4x4 projView_0;
    mat4x4 meshMat_0;
}frame_0;

#line 1
layout(location = 0)
out vec3 entryPointParam_vertexMain_vertex_0;


#line 1
layout(location = 1)
out vec3 entryPointParam_vertexMain_normal_0;


#line 1
layout(location = 2)
out vec2 entryPointParam_vertexMain_uv_0;


#line 1
layout(location = 0)
in vec3 input_in_vertex_0;


#line 1
layout(location = 1)
in vec3 input_in_normal_0;


#line 1
layout(location = 2)
in vec2 input_in_uv_0;


#line 8
struct VSOut_0
{
    vec4 position_0;
    vec3 vertex_0;
    vec3 normal_0;
    vec2 uv_0;
};


#line 35
void main()
{
    VSOut_0 output_0;
    vec3 _S1 = (((vec4(input_in_vertex_0, 1.0)) * (frame_0.meshMat_0))).xyz;

#line 38
    output_0.vertex_0 = _S1;
    output_0.normal_0 = (((vec4(input_in_normal_0, 0.0)) * (frame_0.meshMat_0))).xyz;
    output_0.uv_0 = input_in_uv_0;
    output_0.position_0 = (((vec4(_S1, 1.0)) * (frame_0.projView_0)));
    VSOut_0 _S2 = output_0;

#line 42
    gl_Position = output_0.position_0;

#line 42
    entryPointParam_vertexMain_vertex_0 = _S2.vertex_0;

#line 42
    entryPointParam_vertexMain_normal_0 = _S2.normal_0;

#line 42
    entryPointParam_vertexMain_uv_0 = _S2.uv_0;

#line 42
    return;
}

)rt";
constexpr auto FS = R"rt(
#version 460
layout(row_major) uniform;
layout(row_major) buffer;

#line 26 0
layout(binding = 0)
uniform sampler2D texture0_0;


#line 1084 1
layout(location = 0)
out vec4 entryPointParam_fragmentMain_0;


#line 1084
layout(location = 0)
in vec3 input_vertex_0;


#line 1084
layout(location = 1)
in vec3 input_normal_0;


#line 1084
layout(location = 2)
in vec2 input_uv_0;


#line 55 0
void main()
{
    vec3 N_0 = normalize(input_normal_0);
    vec3 L_0 = normalize(vec3(5.0, 5.0, 5.0) - input_vertex_0);

#line 58
    entryPointParam_fragmentMain_0 = vec4(vec3(0.10000000149011612, 0.10000000149011612, 0.10000000149011612) + 1.5 * vec3(1.0, 0.98000001907348633, 0.93999999761581421) * (vec3(max(dot(N_0, L_0), 0.0)) * (texture((texture0_0), (input_uv_0))).xyz + pow(max(dot(N_0, normalize(L_0 + normalize(vec3(0.0, 0.0, 10.0) - input_vertex_0))), 0.0), 32.0) * vec3(0.5, 0.5, 0.5)), 1.0);

#line 58
    return;
}

)rt";
