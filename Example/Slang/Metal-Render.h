#pragma once
// Generated from Example/Slang/Render.slang
// MSL from slangc -target metal -matrix-layout-column-major.
// Frame matrices are a constant buffer at [[buffer(3)]].
constexpr auto VS_ENTRY = "vertexMain";
constexpr auto FS_ENTRY = "fragmentMain";
constexpr auto VS = R"rt(
#include <metal_stdlib>
#include <metal_math>
#include <metal_texture>
using namespace metal;

#line 1 "D:/GithubProject/OpenRT/Example/Slang/Render.slang"
struct vertexMain_Result_0
{
    float4 position_0 [[position]];
    float3 vertex_0 [[user(TEXCOORD)]];
    float3 normal_0 [[user(TEXCOORD_1)]];
    float2 uv_0 [[user(TEXCOORD_2)]];
};


#line 1
struct vertexInput_0
{
    float3 in_vertex_0 [[attribute(0)]];
    float3 in_normal_0 [[attribute(1)]];
    float2 in_uv_0 [[attribute(2)]];
};


#line 1
struct _MatrixStorage_float4x4_ColMajornatural_0
{
    array<float4, int(4)> data_0;
};


#line 1
struct Frame_natural_0
{
    _MatrixStorage_float4x4_ColMajornatural_0 projView_0;
    _MatrixStorage_float4x4_ColMajornatural_0 meshMat_0;
};


struct VSOut_0
{
    float4 position_1;
    float3 vertex_1;
    float3 normal_1;
    float2 uv_1;
};


#line 8
[[vertex]] vertexMain_Result_0 vertexMain(vertexInput_0 _S1 [[stage_in]], Frame_natural_0 constant* frame_0 [[buffer(3)]])
{

#line 37
    thread VSOut_0 output_0;
    float3 _S2 = (((float4(_S1.in_vertex_0, 1.0f)) * (matrix<float,int(4),int(4)> (frame_0->meshMat_0.data_0[int(0)][int(0)], frame_0->meshMat_0.data_0[int(1)][int(0)], frame_0->meshMat_0.data_0[int(2)][int(0)], frame_0->meshMat_0.data_0[int(3)][int(0)], frame_0->meshMat_0.data_0[int(0)][int(1)], frame_0->meshMat_0.data_0[int(1)][int(1)], frame_0->meshMat_0.data_0[int(2)][int(1)], frame_0->meshMat_0.data_0[int(3)][int(1)], frame_0->meshMat_0.data_0[int(0)][int(2)], frame_0->meshMat_0.data_0[int(1)][int(2)], frame_0->meshMat_0.data_0[int(2)][int(2)], frame_0->meshMat_0.data_0[int(3)][int(2)], frame_0->meshMat_0.data_0[int(0)][int(3)], frame_0->meshMat_0.data_0[int(1)][int(3)], frame_0->meshMat_0.data_0[int(2)][int(3)], frame_0->meshMat_0.data_0[int(3)][int(3)])))).xyz;

#line 38
    (&output_0)->vertex_1 = _S2;
    (&output_0)->normal_1 = (((float4(_S1.in_normal_0, 0.0f)) * (matrix<float,int(4),int(4)> (frame_0->meshMat_0.data_0[int(0)][int(0)], frame_0->meshMat_0.data_0[int(1)][int(0)], frame_0->meshMat_0.data_0[int(2)][int(0)], frame_0->meshMat_0.data_0[int(3)][int(0)], frame_0->meshMat_0.data_0[int(0)][int(1)], frame_0->meshMat_0.data_0[int(1)][int(1)], frame_0->meshMat_0.data_0[int(2)][int(1)], frame_0->meshMat_0.data_0[int(3)][int(1)], frame_0->meshMat_0.data_0[int(0)][int(2)], frame_0->meshMat_0.data_0[int(1)][int(2)], frame_0->meshMat_0.data_0[int(2)][int(2)], frame_0->meshMat_0.data_0[int(3)][int(2)], frame_0->meshMat_0.data_0[int(0)][int(3)], frame_0->meshMat_0.data_0[int(1)][int(3)], frame_0->meshMat_0.data_0[int(2)][int(3)], frame_0->meshMat_0.data_0[int(3)][int(3)])))).xyz;
    (&output_0)->uv_1 = _S1.in_uv_0;
    (&output_0)->position_1 = (((float4(_S2, 1.0f)) * (matrix<float,int(4),int(4)> (frame_0->projView_0.data_0[int(0)][int(0)], frame_0->projView_0.data_0[int(1)][int(0)], frame_0->projView_0.data_0[int(2)][int(0)], frame_0->projView_0.data_0[int(3)][int(0)], frame_0->projView_0.data_0[int(0)][int(1)], frame_0->projView_0.data_0[int(1)][int(1)], frame_0->projView_0.data_0[int(2)][int(1)], frame_0->projView_0.data_0[int(3)][int(1)], frame_0->projView_0.data_0[int(0)][int(2)], frame_0->projView_0.data_0[int(1)][int(2)], frame_0->projView_0.data_0[int(2)][int(2)], frame_0->projView_0.data_0[int(3)][int(2)], frame_0->projView_0.data_0[int(0)][int(3)], frame_0->projView_0.data_0[int(1)][int(3)], frame_0->projView_0.data_0[int(2)][int(3)], frame_0->projView_0.data_0[int(3)][int(3)]))));

#line 41
    thread vertexMain_Result_0 _S3;

#line 41
    (&_S3)->position_0 = output_0.position_1;

#line 41
    (&_S3)->vertex_0 = output_0.vertex_1;

#line 41
    (&_S3)->normal_0 = output_0.normal_1;

#line 41
    (&_S3)->uv_0 = output_0.uv_1;

#line 41
    return _S3;
}

)rt";
constexpr auto FS = R"rt(
#include <metal_stdlib>
#include <metal_math>
#include <metal_texture>
using namespace metal;

