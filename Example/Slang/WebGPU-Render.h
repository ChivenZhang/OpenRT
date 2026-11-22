#pragma once
// Generated from Example/Slang/Render.slang
// WGSL from slangc -target wgsl -matrix-layout-column-major.
// Frame matrices are a uniform buffer at @group(0) @binding(3).
constexpr auto VS_ENTRY = "vertexMain";
constexpr auto FS_ENTRY = "fragmentMain";
constexpr auto VS = R"rt(
struct _MatrixStorage_float4x4_ColMajorstd140_0
{
    @align(16) data_0 : array<vec4<f32>, i32(4)>,
};

struct Frame_std140_0
{
    @align(16) projView_0 : _MatrixStorage_float4x4_ColMajorstd140_0,
    @align(16) meshMat_0 : _MatrixStorage_float4x4_ColMajorstd140_0,
};

@binding(3) @group(0) var<uniform> frame_0 : Frame_std140_0;
struct VSOut_0
{
    @builtin(position) position_0 : vec4<f32>,
    @location(0) vertex_0 : vec3<f32>,
    @location(1) normal_0 : vec3<f32>,
    @location(2) uv_0 : vec2<f32>,
};

struct vertexInput_0
{
    @location(0) in_vertex_0 : vec3<f32>,
    @location(1) in_normal_0 : vec3<f32>,
    @location(2) in_uv_0 : vec2<f32>,
};

@vertex
fn vertexMain( _S1 : vertexInput_0) -> VSOut_0
{
    var output_0 : VSOut_0;
    var _S2 : vec3<f32> = (((vec4<f32>(_S1.in_vertex_0, 1.0f)) * (mat4x4<f32>(frame_0.meshMat_0.data_0[i32(0)][i32(0)], frame_0.meshMat_0.data_0[i32(1)][i32(0)], frame_0.meshMat_0.data_0[i32(2)][i32(0)], frame_0.meshMat_0.data_0[i32(3)][i32(0)], frame_0.meshMat_0.data_0[i32(0)][i32(1)], frame_0.meshMat_0.data_0[i32(1)][i32(1)], frame_0.meshMat_0.data_0[i32(2)][i32(1)], frame_0.meshMat_0.data_0[i32(3)][i32(1)], frame_0.meshMat_0.data_0[i32(0)][i32(2)], frame_0.meshMat_0.data_0[i32(1)][i32(2)], frame_0.meshMat_0.data_0[i32(2)][i32(2)], frame_0.meshMat_0.data_0[i32(3)][i32(2)], frame_0.meshMat_0.data_0[i32(0)][i32(3)], frame_0.meshMat_0.data_0[i32(1)][i32(3)], frame_0.meshMat_0.data_0[i32(2)][i32(3)], frame_0.meshMat_0.data_0[i32(3)][i32(3)])))).xyz;
    output_0.vertex_0 = _S2;
    output_0.normal_0 = (((vec4<f32>(_S1.in_normal_0, 0.0f)) * (mat4x4<f32>(frame_0.meshMat_0.data_0[i32(0)][i32(0)], frame_0.meshMat_0.data_0[i32(1)][i32(0)], frame_0.meshMat_0.data_0[i32(2)][i32(0)], frame_0.meshMat_0.data_0[i32(3)][i32(0)], frame_0.meshMat_0.data_0[i32(0)][i32(1)], frame_0.meshMat_0.data_0[i32(1)][i32(1)], frame_0.meshMat_0.data_0[i32(2)][i32(1)], frame_0.meshMat_0.data_0[i32(3)][i32(1)], frame_0.meshMat_0.data_0[i32(0)][i32(2)], frame_0.meshMat_0.data_0[i32(1)][i32(2)], frame_0.meshMat_0.data_0[i32(2)][i32(2)], frame_0.meshMat_0.data_0[i32(3)][i32(2)], frame_0.meshMat_0.data_0[i32(0)][i32(3)], frame_0.meshMat_0.data_0[i32(1)][i32(3)], frame_0.meshMat_0.data_0[i32(2)][i32(3)], frame_0.meshMat_0.data_0[i32(3)][i32(3)])))).xyz;
    output_0.uv_0 = _S1.in_uv_0;
    output_0.position_0 = (((vec4<f32>(_S2, 1.0f)) * (mat4x4<f32>(frame_0.projView_0.data_0[i32(0)][i32(0)], frame_0.projView_0.data_0[i32(1)][i32(0)], frame_0.projView_0.data_0[i32(2)][i32(0)], frame_0.projView_0.data_0[i32(3)][i32(0)], frame_0.projView_0.data_0[i32(0)][i32(1)], frame_0.projView_0.data_0[i32(1)][i32(1)], frame_0.projView_0.data_0[i32(2)][i32(1)], frame_0.projView_0.data_0[i32(3)][i32(1)], frame_0.projView_0.data_0[i32(0)][i32(2)], frame_0.projView_0.data_0[i32(1)][i32(2)], frame_0.projView_0.data_0[i32(2)][i32(2)], frame_0.projView_0.data_0[i32(3)][i32(2)], frame_0.projView_0.data_0[i32(0)][i32(3)], frame_0.projView_0.data_0[i32(1)][i32(3)], frame_0.projView_0.data_0[i32(2)][i32(3)], frame_0.projView_0.data_0[i32(3)][i32(3)]))));
    return output_0;
}

)rt";
constexpr auto FS = R"rt(
@binding(0) @group(0) var texture0_0 : texture_2d<f32>;

@binding(1) @group(0) var sampler0_0 : sampler;

struct pixelOutput_0
{
    @location(0) output_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) vertex_0 : vec3<f32>,
    @location(1) normal_0 : vec3<f32>,
    @location(2) uv_0 : vec2<f32>,
};

@fragment
fn fragmentMain( _S1 : pixelInput_0, @builtin(position) position_0 : vec4<f32>) -> pixelOutput_0
{
    var N_0 : vec3<f32> = normalize(_S1.normal_0);
    var L_0 : vec3<f32> = normalize(vec3<f32>(5.0f, 5.0f, 5.0f) - _S1.vertex_0);
    var _S2 : pixelOutput_0 = pixelOutput_0( vec4<f32>(vec3<f32>(0.10000000149011612f, 0.10000000149011612f, 0.10000000149011612f) + vec3<f32>(1.5f) * vec3<f32>(1.0f, 0.98000001907348633f, 0.93999999761581421f) * (vec3<f32>(max(dot(N_0, L_0), 0.0f)) * (textureSample((texture0_0), (sampler0_0), (_S1.uv_0))).xyz + vec3<f32>(pow(max(dot(N_0, normalize(L_0 + normalize(vec3<f32>(0.0f, 0.0f, 10.0f) - _S1.vertex_0))), 0.0f), 32.0f)) * vec3<f32>(0.5f, 0.5f, 0.5f)), 1.0f) );
    return _S2;
}

)rt";