#line 90 "core"
struct pixelOutput_0
{
    float4 output_0 [[color(0)]];
};


#line 90
struct pixelInput_0
{
    float3 vertex_0 [[user(TEXCOORD)]];
    float3 normal_0 [[user(TEXCOORD_1)]];
    float2 uv_0 [[user(TEXCOORD_2)]];
};


#line 90
struct KernelContext_0
{
    texture2d<float, access::sample> texture0_0;
    sampler sampler0_0;
};


#line 55 "D:/GithubProject/OpenRT/Example/Slang/Render.slang"
[[fragment]] pixelOutput_0 fragmentMain(pixelInput_0 _S1 [[stage_in]], float4 position_0 [[position]], texture2d<float, access::sample> texture0_1 [[texture(0)]], sampler sampler0_1 [[sampler(1)]])
{

#line 55
    thread KernelContext_0 kernelContext_0;

#line 55
    (&kernelContext_0)->texture0_0 = texture0_1;

#line 55
    (&kernelContext_0)->sampler0_0 = sampler0_1;

    float3 N_0 = normalize(_S1.normal_0);
    float3 L_0 = normalize(float3(5.0f, 5.0f, 5.0f) - _S1.vertex_0);

#line 58
    pixelOutput_0 _S2 = { float4(float3(0.10000000149011612f, 0.10000000149011612f, 0.10000000149011612f) + float3(1.5f)  * float3(1.0f, 0.98000001907348633f, 0.93999999761581421f) * (float3(max(dot(N_0, L_0), 0.0f))  * ((texture0_1).sample((sampler0_1), (_S1.uv_0))).xyz + float3(pow(max(dot(N_0, normalize(L_0 + normalize(float3(0.0f, 0.0f, 10.0f) - _S1.vertex_0))), 0.0f), 32.0f))  * float3(0.5f, 0.5f, 0.5f)), 1.0f) };

#line 72
    return _S2;
}

)rt";
