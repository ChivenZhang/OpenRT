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
#ifdef DIRECTX_IMPLEMENTATION
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "DirectX.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <numeric>
#include <vector>
#include <windows.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

static D3D12_FILTER rt_to_dx_filter(rt_filter_t minFilter, rt_filter_t magFilter)
{
    switch (minFilter)
    {
        case RT_NEAREST:
            switch (magFilter)
            {
                case RT_NEAREST: return D3D12_FILTER_MIN_MAG_MIP_POINT;
                default: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
            }
        case RT_LINEAR:
            switch (magFilter)
            {
                case RT_NEAREST: return D3D12_FILTER_MIN_MAG_MIP_POINT;
                default: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
            }
        case RT_NEAREST_MIPMAP_NEAREST:
            switch (magFilter)
            {
                case RT_NEAREST: return D3D12_FILTER_MIN_MAG_MIP_POINT;
                default: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
            }
        case RT_LINEAR_MIPMAP_NEAREST: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        case RT_NEAREST_MIPMAP_LINEAR: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        case RT_LINEAR_MIPMAP_LINEAR: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
        default: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    }
}

static D3D12_TEXTURE_ADDRESS_MODE rt_to_dx_address(rt_address_t address)
{
    switch (address)
    {
        case RT_REPEAT: return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        case RT_CLAMP_TO_EDGE: return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        case RT_CLAMP_TO_BORDER: return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
        case RT_MIRRORED_REPEAT: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
        case RT_MIRROR_CLAMP_TO_EDGE: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR_ONCE;
        default: return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    }
}

static bool rt_has_mipmap_filter(rt_filter_t minFilter)
{
    switch (minFilter)
    {
        case RT_NEAREST: return false;
        case RT_LINEAR: return false;
        case RT_NEAREST_MIPMAP_NEAREST: return true;
        case RT_LINEAR_MIPMAP_NEAREST: return true;
        case RT_NEAREST_MIPMAP_LINEAR: return true;
        case RT_LINEAR_MIPMAP_LINEAR: return true;
        default: return false;
    }
}

static DXGI_FORMAT rt_to_dx_texture_format(rt_texture_format_t format)
{
    switch (format)
    {
        case RT_TEXTURE_NONE: return DXGI_FORMAT_UNKNOWN;
        case RT_TEXTURE_R8UNORM: return DXGI_FORMAT_R8_UNORM;
        case RT_TEXTURE_R8SNORM: return DXGI_FORMAT_R8_SNORM;
        case RT_TEXTURE_R8UINT: return DXGI_FORMAT_R8_UINT;
        case RT_TEXTURE_R8SINT: return DXGI_FORMAT_R8_SINT;
        case RT_TEXTURE_R16UNORM: return DXGI_FORMAT_R16_UNORM;
        case RT_TEXTURE_R16SNORM: return DXGI_FORMAT_R16_SNORM;
        case RT_TEXTURE_R16UINT: return DXGI_FORMAT_R16_UINT;
        case RT_TEXTURE_R16SINT: return DXGI_FORMAT_R16_SINT;
        case RT_TEXTURE_R16FLOAT: return DXGI_FORMAT_R16_FLOAT;
        case RT_TEXTURE_RG8UNORM: return DXGI_FORMAT_R8G8_UNORM;
        case RT_TEXTURE_RG8SNORM: return DXGI_FORMAT_R8G8_SNORM;
        case RT_TEXTURE_RG8UINT: return DXGI_FORMAT_R8G8_UINT;
        case RT_TEXTURE_RG8SINT: return DXGI_FORMAT_R8G8_SINT;
        case RT_TEXTURE_R32UINT: return DXGI_FORMAT_R32_UINT;
        case RT_TEXTURE_R32SINT: return DXGI_FORMAT_R32_SINT;
        case RT_TEXTURE_R32FLOAT: return DXGI_FORMAT_R32_FLOAT;
        case RT_TEXTURE_RG16UNORM: return DXGI_FORMAT_R16G16_UNORM;
        case RT_TEXTURE_RG16SNORM: return DXGI_FORMAT_R16G16_SNORM;
        case RT_TEXTURE_RG16UINT: return DXGI_FORMAT_R16G16_UINT;
        case RT_TEXTURE_RG16SINT: return DXGI_FORMAT_R16G16_SINT;
        case RT_TEXTURE_RG16FLOAT: return DXGI_FORMAT_R16G16_FLOAT;
        case RT_TEXTURE_RGBA8UNORM: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case RT_TEXTURE_RGBA8UNORM_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        case RT_TEXTURE_RGBA8SNORM: return DXGI_FORMAT_R8G8B8A8_SNORM;
        case RT_TEXTURE_RGBA8UINT: return DXGI_FORMAT_R8G8B8A8_UINT;
        case RT_TEXTURE_RGBA8SINT: return DXGI_FORMAT_R8G8B8A8_SINT;
        case RT_TEXTURE_BGRA8UNORM: return DXGI_FORMAT_B8G8R8A8_UNORM;
        case RT_TEXTURE_BGRA8UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        case RT_TEXTURE_RGB10A2UINT: return DXGI_FORMAT_R10G10B10A2_UINT;
        case RT_TEXTURE_RGB10A2UNORM: return DXGI_FORMAT_R10G10B10A2_UNORM;
        case RT_TEXTURE_RG11B10UFLOAT: return DXGI_FORMAT_R11G11B10_FLOAT;
        case RT_TEXTURE_RGB9E5UFLOAT: return DXGI_FORMAT_R9G9B9E5_SHAREDEXP;
        case RT_TEXTURE_RG32UINT: return DXGI_FORMAT_R32G32_UINT;
        case RT_TEXTURE_RG32SINT: return DXGI_FORMAT_R32G32_SINT;
        case RT_TEXTURE_RG32FLOAT: return DXGI_FORMAT_R32G32_FLOAT;
        case RT_TEXTURE_RGBA16UNORM: return DXGI_FORMAT_R16G16B16A16_UNORM;
        case RT_TEXTURE_RGBA16SNORM: return DXGI_FORMAT_R16G16B16A16_SNORM;
        case RT_TEXTURE_RGBA16UINT: return DXGI_FORMAT_R16G16B16A16_UINT;
        case RT_TEXTURE_RGBA16SINT: return DXGI_FORMAT_R16G16B16A16_SINT;
        case RT_TEXTURE_RGBA16FLOAT: return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case RT_TEXTURE_RGBA32UINT: return DXGI_FORMAT_R32G32B32A32_UINT;
        case RT_TEXTURE_RGBA32SINT: return DXGI_FORMAT_R32G32B32A32_SINT;
        case RT_TEXTURE_RGBA32FLOAT: return DXGI_FORMAT_R32G32B32A32_FLOAT;
        case RT_TEXTURE_STENCIL8: return DXGI_FORMAT_D24_UNORM_S8_UINT;
        case RT_TEXTURE_DEPTH16UNORM: return DXGI_FORMAT_D16_UNORM;
        case RT_TEXTURE_DEPTH24PLUS: return DXGI_FORMAT_D32_FLOAT;
        case RT_TEXTURE_DEPTH24PLUS_STENCIL8: return DXGI_FORMAT_D24_UNORM_S8_UINT;
        case RT_TEXTURE_DEPTH32FLOAT: return DXGI_FORMAT_D32_FLOAT;
        case RT_TEXTURE_DEPTH32FLOAT_STENCIL8: return DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
        default: return DXGI_FORMAT_UNKNOWN;
    }
}

static UINT rt_to_dx_sample_count(rt_texture_sample_t samples)
{
    switch (samples)
    {
        case RT_TEXTURE_SAMPLE_1X: return 1;
        case RT_TEXTURE_SAMPLE_4X: return 4;
        default: return 1;
    }
}

static DXGI_FORMAT rt_to_dx_vertex_format(rt_vertex_format_t format)
{
    switch (format)
    {
        case RT_VERTEX_NONE: return DXGI_FORMAT_UNKNOWN;
        case RT_VERTEX_UINT8: return DXGI_FORMAT_R8_UINT;
        case RT_VERTEX_UINT8X2: return DXGI_FORMAT_R8G8_UINT;
        case RT_VERTEX_UINT8X4: return DXGI_FORMAT_R8G8B8A8_UINT;
        case RT_VERTEX_SINT8: return DXGI_FORMAT_R8_SINT;
        case RT_VERTEX_SINT8X2: return DXGI_FORMAT_R8G8_SINT;
        case RT_VERTEX_SINT8X4: return DXGI_FORMAT_R8G8B8A8_SINT;
        case RT_VERTEX_UNORM8: return DXGI_FORMAT_R8_UNORM;
        case RT_VERTEX_UNORM8X2: return DXGI_FORMAT_R8G8_UNORM;
        case RT_VERTEX_UNORM8X4: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case RT_VERTEX_SNORM8: return DXGI_FORMAT_R8_SNORM;
        case RT_VERTEX_SNORM8X2: return DXGI_FORMAT_R8G8_SNORM;
        case RT_VERTEX_SNORM8X4: return DXGI_FORMAT_R8G8B8A8_SNORM;
        case RT_VERTEX_UINT16: return DXGI_FORMAT_R16_UINT;
        case RT_VERTEX_UINT16X2: return DXGI_FORMAT_R16G16_UINT;
        case RT_VERTEX_UINT16X4: return DXGI_FORMAT_R16G16B16A16_UINT;
        case RT_VERTEX_SINT16: return DXGI_FORMAT_R16_SINT;
        case RT_VERTEX_SINT16X2: return DXGI_FORMAT_R16G16_SINT;
        case RT_VERTEX_SINT16X4: return DXGI_FORMAT_R16G16B16A16_SINT;
        case RT_VERTEX_UNORM16: return DXGI_FORMAT_R16_UNORM;
        case RT_VERTEX_UNORM16X2: return DXGI_FORMAT_R16G16_UNORM;
        case RT_VERTEX_UNORM16X4: return DXGI_FORMAT_R16G16B16A16_UNORM;
        case RT_VERTEX_SNORM16: return DXGI_FORMAT_R16_SNORM;
        case RT_VERTEX_SNORM16X2: return DXGI_FORMAT_R16G16_SNORM;
        case RT_VERTEX_SNORM16X4: return DXGI_FORMAT_R16G16B16A16_SNORM;
        case RT_VERTEX_FLOAT16: return DXGI_FORMAT_R16_FLOAT;
        case RT_VERTEX_FLOAT16X2: return DXGI_FORMAT_R16G16_FLOAT;
        case RT_VERTEX_FLOAT16X4: return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case RT_VERTEX_FLOAT32: return DXGI_FORMAT_R32_FLOAT;
        case RT_VERTEX_FLOAT32X2: return DXGI_FORMAT_R32G32_FLOAT;
        case RT_VERTEX_FLOAT32X3: return DXGI_FORMAT_R32G32B32_FLOAT;
        case RT_VERTEX_FLOAT32X4: return DXGI_FORMAT_R32G32B32A32_FLOAT;
        case RT_VERTEX_UINT32: return DXGI_FORMAT_R32_UINT;
        case RT_VERTEX_UINT32X2: return DXGI_FORMAT_R32G32_UINT;
        case RT_VERTEX_UINT32X3: return DXGI_FORMAT_R32G32B32_UINT;
        case RT_VERTEX_UINT32X4: return DXGI_FORMAT_R32G32B32A32_UINT;
        case RT_VERTEX_SINT32: return DXGI_FORMAT_R32_SINT;
        case RT_VERTEX_SINT32X2: return DXGI_FORMAT_R32G32_SINT;
        case RT_VERTEX_SINT32X3: return DXGI_FORMAT_R32G32B32_SINT;
        case RT_VERTEX_SINT32X4: return DXGI_FORMAT_R32G32B32A32_SINT;
        default: return DXGI_FORMAT_UNKNOWN;
    }
}

static D3D12_COMPARISON_FUNC rt_to_dx_compare(rt_compare_op_t func)
{
    switch (func)
    {
        case RT_NEVER: return D3D12_COMPARISON_FUNC_NEVER;
        case RT_LESS: return D3D12_COMPARISON_FUNC_LESS;
        case RT_EQUAL: return D3D12_COMPARISON_FUNC_EQUAL;
        case RT_LEQUAL: return D3D12_COMPARISON_FUNC_LESS_EQUAL;
        case RT_GREATER: return D3D12_COMPARISON_FUNC_GREATER;
        case RT_NOTEQUAL: return D3D12_COMPARISON_FUNC_NOT_EQUAL;
        case RT_GEQUAL: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
        case RT_ALWAYS: return D3D12_COMPARISON_FUNC_ALWAYS;
        default: return D3D12_COMPARISON_FUNC_ALWAYS;
    }
}

static D3D12_BLEND rt_to_dx_blend(rt_blend_factor_t factor)
{
    switch (factor)
    {
        case RT_BLEND_ZERO: return D3D12_BLEND_ZERO;
        case RT_BLEND_ONE: return D3D12_BLEND_ONE;
        case RT_BLEND_SRC_COLOR: return D3D12_BLEND_SRC_COLOR;
        case RT_BLEND_ONE_MINUS_SRC_COLOR: return D3D12_BLEND_INV_SRC_COLOR;
        case RT_BLEND_SRC_ALPHA: return D3D12_BLEND_SRC_ALPHA;
        case RT_BLEND_ONE_MINUS_SRC_ALPHA: return D3D12_BLEND_INV_SRC_ALPHA;
        case RT_BLEND_DST_ALPHA: return D3D12_BLEND_DEST_ALPHA;
        case RT_BLEND_ONE_MINUS_DST_ALPHA: return D3D12_BLEND_INV_DEST_ALPHA;
        case RT_BLEND_DST_COLOR: return D3D12_BLEND_DEST_COLOR;
        case RT_BLEND_ONE_MINUS_DST_COLOR: return D3D12_BLEND_INV_DEST_COLOR;
        case RT_BLEND_SRC_ALPHA_SATURATE: return D3D12_BLEND_SRC_ALPHA_SAT;
        case RT_BLEND_CONSTANT_COLOR: return D3D12_BLEND_BLEND_FACTOR;
        case RT_BLEND_ONE_MINUS_CONSTANT_COLOR: return D3D12_BLEND_INV_BLEND_FACTOR;
        case RT_BLEND_CONSTANT_ALPHA: return D3D12_BLEND_ONE;
        case RT_BLEND_ONE_MINUS_CONSTANT_ALPHA: return D3D12_BLEND_ONE;
        default: return D3D12_BLEND_ONE;
    }
}

static D3D12_BLEND_OP rt_to_dx_blend_op(rt_blend_op_t func)
{
    switch (func)
    {
        case RT_FUNC_ADD: return D3D12_BLEND_OP_ADD;
        case RT_MIN: return D3D12_BLEND_OP_MIN;
        case RT_MAX: return D3D12_BLEND_OP_MAX;
        case RT_FUNC_SUBTRACT: return D3D12_BLEND_OP_SUBTRACT;
        case RT_FUNC_REVERSE_SUBTRACT: return D3D12_BLEND_OP_REV_SUBTRACT;
        default: return D3D12_BLEND_OP_ADD;
    }
}

static D3D12_CULL_MODE rt_to_dx_cull(rt_cull_mode_t mode)
{
    switch (mode)
    {
        case RT_CULL_NONE: return D3D12_CULL_MODE_NONE;
        case RT_CULL_FRONT: return D3D12_CULL_MODE_FRONT;
        case RT_CULL_BACK: return D3D12_CULL_MODE_BACK;
        case RT_CULL_FRONT_AND_BACK: return D3D12_CULL_MODE_NONE;
        default: return D3D12_CULL_MODE_NONE;
    }
}

static D3D12_FILL_MODE rt_to_dx_fill(rt_fill_mode_t fill)
{
    switch (fill)
    {
        case RT_POINT: return D3D12_FILL_MODE_WIREFRAME;
        case RT_LINE: return D3D12_FILL_MODE_WIREFRAME;
        case RT_FILL: return D3D12_FILL_MODE_SOLID;
        default: return D3D12_FILL_MODE_SOLID;
    }
}

static D3D12_PRIMITIVE_TOPOLOGY rt_to_dx_topology(rt_primitive_t primitive)
{
    switch (primitive)
    {
        case RT_POINTS: return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
        case RT_LINES: return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
        case RT_LINE_STRIP: return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
        case RT_TRIANGLES: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        case RT_TRIANGLE_STRIP: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
        default: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    }
}

static D3D12_PRIMITIVE_TOPOLOGY_TYPE rt_to_dx_topology_type(rt_primitive_t primitive)
{
    switch (primitive)
    {
        case RT_POINTS: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
        case RT_LINES:
        case RT_LINE_STRIP: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
        case RT_TRIANGLES:
        case RT_TRIANGLE_STRIP: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        default: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    }
}

static D3D12_STENCIL_OP rt_to_dx_stencil_op(rt_stencil_op_t op)
{
    switch (op)
    {
        case RT_STENCIL_ZERO: return D3D12_STENCIL_OP_ZERO;
        case RT_STENCIL_INVERT: return D3D12_STENCIL_OP_INVERT;
        case RT_STENCIL_KEEP: return D3D12_STENCIL_OP_KEEP;
        case RT_STENCIL_REPLACE: return D3D12_STENCIL_OP_REPLACE;
        case RT_STENCIL_INCR: return D3D12_STENCIL_OP_INCR_SAT;
        case RT_STENCIL_DECR: return D3D12_STENCIL_OP_DECR_SAT;
        case RT_STENCIL_INCR_WRAP: return D3D12_STENCIL_OP_INCR;
        case RT_STENCIL_DECR_WRAP: return D3D12_STENCIL_OP_DECR;
        default: return D3D12_STENCIL_OP_KEEP;
    }
}

static uint32_t rt_to_dx_vertex_size(rt_vertex_format_t format)
{
    switch (format)
    {
        case RT_VERTEX_NONE: return 0;
        case RT_VERTEX_UINT8: return 1;
        case RT_VERTEX_UINT8X2: return 2;
        case RT_VERTEX_UINT8X4: return 4;
        case RT_VERTEX_SINT8: return 1;
        case RT_VERTEX_SINT8X2: return 2;
        case RT_VERTEX_SINT8X4: return 4;
        case RT_VERTEX_UNORM8: return 1;
        case RT_VERTEX_UNORM8X2: return 2;
        case RT_VERTEX_UNORM8X4: return 4;
        case RT_VERTEX_SNORM8: return 1;
        case RT_VERTEX_SNORM8X2: return 2;
        case RT_VERTEX_SNORM8X4: return 4;
        case RT_VERTEX_UINT16: return 2;
        case RT_VERTEX_UINT16X2: return 4;
        case RT_VERTEX_UINT16X4: return 8;
        case RT_VERTEX_SINT16: return 2;
        case RT_VERTEX_SINT16X2: return 4;
        case RT_VERTEX_SINT16X4: return 8;
        case RT_VERTEX_UNORM16: return 2;
        case RT_VERTEX_UNORM16X2: return 4;
        case RT_VERTEX_UNORM16X4: return 8;
        case RT_VERTEX_SNORM16: return 2;
        case RT_VERTEX_SNORM16X2: return 4;
        case RT_VERTEX_SNORM16X4: return 8;
        case RT_VERTEX_FLOAT16: return 2;
        case RT_VERTEX_FLOAT16X2: return 4;
        case RT_VERTEX_FLOAT16X4: return 8;
        case RT_VERTEX_FLOAT32: return 4;
        case RT_VERTEX_FLOAT32X2: return 8;
        case RT_VERTEX_FLOAT32X3: return 12;
        case RT_VERTEX_FLOAT32X4: return 16;
        case RT_VERTEX_UINT32: return 4;
        case RT_VERTEX_UINT32X2: return 8;
        case RT_VERTEX_UINT32X3: return 12;
        case RT_VERTEX_UINT32X4: return 16;
        case RT_VERTEX_SINT32: return 4;
        case RT_VERTEX_SINT32X2: return 8;
        case RT_VERTEX_SINT32X3: return 12;
        case RT_VERTEX_SINT32X4: return 16;
        default: return 0;
    }
}

static uint32_t rt_to_dx_vertex_stride(rt_vertex_t const& layout)
{
    // stride != 0: use it as-is; stride == 0: tight-pack from the attributes
    if (layout.stride)
        return layout.stride;
    uint32_t stride = 0;
    for (auto& attrib : layout.attrib)
    {
        if (attrib.format == RT_VERTEX_NONE)
            continue;
        uint32_t end = attrib.offset + rt_to_dx_vertex_size(attrib.format);
        if (end > stride)
            stride = end;
    }
    return stride;
}

static uint32_t rt_to_dx_index_size(rt_index_type_t type)
{
    switch (type)
    {
        case RT_INDEX_UINT16: return 2;
        case RT_INDEX_UINT32: return 4;
        default: return 4;
    }
}

static DXGI_FORMAT rt_to_dx_index_type(rt_index_type_t type)
{
    switch (type)
    {
        case RT_INDEX_UINT16: return DXGI_FORMAT_R16_UINT;
        case RT_INDEX_UINT32: return DXGI_FORMAT_R32_UINT;
        default: return DXGI_FORMAT_R32_UINT;
    }
}

static uint32_t dx_format_bytes(DXGI_FORMAT format)
{
    switch (format)
    {
        case DXGI_FORMAT_R32G32B32A32_FLOAT:
        case DXGI_FORMAT_R32G32B32A32_UINT:
        case DXGI_FORMAT_R32G32B32A32_SINT:
            return 16;
        case DXGI_FORMAT_R16G16B16A16_FLOAT:
        case DXGI_FORMAT_R16G16B16A16_UNORM:
        case DXGI_FORMAT_R16G16B16A16_UINT:
        case DXGI_FORMAT_R16G16B16A16_SNORM:
        case DXGI_FORMAT_R16G16B16A16_SINT:
            return 8;
        case DXGI_FORMAT_R32G32_FLOAT:
        case DXGI_FORMAT_R32G32_UINT:
        case DXGI_FORMAT_R32G32_SINT:
            return 8;
        case DXGI_FORMAT_D32_FLOAT_S8X24_UINT:
            return 8;
        case DXGI_FORMAT_R10G10B10A2_UNORM:
        case DXGI_FORMAT_R10G10B10A2_UINT:
        case DXGI_FORMAT_R11G11B10_FLOAT:
            return 4;
        case DXGI_FORMAT_R8G8B8A8_UNORM:
        case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
        case DXGI_FORMAT_R8G8B8A8_UINT:
        case DXGI_FORMAT_R8G8B8A8_SNORM:
        case DXGI_FORMAT_R8G8B8A8_SINT:
            return 4;
        case DXGI_FORMAT_R16G16_FLOAT:
        case DXGI_FORMAT_R16G16_UNORM:
        case DXGI_FORMAT_R16G16_UINT:
        case DXGI_FORMAT_R16G16_SNORM:
        case DXGI_FORMAT_R16G16_SINT:
            return 4;
        case DXGI_FORMAT_D32_FLOAT:
        case DXGI_FORMAT_R32_FLOAT:
        case DXGI_FORMAT_R32_UINT:
        case DXGI_FORMAT_R32_SINT:
            return 4;
        case DXGI_FORMAT_D24_UNORM_S8_UINT:
            return 4;
        case DXGI_FORMAT_R8G8_UNORM:
        case DXGI_FORMAT_R8G8_UINT:
        case DXGI_FORMAT_R8G8_SNORM:
        case DXGI_FORMAT_R8G8_SINT:
            return 2;
        case DXGI_FORMAT_R16_FLOAT:
        case DXGI_FORMAT_D16_UNORM:
        case DXGI_FORMAT_R16_UNORM:
        case DXGI_FORMAT_R16_UINT:
        case DXGI_FORMAT_R16_SNORM:
        case DXGI_FORMAT_R16_SINT:
            return 2;
        case DXGI_FORMAT_R8_UNORM:
        case DXGI_FORMAT_R8_UINT:
        case DXGI_FORMAT_R8_SNORM:
        case DXGI_FORMAT_R8_SINT:
            return 1;
        case DXGI_FORMAT_R9G9B9E5_SHAREDEXP:
            return 4;
        case DXGI_FORMAT_B8G8R8A8_UNORM:
        case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
            return 4;
        default: return 4;
    }
}

static bool dx_is_depth(DXGI_FORMAT format)
{
    return format == DXGI_FORMAT_D16_UNORM || format == DXGI_FORMAT_D32_FLOAT ||
           format == DXGI_FORMAT_D24_UNORM_S8_UINT || format == DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
}

static DXGI_FORMAT dx_typeless(DXGI_FORMAT format)
{
    switch (format)
    {
        case DXGI_FORMAT_D16_UNORM: return DXGI_FORMAT_R16_TYPELESS;
        case DXGI_FORMAT_D32_FLOAT: return DXGI_FORMAT_R32_TYPELESS;
        case DXGI_FORMAT_D24_UNORM_S8_UINT: return DXGI_FORMAT_R24G8_TYPELESS;
        case DXGI_FORMAT_D32_FLOAT_S8X24_UINT: return DXGI_FORMAT_R32G8X24_TYPELESS;
        default: return format;
    }
}

static DXGI_FORMAT dx_srv_format(DXGI_FORMAT format)
{
    switch (format)
    {
        case DXGI_FORMAT_D16_UNORM: return DXGI_FORMAT_R16_UNORM;
        case DXGI_FORMAT_D32_FLOAT: return DXGI_FORMAT_R32_FLOAT;
        case DXGI_FORMAT_D24_UNORM_S8_UINT: return DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
        case DXGI_FORMAT_D32_FLOAT_S8X24_UINT: return DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
        default: return format;
    }
}

enum dx_binding_kind_t : uint32_t
{
    DX_KIND_NONE = 0,
    DX_KIND_CBV,
    DX_KIND_STORAGE,
    DX_KIND_SRV,
    DX_KIND_UAV,
    DX_KIND_SAMPLER,
};

// ====================================================================

struct dx_buffer_native_t
{
    ComPtr<ID3D12Resource> handle;
    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;
    D3D12_HEAP_TYPE heap = D3D12_HEAP_TYPE_DEFAULT;
    void* mapped = nullptr;
    size_t mappedOffset = 0;
    size_t mappedSize = 0;
    ComPtr<ID3D12Resource> mappedStaging;
    bool mappedReadback = false;
    uint32_t bindlessBuffer = 0;
};

struct dx_texture_native_t
{
    ComPtr<ID3D12Resource> handle;
    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    uint32_t levels = 1;
    uint32_t layers = 1;
    uint32_t width = 1, height = 1, depth = 1;
    rt_texture_target_t target = RT_TEXTURE_2D;
    rt_texture_format_t rtFormat = RT_TEXTURE_NONE;
    rt_texture_usages_t usages = 0;
    uint32_t samples = 1;
};

struct dx_texture_view_native_t
{
    D3D12_SHADER_RESOURCE_VIEW_DESC srv = {};
    dx_texture_native_t* texture = nullptr;
    uint32_t bindlessTexture = 0;
};

struct dx_sampler_native_t
{
    D3D12_SAMPLER_DESC desc = {};
};

struct dx_layout_native_t
{
    ComPtr<ID3D12RootSignature> rootSignature;
    dx_binding_kind_t kinds[RT_MAX_BINDING_HANDLE_NUM] = {};
    uint32_t bindings[RT_MAX_BINDING_HANDLE_NUM] = {};
    uint32_t entryIndex[RT_MAX_BINDING_HANDLE_NUM] = {};
    uint32_t count = 0;
    uint32_t bindlessTextureRoot = 0;
    uint32_t bindlessBufferRoot = 0;
};

struct dx_binding_native_t
{
    dx_layout_native_t* layout = nullptr;
    rt_binding_entry_t entry[RT_MAX_BINDING_HANDLE_NUM] = {};
};

struct dx_module_native_t
{
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipeline;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    bool hasPsoDesc = false;
    DXGI_FORMAT psoDepthFormat = DXGI_FORMAT_UNKNOWN;
    std::map<uint32_t, ComPtr<ID3D12PipelineState>> depthPipelines;
    std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;
    D3D12_SHADER_BYTECODE vshader = {}, tshader = {}, mshader = {}, fshader = {}, cshader = {};
    std::vector<uint8_t> vcode, tcode, mcode, fcode, ccode;
    D3D12_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    uint32_t colorCount = 0;

    dx_binding_kind_t kinds[RT_MAX_BINDING_HANDLE_NUM] = {};
    uint32_t descriptorBindings[RT_MAX_BINDING_HANDLE_NUM] = {};
    uint32_t descriptorCount = 0;
    uint32_t bindlessTextureRoot = 0;
    uint32_t bindlessBufferRoot = 0;
};

struct dx_mesh_native_t
{
    uint32_t vertexCount = 0;
    uint32_t indexCount = 0;
};

struct dx_pass_compute_native_t { uint32_t dummy = 0; };
struct dx_pass_transfer_native_t { uint32_t dummy = 0; };

struct dx_staging_t
{
    ComPtr<ID3D12Resource> buffer;
};

// Reusable upload-heap chunks for batched staging copies; reset after the GPU fence.
struct dx_upload_chunk_t
{
    ComPtr<ID3D12Resource> buffer;
    uint8_t* mapped = nullptr;
    size_t capacity = 0;
    size_t cursor = 0;
};

struct dx_upload_slice_t
{
    ID3D12Resource* buffer = nullptr;
    size_t offset = 0;
    uint8_t* mapped = nullptr;
};

struct dx_native_t
{
    uint32_t bufferID = 0, textureID = 0, textureViewID = 0, samplerID = 0, layoutID = 0, bindingID = 0, moduleID = 0;
    uint32_t meshID = 0, passID = 0;
    rt_limits_t limits;

    std::map<uint32_t, dx_buffer_native_t> buffers;
    std::map<uint32_t, dx_texture_native_t> textures;
    std::map<uint32_t, dx_texture_view_native_t> textureViews;
    std::map<uint32_t, dx_sampler_native_t> samplers;
    std::map<uint32_t, dx_layout_native_t> layouts;
    std::map<uint32_t, dx_binding_native_t> bindings;
    std::map<uint32_t, dx_module_native_t> modules;
    std::map<uint32_t, dx_mesh_native_t> meshes;
    std::map<uint32_t, dx_pass_compute_native_t> computePasses;
    std::map<uint32_t, dx_pass_transfer_native_t> transferPasses;

    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12CommandAllocator> allocator;
    ComPtr<ID3D12GraphicsCommandList> cmd;
    ComPtr<ID3D12GraphicsCommandList6> cmdMesh;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    ComPtr<ID3D12DescriptorHeap> dsvHeap;
    ComPtr<ID3D12DescriptorHeap> srvHeap;
    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    ComPtr<ID3D12Fence> fence;
    ComPtr<ID3D12CommandSignature> drawSignature;
    ComPtr<ID3D12CommandSignature> drawIndexedSignature;
    ComPtr<ID3D12CommandSignature> dispatchSignature;
    ComPtr<ID3D12CommandSignature> meshSignature;
    uint32_t meshStride = 0;
    HANDLE fenceEvent = nullptr;
    uint64_t fenceValue = 0;
    uint32_t rtvSize = 0, dsvSize = 0, srvSize = 0, samplerSize = 0;
    uint32_t srvCursor = 0, samplerCursor = 0;
    uint32_t bindlessTextureCursor = 0;
    std::vector<uint32_t> bindlessTextureFree;
    uint32_t bindlessBufferCursor = 1;
    std::vector<uint32_t> bindlessBufferFree;
    std::vector<dx_staging_t> pendingStaging;
    std::vector<dx_upload_chunk_t> uploadChunks;
    uint8_t pushData[128] = {};
    uint32_t pushCount = 0;
    D3D12_VIEWPORT lastViewport = {};
    D3D12_RECT lastScissor = {};
    bool hasViewport = false;
    bool hasScissor = false;
    DXGI_FORMAT currentDepthFormat = DXGI_FORMAT_UNKNOWN;
    float lastBlendConstant[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t lastStencilReference = 0;

    struct
    {
        rt_binding_type_t type = RT_BINDING_NONE;
        rt_buffer_t buffer = {};
        rt_buffer_bind_t buffer_bind = {};
        rt_texture_view_t texture_view = {};
        rt_texture_bind_t texture_bind = {};
        rt_texture_view_t storage_view = {};
        rt_texture_storage_bind_t storage_texture_bind = {};
        rt_sampler_t sampler = {};
        rt_sampler_bind_t sampler_bind = {};
    } currentBinding[RT_MAX_BINDING_HANDLE_NUM] = {};

    rt_module_type_t currentPassType = RT_MODULE_NONE;
    union
    {
        void* currentPipeline = nullptr;
        rt_pass_render_t* currentRenderPass;
        rt_pass_compute_t* currentComputePass;
        rt_pass_transfer_t* currentTransferPass;
    };
    rt_module_render_t* currentRenderModule = nullptr;
    rt_module_compute_t* currentComputeModule = nullptr;
    dx_binding_native_t* currentBindingGroup = nullptr;
} static direct;

static void dx_dump_debug_messages()
{
    ComPtr<ID3D12InfoQueue> infoQueue;
    if (FAILED(direct.device.As(&infoQueue))) return;
    UINT64 count = infoQueue->GetNumStoredMessages();
    for (UINT64 i = 0; i < count; ++i)
    {
        SIZE_T size = 0;
        infoQueue->GetMessage(i, nullptr, &size);
        if (!size) continue;
        std::vector<uint8_t> buffer(size);
        auto* message = (D3D12_MESSAGE*)buffer.data();
        if (SUCCEEDED(infoQueue->GetMessage(i, message, &size)))
            fprintf(stderr, "D3D12: %s\n", message->pDescription);
    }
    infoQueue->ClearStoredMessages();
}

static void dx_wait_gpu()
{
    if (!direct.queue || !direct.fence) return;
    uint64_t value = ++direct.fenceValue;
    direct.queue->Signal(direct.fence.Get(), value);
    if (direct.fence->GetCompletedValue() < value)
    {
        direct.fence->SetEventOnCompletion(value, direct.fenceEvent);
        WaitForSingleObject(direct.fenceEvent, INFINITE);
    }
}

static void dx_flush_staging()
{
    direct.pendingStaging.clear();
}

static constexpr size_t DX_UPLOAD_ALIGNMENT = 512;

static bool dx_upload_alloc(size_t size, dx_upload_slice_t& slice)
{
    if (size == 0) return false;
    const size_t alignedSize = (size + DX_UPLOAD_ALIGNMENT - 1) & ~(DX_UPLOAD_ALIGNMENT - 1);
    for (auto& chunk : direct.uploadChunks)
    {
        const size_t offset = (chunk.cursor + DX_UPLOAD_ALIGNMENT - 1) & ~(DX_UPLOAD_ALIGNMENT - 1);
        if (offset + alignedSize > chunk.capacity) continue;
        chunk.cursor = offset + alignedSize;
        slice.buffer = chunk.buffer.Get();
        slice.offset = offset;
        slice.mapped = chunk.mapped + offset;
        return true;
    }

    const size_t capacity = std::max<size_t>(4ull * 1024 * 1024, alignedSize);
    dx_upload_chunk_t chunk;
    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = capacity;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(direct.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&chunk.buffer))))
        return false;
    D3D12_RANGE range = {0, 0};
    if (FAILED(chunk.buffer->Map(0, &range, reinterpret_cast<void**>(&chunk.mapped))))
        return false;
    chunk.capacity = capacity;
    chunk.cursor = alignedSize;
    direct.uploadChunks.push_back(std::move(chunk));
    auto& added = direct.uploadChunks.back();
    slice.buffer = added.buffer.Get();
    slice.offset = 0;
    slice.mapped = added.mapped;
    return true;
}

static void dx_reset_upload_chunks()
{
    for (auto& chunk : direct.uploadChunks)
        chunk.cursor = 0;
}

static void dx_transition_buffer(dx_buffer_native_t& buffer, D3D12_RESOURCE_STATES dst)
{
    if (!buffer.handle || buffer.state == dst) return;
    // Upload/readback heap resources are implicitly in their fixed state and
    // cannot be transitioned with a resource barrier.
    if (buffer.heap != D3D12_HEAP_TYPE_DEFAULT)
    {
        buffer.state = dst;
        return;
    }
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = buffer.handle.Get();
    barrier.Transition.StateBefore = buffer.state;
    barrier.Transition.StateAfter = dst;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    direct.cmd->ResourceBarrier(1, &barrier);
    buffer.state = dst;
}

static void dx_transition_image(dx_texture_native_t& image, D3D12_RESOURCE_STATES dst)
{
    if (!image.handle || image.state == dst) return;
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = image.handle.Get();
    barrier.Transition.StateBefore = image.state;
    barrier.Transition.StateAfter = dst;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    direct.cmd->ResourceBarrier(1, &barrier);
    image.state = dst;
}

static dx_buffer_native_t* dx_buffer_native(rt_buffer_t const& buffer)
{
    if (!buffer.native || buffer.handle == 0) return nullptr;
    return (dx_buffer_native_t*)buffer.native;
}

static dx_texture_native_t* dx_texture_native(rt_texture_t const& texture)
{
    if (!texture.native || texture.handle == 0) return nullptr;
    return (dx_texture_native_t*)texture.native;
}

static dx_texture_view_native_t* dx_texture_view_native(rt_texture_view_t const& view)
{
    if (!view.native || view.handle == 0) return nullptr;
    return (dx_texture_view_native_t*)view.native;
}

static dx_sampler_native_t* dx_sampler_native(rt_sampler_t const& sampler)
{
    if (!sampler.native || sampler.handle == 0) return nullptr;
    return (dx_sampler_native_t*)sampler.native;
}

static dx_module_native_t* dx_current_module_native()
{
    if (direct.currentPassType == RT_MODULE_COMPUTE && direct.currentComputeModule)
        return (dx_module_native_t*)direct.currentComputeModule->native;
    if (direct.currentPassType == RT_MODULE_RENDER && direct.currentRenderModule)
        return (dx_module_native_t*)direct.currentRenderModule->native;
    return nullptr;
}

static rt_module_render_t const& dx_current_render_module()
{
    if (direct.currentRenderModule == nullptr)
    {
        fprintf(stderr, "Pipeline module not bound");
        abort();
    }
    return *direct.currentRenderModule;
}

static void dx_destroy_module_native(uint32_t handle, void*& native)
{
    direct.modules.erase(handle);
    native = nullptr;
}

static constexpr uint32_t DX_DYNAMIC_SRV_COUNT = 2048;
static constexpr uint32_t DX_BINDLESS_TEXTURE_CAPACITY = 65536;
static constexpr uint32_t DX_BINDLESS_BUFFER_CAPACITY = 65536;
static constexpr uint32_t DX_DYNAMIC_SAMPLER_COUNT = 256;

static D3D12_CPU_DESCRIPTOR_HANDLE dx_srv_cpu_index(uint32_t index)
{
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = direct.srvHeap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += (SIZE_T)index * direct.srvSize;
    return cpu;
}

static uint32_t dx_alloc_bindless_texture_view()
{
    if (!direct.bindlessTextureFree.empty())
    {
        uint32_t index = direct.bindlessTextureFree.back();
        direct.bindlessTextureFree.pop_back();
        return index;
    }
    if (direct.bindlessTextureCursor < DX_DYNAMIC_SRV_COUNT)
        direct.bindlessTextureCursor = DX_DYNAMIC_SRV_COUNT;
    if (direct.bindlessTextureCursor >= DX_BINDLESS_TEXTURE_CAPACITY)
    {
        fprintf(stderr, "DirectX: bindless texture heap exhausted");
        return 0;
    }
    return direct.bindlessTextureCursor++;
}

static void dx_release_bindless_texture_view(dx_texture_view_native_t& native)
{
    if (!native.bindlessTexture) return;
    direct.bindlessTextureFree.push_back(native.bindlessTexture);
    native.bindlessTexture = 0;
}

static uint32_t dx_alloc_bindless_buffer()
{
    if (!direct.bindlessBufferFree.empty())
    {
        uint32_t index = direct.bindlessBufferFree.back();
        direct.bindlessBufferFree.pop_back();
        return index;
    }
    if (direct.bindlessBufferCursor == 0)
        direct.bindlessBufferCursor = 1;
    if (direct.bindlessBufferCursor >= DX_BINDLESS_BUFFER_CAPACITY)
    {
        fprintf(stderr, "DirectX: bindless buffer heap exhausted");
        return 0;
    }
    return direct.bindlessBufferCursor++;
}

static void dx_release_bindless_buffer(dx_buffer_native_t& native)
{
    if (!native.bindlessBuffer) return;
    direct.bindlessBufferFree.push_back(native.bindlessBuffer);
    native.bindlessBuffer = 0;
}

static D3D12_GPU_DESCRIPTOR_HANDLE dx_alloc_srv()
{
    if (direct.srvCursor >= DX_DYNAMIC_SRV_COUNT - 1) direct.srvCursor = 1;
    uint32_t index = direct.srvCursor++;
    D3D12_GPU_DESCRIPTOR_HANDLE handle = direct.srvHeap->GetGPUDescriptorHandleForHeapStart();
    handle.ptr += (SIZE_T)index * direct.srvSize;
    return handle;
}

static D3D12_CPU_DESCRIPTOR_HANDLE dx_srv_cpu(D3D12_GPU_DESCRIPTOR_HANDLE gpu)
{
    SIZE_T offset = gpu.ptr - direct.srvHeap->GetGPUDescriptorHandleForHeapStart().ptr;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = direct.srvHeap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += offset;
    return cpu;
}

static D3D12_GPU_DESCRIPTOR_HANDLE dx_alloc_sampler()
{
    if (direct.samplerCursor >= DX_DYNAMIC_SAMPLER_COUNT) direct.samplerCursor = 0;
    uint32_t index = direct.samplerCursor++;
    D3D12_GPU_DESCRIPTOR_HANDLE handle = direct.samplerHeap->GetGPUDescriptorHandleForHeapStart();
    handle.ptr += (SIZE_T)index * direct.samplerSize;
    return handle;
}

static D3D12_CPU_DESCRIPTOR_HANDLE dx_sampler_cpu(D3D12_GPU_DESCRIPTOR_HANDLE gpu)
{
    SIZE_T offset = gpu.ptr - direct.samplerHeap->GetGPUDescriptorHandleForHeapStart().ptr;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = direct.samplerHeap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += offset;
    return cpu;
}

static void dx_flush_descriptors()
{
    auto* native = dx_current_module_native();
    if (!native || !native->rootSignature) return;

    ID3D12DescriptorHeap* heaps[] = {direct.srvHeap.Get(), direct.samplerHeap.Get()};
    direct.cmd->SetDescriptorHeaps(2, heaps);
    if (native->cshader.BytecodeLength)
        direct.cmd->SetComputeRootSignature(native->rootSignature.Get());
    else
        direct.cmd->SetGraphicsRootSignature(native->rootSignature.Get());

    auto* group = direct.currentBindingGroup;
    if (group && group->layout)
    {
    for (uint32_t i = 0; i < group->layout->count; ++i)
    {
        auto const& slot = group->entry[group->layout->entryIndex[i]];
        uint32_t root = i + 1;
        if (group->layout->kinds[i] == DX_KIND_CBV)
        {
            auto* buf = dx_buffer_native(slot.buffer);
            if (!buf) continue;
            dx_transition_buffer(*buf, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
            auto gpu = dx_alloc_srv();
            size_t bindOffset = slot.buffer_bind.offset;
            size_t bindSize = slot.buffer_bind.size;
            if (bindSize == (size_t)-1U)
                bindSize = slot.buffer.size > bindOffset ? slot.buffer.size - bindOffset : 0;
            D3D12_CONSTANT_BUFFER_VIEW_DESC cbv = {};
            cbv.BufferLocation = buf->handle->GetGPUVirtualAddress() + bindOffset;
            cbv.SizeInBytes = (UINT)((bindSize + 255ull) & ~255ull);
            direct.device->CreateConstantBufferView(&cbv, dx_srv_cpu(gpu));
            if (native->cshader.BytecodeLength) direct.cmd->SetComputeRootDescriptorTable(root, gpu);
            else direct.cmd->SetGraphicsRootDescriptorTable(root, gpu);
        }
        else if (group->layout->kinds[i] == DX_KIND_STORAGE)
        {
            auto* buf = dx_buffer_native(slot.buffer);
            if (!buf) continue;
            dx_transition_buffer(*buf, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
            auto gpu = dx_alloc_srv();
            size_t bindOffset = slot.buffer_bind.offset;
            size_t bindSize = slot.buffer_bind.size;
            if (bindSize == (size_t)-1U)
                bindSize = slot.buffer.size > bindOffset ? slot.buffer.size - bindOffset : 0;
            D3D12_UNORDERED_ACCESS_VIEW_DESC uav = {};
            uav.Format = DXGI_FORMAT_R32_TYPELESS;
            uav.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
            uav.Buffer.FirstElement = bindOffset / 4;
            uav.Buffer.NumElements = (UINT)(bindSize / 4);
            uav.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
            direct.device->CreateUnorderedAccessView(buf->handle.Get(), nullptr, &uav, dx_srv_cpu(gpu));
            if (native->cshader.BytecodeLength) direct.cmd->SetComputeRootDescriptorTable(root, gpu);
            else direct.cmd->SetGraphicsRootDescriptorTable(root, gpu);
        }
        else if (group->layout->kinds[i] == DX_KIND_SAMPLER)
        {
            auto* samp = dx_sampler_native(slot.sampler);
            if (!samp) continue;
            auto gpu = dx_alloc_sampler();
            direct.device->CreateSampler(&samp->desc, dx_sampler_cpu(gpu));
            if (native->cshader.BytecodeLength) direct.cmd->SetComputeRootDescriptorTable(root, gpu);
            else direct.cmd->SetGraphicsRootDescriptorTable(root, gpu);
        }
        else if (group->layout->kinds[i] == DX_KIND_SRV)
        {
            auto* view = dx_texture_view_native(slot.texture);
            if (!view || !view->texture || !view->texture->handle) continue;
            auto* tex = view->texture;
            dx_transition_image(*tex, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
            auto gpu = dx_alloc_srv();
            direct.device->CreateShaderResourceView(tex->handle.Get(), &view->srv, dx_srv_cpu(gpu));
            if (native->cshader.BytecodeLength) direct.cmd->SetComputeRootDescriptorTable(root, gpu);
            else direct.cmd->SetGraphicsRootDescriptorTable(root, gpu);
        }
        else if (group->layout->kinds[i] == DX_KIND_UAV)
        {
            auto* view = dx_texture_view_native(slot.texture_storage);
            if (!view || !view->texture || !view->texture->handle) continue;
            auto* tex = view->texture;
            dx_transition_image(*tex, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
            auto gpu = dx_alloc_srv();
            D3D12_UNORDERED_ACCESS_VIEW_DESC uav = {};
            uav.Format = dx_srv_format(tex->format);
            uav.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
            uav.Texture2D.MipSlice = slot.texture_storage_bind.base_level;
            direct.device->CreateUnorderedAccessView(tex->handle.Get(), nullptr, &uav, dx_srv_cpu(gpu));
            if (native->cshader.BytecodeLength) direct.cmd->SetComputeRootDescriptorTable(root, gpu);
            else direct.cmd->SetGraphicsRootDescriptorTable(root, gpu);
        }
    }
    }
    D3D12_GPU_DESCRIPTOR_HANDLE bindlessStart = direct.srvHeap->GetGPUDescriptorHandleForHeapStart();
    if (native->cshader.BytecodeLength)
    {
        direct.cmd->SetComputeRootDescriptorTable(native->bindlessTextureRoot, bindlessStart);
        direct.cmd->SetComputeRootDescriptorTable(native->bindlessBufferRoot, bindlessStart);
    }
    else
    {
        direct.cmd->SetGraphicsRootDescriptorTable(native->bindlessTextureRoot, bindlessStart);
        direct.cmd->SetGraphicsRootDescriptorTable(native->bindlessBufferRoot, bindlessStart);
    }
    if (direct.pushCount)
    {
        if (native->cshader.BytecodeLength)
            direct.cmd->SetComputeRoot32BitConstants(0, direct.pushCount, direct.pushData, 0);
        else
            direct.cmd->SetGraphicsRoot32BitConstants(0, direct.pushCount, direct.pushData, 0);
    }
}

void dx_load_library(ID3D12Device* device, ID3D12CommandQueue* queue)
{
    direct.device = device;
    direct.queue = queue;
    if (!direct.device)
    {
        fprintf(stderr, "DirectX: device is null");
        abort();
    }
    if (!direct.queue)
    {
        fprintf(stderr, "DirectX: queue is null");
        abort();
    }

    if (FAILED(direct.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&direct.allocator))) ||
        FAILED(direct.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, direct.allocator.Get(), nullptr, IID_PPV_ARGS(&direct.cmd))))
    {
        fprintf(stderr, "DirectX: failed to create command list");
        abort();
    }
    direct.cmd.As(&direct.cmdMesh);

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    heapDesc.NumDescriptors = 64;
    direct.device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&direct.rtvHeap));
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    direct.device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&direct.dsvHeap));
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.NumDescriptors = DX_BINDLESS_TEXTURE_CAPACITY + DX_BINDLESS_BUFFER_CAPACITY;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    direct.device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&direct.srvHeap));
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.NumDescriptors = DX_DYNAMIC_SAMPLER_COUNT;
    direct.device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&direct.samplerHeap));

    direct.rtvSize = direct.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    direct.dsvSize = direct.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
    direct.srvSize = direct.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    direct.samplerSize = direct.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    direct.srvCursor = 1;
    direct.samplerCursor = 0;
    direct.bindlessTextureCursor = DX_DYNAMIC_SRV_COUNT;
    direct.bindlessBufferCursor = 1;

    direct.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&direct.fence));
    direct.fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    rt_unload_library = dx_unload_library;
    rt_get_limits = dx_get_limits;
    rt_get_backend = dx_get_backend;
    rt_create_buffer = dx_create_buffer;
    rt_destroy_buffer = dx_destroy_buffer;
    rt_map_buffer = dx_map_buffer;
    rt_unmap_buffer = dx_unmap_buffer;
    rt_create_texture = dx_create_texture;
    rt_destroy_texture = dx_destroy_texture;
    rt_create_texture_view = dx_create_texture_view;
    rt_destroy_texture_view = dx_destroy_texture_view;
    rt_create_sampler = dx_create_sampler;
    rt_destroy_sampler = dx_destroy_sampler;
    rt_create_layout = dx_create_layout;
    rt_destroy_layout = dx_destroy_layout;
    rt_create_binding = dx_create_binding;
    rt_destroy_binding = dx_destroy_binding;
    rt_bind_binding = dx_bind_binding;
    rt_create_module_compute = dx_create_module_compute;
    rt_create_module_render = dx_create_module_render;
    rt_destroy_module_render = dx_destroy_module_render;
    rt_destroy_module_compute = dx_destroy_module_compute;
    rt_begin_compute = dx_begin_compute;
    rt_end_compute = dx_end_compute;
    rt_bind_module_compute = dx_bind_module_compute;
    rt_dispatch_compute = dx_dispatch_compute;
    rt_dispatch_compute_indirect = dx_dispatch_compute_indirect;
    rt_dispatch_compute_indirect_multi = dx_dispatch_compute_indirect_multi;
    rt_begin_render = dx_begin_render;
    rt_end_render = dx_end_render;
    rt_bind_module_render = dx_bind_module_render;
    rt_set_viewport = dx_set_viewport;
    rt_set_scissor = dx_set_scissor;
    rt_set_blend_constant = dx_set_blend_constant;
    rt_set_stencil_reference = dx_set_stencil_reference;
    rt_draw_mesh_task = dx_draw_mesh_task;
    rt_draw_mesh_task_indirect = dx_draw_mesh_task_indirect;
    rt_push_constant = dx_push_constant;
    rt_push_const_int = dx_push_const_int;
    rt_push_const_uint = dx_push_const_uint;
    rt_push_const_float = dx_push_const_float;
    rt_push_const_vec2 = dx_push_const_vec2;
    rt_push_const_vec3 = dx_push_const_vec3;
    rt_push_const_vec4 = dx_push_const_vec4;
    rt_push_const_mat3 = dx_push_const_mat3;
    rt_push_const_mat4 = dx_push_const_mat4;
    rt_begin_transfer = dx_begin_transfer;
    rt_end_transfer = dx_end_transfer;
    rt_copy_buffer = dx_copy_buffer;
    rt_copy_buffer_data = dx_copy_buffer_data;
    rt_copy_buffer_texture = dx_copy_buffer_texture;
    rt_copy_texture = dx_copy_texture;
    rt_copy_texture_data = dx_copy_texture_data;
    rt_copy_texture_buffer = dx_copy_texture_buffer;
    rt_create_mesh = dx_create_mesh;
    rt_destroy_mesh = dx_destroy_mesh;
    rt_draw_mesh = dx_draw_mesh;
    rt_draw_array = dx_draw_array;
    rt_draw_index = dx_draw_index;
    rt_draw_array_indirect = dx_draw_array_indirect;
    rt_draw_index_indirect = dx_draw_index_indirect;
    rt_draw_mesh_multi = dx_draw_mesh_multi;
    rt_draw_meshlet = dx_draw_meshlet;
    rt_submit = dx_submit;

    rt_limits_t limits = {};
    limits.max_bindless_handle_size = (uint32_t)sizeof(uint32_t);
    limits.max_texture_dimension_1d = D3D12_REQ_TEXTURE1D_U_DIMENSION;
    limits.max_texture_dimension_2d = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    limits.max_texture_dimension_3d = D3D12_REQ_TEXTURE3D_U_V_OR_W_DIMENSION;
    limits.max_texture_array_layers = D3D12_REQ_TEXTURE2D_ARRAY_AXIS_DIMENSION;
    limits.max_buffer_size = 1ull << 31;
    limits.max_storage_buffer_binding_size = limits.max_buffer_size;
    limits.max_uniform_buffer_binding_size = (uint64_t)D3D12_REQ_CONSTANT_BUFFER_ELEMENT_COUNT * 16;
    limits.min_uniform_buffer_offset_alignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;
    limits.min_storage_buffer_offset_alignment = D3D12_RAW_UAV_SRV_BYTE_ALIGNMENT;
    limits.max_vertex_buffers = D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT;
    limits.max_vertex_attributes = D3D12_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT;
    limits.max_vertex_buffer_array_stride = D3D12_REQ_MULTI_ELEMENT_STRUCTURE_SIZE_IN_BYTES;
    limits.max_color_attachments = D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT;
    limits.max_color_attachment_bytes_per_sample = D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT * 16;
    limits.max_compute_workgroup_storage_size = 32768;
    limits.max_compute_invocations_per_workgroup = D3D12_CS_THREAD_GROUP_MAX_THREADS_PER_GROUP;
    limits.max_compute_workgroup_size_x = D3D12_CS_THREAD_GROUP_MAX_X;
    limits.max_compute_workgroup_size_y = D3D12_CS_THREAD_GROUP_MAX_Y;
    limits.max_compute_workgroup_size_z = D3D12_CS_THREAD_GROUP_MAX_Z;
    limits.max_compute_workgroups_per_dimension = D3D12_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION;
    limits.max_bindless_textures = DX_BINDLESS_TEXTURE_CAPACITY - DX_DYNAMIC_SRV_COUNT;
    limits.max_push_constant_size = (uint32_t)sizeof(direct.pushData);
    limits.max_texture_samples = 1;
    limits.max_uniform_buffers_per_shader_stage = 14;
    limits.max_sampled_textures_per_shader_stage = 128;
    limits.max_storage_buffers_per_shader_stage = 64;
    limits.max_storage_textures_per_shader_stage = 64;
    limits.max_samplers_per_shader_stage = 16;
    if (direct.device)
    {
        D3D12_FEATURE_DATA_D3D12_OPTIONS options = {};
        if (SUCCEEDED(direct.device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options))))
        {
            if (options.ResourceBindingTier >= D3D12_RESOURCE_BINDING_TIER_2)
            {
                limits.max_uniform_buffers_per_shader_stage = 1000000;
                limits.max_sampled_textures_per_shader_stage = 1000000;
                limits.max_samplers_per_shader_stage = 2048;
            }
            if (options.ResourceBindingTier >= D3D12_RESOURCE_BINDING_TIER_3)
            {
                limits.max_storage_buffers_per_shader_stage = 1000000;
                limits.max_storage_textures_per_shader_stage = 1000000;
            }
        }
        for (uint32_t samples = 16; samples > 1; samples >>= 1)
        {
            D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS quality = {};
            quality.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            quality.SampleCount = samples;
            if (SUCCEEDED(direct.device->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &quality, sizeof(quality))) && quality.NumQualityLevels > 0)
            {
                limits.max_texture_samples = samples;
                break;
            }
        }
    }
    direct.limits = limits;
}

void dx_unload_library()
{
    direct.limits = {};
    if (!direct.device) return;
    if (direct.cmd) direct.cmd->Close();
    dx_wait_gpu();
    if (direct.fenceEvent)
    {
        CloseHandle(direct.fenceEvent);
        direct.fenceEvent = nullptr;
    }
    for (auto& staging : direct.pendingStaging)
        staging.buffer.Reset();
    dx_flush_staging();
    for (auto& chunk : direct.uploadChunks)
    {
        if (chunk.mapped && chunk.buffer)
            chunk.buffer->Unmap(0, nullptr);
        chunk.mapped = nullptr;
        chunk.buffer.Reset();
    }
    direct.uploadChunks.clear();
    for (auto& item : direct.modules)
    {
        item.second.pipeline.Reset();
        item.second.rootSignature.Reset();
    }
    direct.modules.clear();
    direct.bindings.clear();
    direct.currentBindingGroup = nullptr;
    for (auto& item : direct.layouts)
        item.second.rootSignature.Reset();
    direct.layouts.clear();
    for (auto& item : direct.buffers)
    {
        if (item.second.mapped && item.second.handle)
            item.second.handle->Unmap(0, nullptr);
        item.second.mapped = nullptr;
        item.second.handle.Reset();
    }
    direct.buffers.clear();
    direct.textureViews.clear();
    direct.bindlessTextureFree.clear();
    direct.bindlessTextureCursor = 0;
    direct.bindlessBufferFree.clear();
    direct.bindlessBufferCursor = 1;
    for (auto& item : direct.textures)
        item.second.handle.Reset();
    direct.textures.clear();
    direct.samplers.clear();
    direct.meshes.clear();
    direct.computePasses.clear();
    direct.transferPasses.clear();
    direct.cmdMesh.Reset();
    direct.cmd.Reset();
    direct.allocator.Reset();
    direct.rtvHeap.Reset();
    direct.dsvHeap.Reset();
    direct.srvHeap.Reset();
    direct.samplerHeap.Reset();
    direct.drawSignature.Reset();
    direct.drawIndexedSignature.Reset();
    direct.dispatchSignature.Reset();
    direct.meshSignature.Reset();
    direct.meshStride = 0;
    direct.fence.Reset();
    direct.queue.Reset();
    direct.device.Reset();
    direct.bufferID = direct.textureID = direct.textureViewID = direct.samplerID = 0;
    direct.layoutID = direct.bindingID = direct.moduleID = 0;
    direct.meshID = direct.passID = 0;
    direct.currentPassType = RT_MODULE_NONE;
    direct.currentPipeline = nullptr;

    if (rt_unload_library == dx_unload_library) rt_unload_library = nullptr;
    if (rt_get_limits == dx_get_limits) rt_get_limits = nullptr;
    if (rt_get_backend == dx_get_backend) rt_get_backend = nullptr;
    if (rt_create_buffer == dx_create_buffer) rt_create_buffer = nullptr;
    if (rt_destroy_buffer == dx_destroy_buffer) rt_destroy_buffer = nullptr;
    if (rt_map_buffer == dx_map_buffer) rt_map_buffer = nullptr;
    if (rt_unmap_buffer == dx_unmap_buffer) rt_unmap_buffer = nullptr;
    if (rt_create_texture == dx_create_texture) rt_create_texture = nullptr;
    if (rt_destroy_texture == dx_destroy_texture) rt_destroy_texture = nullptr;
    if (rt_create_texture_view == dx_create_texture_view) rt_create_texture_view = nullptr;
    if (rt_destroy_texture_view == dx_destroy_texture_view) rt_destroy_texture_view = nullptr;
    if (rt_create_sampler == dx_create_sampler) rt_create_sampler = nullptr;
    if (rt_destroy_sampler == dx_destroy_sampler) rt_destroy_sampler = nullptr;
    if (rt_create_layout == dx_create_layout) rt_create_layout = nullptr;
    if (rt_destroy_layout == dx_destroy_layout) rt_destroy_layout = nullptr;
    if (rt_create_binding == dx_create_binding) rt_create_binding = nullptr;
    if (rt_destroy_binding == dx_destroy_binding) rt_destroy_binding = nullptr;
    if (rt_bind_binding == dx_bind_binding) rt_bind_binding = nullptr;
    if (rt_create_module_compute == dx_create_module_compute) rt_create_module_compute = nullptr;
    if (rt_create_module_render == dx_create_module_render) rt_create_module_render = nullptr;
    if (rt_destroy_module_render == dx_destroy_module_render) rt_destroy_module_render = nullptr;
    if (rt_destroy_module_compute == dx_destroy_module_compute) rt_destroy_module_compute = nullptr;
    if (rt_begin_compute == dx_begin_compute) rt_begin_compute = nullptr;
    if (rt_end_compute == dx_end_compute) rt_end_compute = nullptr;
    if (rt_bind_module_compute == dx_bind_module_compute) rt_bind_module_compute = nullptr;
    if (rt_dispatch_compute == dx_dispatch_compute) rt_dispatch_compute = nullptr;
    if (rt_dispatch_compute_indirect == dx_dispatch_compute_indirect) rt_dispatch_compute_indirect = nullptr;
    if (rt_dispatch_compute_indirect_multi == dx_dispatch_compute_indirect_multi) rt_dispatch_compute_indirect_multi = nullptr;
    if (rt_begin_render == dx_begin_render) rt_begin_render = nullptr;
    if (rt_end_render == dx_end_render) rt_end_render = nullptr;
    if (rt_bind_module_render == dx_bind_module_render) rt_bind_module_render = nullptr;
    if (rt_set_viewport == dx_set_viewport) rt_set_viewport = nullptr;
    if (rt_set_scissor == dx_set_scissor) rt_set_scissor = nullptr;
    if (rt_set_blend_constant == dx_set_blend_constant) rt_set_blend_constant = nullptr;
    if (rt_set_stencil_reference == dx_set_stencil_reference) rt_set_stencil_reference = nullptr;
    if (rt_draw_mesh_task == dx_draw_mesh_task) rt_draw_mesh_task = nullptr;
    if (rt_draw_mesh_task_indirect == dx_draw_mesh_task_indirect) rt_draw_mesh_task_indirect = nullptr;
    if (rt_push_constant == dx_push_constant) rt_push_constant = nullptr;
    if (rt_push_const_int == dx_push_const_int) rt_push_const_int = nullptr;
    if (rt_push_const_uint == dx_push_const_uint) rt_push_const_uint = nullptr;
    if (rt_push_const_float == dx_push_const_float) rt_push_const_float = nullptr;
    if (rt_push_const_vec2 == dx_push_const_vec2) rt_push_const_vec2 = nullptr;
    if (rt_push_const_vec3 == dx_push_const_vec3) rt_push_const_vec3 = nullptr;
    if (rt_push_const_vec4 == dx_push_const_vec4) rt_push_const_vec4 = nullptr;
    if (rt_push_const_mat3 == dx_push_const_mat3) rt_push_const_mat3 = nullptr;
    if (rt_push_const_mat4 == dx_push_const_mat4) rt_push_const_mat4 = nullptr;
    if (rt_begin_transfer == dx_begin_transfer) rt_begin_transfer = nullptr;
    if (rt_end_transfer == dx_end_transfer) rt_end_transfer = nullptr;
    if (rt_copy_buffer == dx_copy_buffer) rt_copy_buffer = nullptr;
    if (rt_copy_buffer_data == dx_copy_buffer_data) rt_copy_buffer_data = nullptr;
    if (rt_copy_buffer_texture == dx_copy_buffer_texture) rt_copy_buffer_texture = nullptr;
    if (rt_copy_texture == dx_copy_texture) rt_copy_texture = nullptr;
    if (rt_copy_texture_data == dx_copy_texture_data) rt_copy_texture_data = nullptr;
    if (rt_copy_texture_buffer == dx_copy_texture_buffer) rt_copy_texture_buffer = nullptr;
    if (rt_create_mesh == dx_create_mesh) rt_create_mesh = nullptr;
    if (rt_destroy_mesh == dx_destroy_mesh) rt_destroy_mesh = nullptr;
    if (rt_draw_mesh == dx_draw_mesh) rt_draw_mesh = nullptr;
    if (rt_draw_array == dx_draw_array) rt_draw_array = nullptr;
    if (rt_draw_index == dx_draw_index) rt_draw_index = nullptr;
    if (rt_draw_array_indirect == dx_draw_array_indirect) rt_draw_array_indirect = nullptr;
    if (rt_draw_index_indirect == dx_draw_index_indirect) rt_draw_index_indirect = nullptr;
    if (rt_draw_mesh_multi == dx_draw_mesh_multi) rt_draw_mesh_multi = nullptr;
    if (rt_draw_meshlet == dx_draw_meshlet) rt_draw_meshlet = nullptr;
    if (rt_submit == dx_submit) rt_submit = nullptr;
}

rt_limits_t dx_get_limits()
{
    return direct.limits;
}

rt_backend_t dx_get_backend()
{
    return RT_DIRECTX;
}

rt_buffer_t dx_create_buffer(rt_buffer_info_t const& info)
{
    if (info.usages == 0)
    {
        fprintf(stderr, "Buffer usage must not be 0");
        abort();
    }
    rt_buffer_t result = {};
    if (!direct.device || info.size == 0) return result;

    uint32_t handle = direct.bufferID + 1;
    auto& native = direct.buffers[handle];
    bool storage = (info.usages & RT_BUFFER_USAGE_STORAGE) != 0;
    bool hostVisible = !storage && ((info.usages & (RT_BUFFER_USAGE_MAP_READ | RT_BUFFER_USAGE_MAP_WRITE)) || info.data);
    native.heap = hostVisible ? D3D12_HEAP_TYPE_UPLOAD : D3D12_HEAP_TYPE_DEFAULT;

    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = native.heap;
    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = (info.size + 255) & ~255ull;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (info.usages & RT_BUFFER_USAGE_STORAGE)
        desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    D3D12_RESOURCE_STATES init = (native.heap == D3D12_HEAP_TYPE_UPLOAD) ?
        D3D12_RESOURCE_STATE_GENERIC_READ : D3D12_RESOURCE_STATE_COMMON;
    HRESULT createResult = direct.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, init, nullptr, IID_PPV_ARGS(&native.handle));
    if (FAILED(createResult))
    {
        fprintf(stderr, "DirectX: create buffer failed hr=0x%08X size=%zu usages=%u flags=%u\n", (unsigned)createResult, info.size, info.usages, (unsigned)desc.Flags);
        dx_dump_debug_messages();
        direct.buffers.erase(handle);
        return {};
    }
    native.state = init;

    if (info.data)
    {
        if (native.heap == D3D12_HEAP_TYPE_UPLOAD)
        {
            void* mapped = nullptr;
            D3D12_RANGE range = {0, 0};
            native.handle->Map(0, &range, &mapped);
            std::memcpy(mapped, info.data, info.size);
            native.handle->Unmap(0, nullptr);
        }
        else
        {
            dx_upload_slice_t slice = {};
            if (dx_upload_alloc(info.size, slice))
            {
                std::memcpy(slice.mapped, info.data, info.size);
                dx_transition_buffer(native, D3D12_RESOURCE_STATE_COPY_DEST);
                direct.cmd->CopyBufferRegion(native.handle.Get(), 0, slice.buffer, slice.offset, info.size);
            }
        }
    }

    direct.bufferID = handle;
    result.handle = handle;
    result.size = info.size;
    result.usages = info.usages;
    result.native = &native;
    if (info.usages & RT_BUFFER_USAGE_BINDLESS)
    {
        uint32_t index = dx_alloc_bindless_buffer();
        if (index)
        {
            D3D12_SHADER_RESOURCE_VIEW_DESC srv = {};
            srv.Format = DXGI_FORMAT_R32_TYPELESS;
            srv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
            srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            srv.Buffer.FirstElement = 0;
            srv.Buffer.NumElements = (UINT)(desc.Width / 4);
            srv.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
            direct.device->CreateShaderResourceView(native.handle.Get(), &srv, dx_srv_cpu_index(DX_BINDLESS_TEXTURE_CAPACITY + index));
            if (native.heap != D3D12_HEAP_TYPE_UPLOAD)
            {
                dx_transition_buffer(native, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
            }
            native.bindlessBuffer = index;
            result.bindless = index;
        }
    }
    return result;
}

void dx_destroy_buffer(rt_buffer_t& buffer)
{
    if (auto* native = dx_buffer_native(buffer))
    {
        if (native->mapped && native->handle)
            native->handle->Unmap(0, nullptr);
        dx_release_bindless_buffer(*native);
        direct.buffers.erase(buffer.handle);
    }
    buffer = {};
}


void* dx_map_buffer(rt_buffer_t& buffer, rt_access_t mode, size_t offset, size_t size)
{
    auto* native = dx_buffer_native(buffer);
    if (!native || !native->handle) return nullptr;
    if (offset > buffer.size) return nullptr;
    if (size == 0) size = buffer.size - offset;
    if (size == 0 || offset + size > buffer.size) return nullptr;
    if (native->mapped)
        dx_unmap_buffer(buffer);
    if (native->heap != D3D12_HEAP_TYPE_UPLOAD && native->heap != D3D12_HEAP_TYPE_READBACK)
    {
        if (mode == RT_READ_ONLY)
        {
            D3D12_HEAP_PROPERTIES heap = {};
            heap.Type = D3D12_HEAP_TYPE_READBACK;
            D3D12_RESOURCE_DESC desc = {};
            desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.Width = size;
            desc.Height = 1;
            desc.DepthOrArraySize = 1;
            desc.MipLevels = 1;
            desc.SampleDesc.Count = 1;
            desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            ComPtr<ID3D12Resource> staging;
            if (FAILED(direct.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&staging))))
                return nullptr;
            dx_transition_buffer(*native, D3D12_RESOURCE_STATE_COPY_SOURCE);
            direct.cmd->CopyBufferRegion(staging.Get(), 0, native->handle.Get(), (UINT64)offset, size);
            dx_submit();
            void* ptr = nullptr;
            D3D12_RANGE range = {0, size};
            if (FAILED(staging->Map(0, &range, &ptr)))
                return nullptr;
            native->mappedStaging = staging;
            native->mappedReadback = true;
            native->mapped = ptr;
            native->mappedOffset = offset;
            native->mappedSize = size;
            return ptr;
        }
        if (mode == RT_WRITE_ONLY || mode == RT_READ_WRITE)
        {
            D3D12_HEAP_PROPERTIES heap = {};
            heap.Type = D3D12_HEAP_TYPE_UPLOAD;
            D3D12_RESOURCE_DESC desc = {};
            desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.Width = size;
            desc.Height = 1;
            desc.DepthOrArraySize = 1;
            desc.MipLevels = 1;
            desc.SampleDesc.Count = 1;
            desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            ComPtr<ID3D12Resource> staging;
            if (FAILED(direct.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&staging))))
                return nullptr;
            void* ptr = nullptr;
            D3D12_RANGE range = {0, 0};
            if (FAILED(staging->Map(0, &range, &ptr)))
                return nullptr;
            native->mappedStaging = staging;
            native->mappedReadback = false;
            native->mapped = ptr;
            native->mappedOffset = offset;
            native->mappedSize = size;
            return ptr;
        }
        return nullptr;
    }
    D3D12_RANGE range = {offset, offset + size};
    void* ptr = nullptr;
    if (FAILED(native->handle->Map(0, &range, &ptr)))
        return nullptr;
    native->mapped = (uint8_t*)ptr + offset;
    native->mappedOffset = offset;
    native->mappedSize = size;
    return native->mapped;
}

void dx_unmap_buffer(rt_buffer_t& buffer)
{
    auto* native = dx_buffer_native(buffer);
    if (!native || !native->mapped) return;
    if (native->mappedStaging)
    {
        native->mappedStaging->Unmap(0, nullptr);
        if (!native->mappedReadback)
        {
            dx_transition_buffer(*native, D3D12_RESOURCE_STATE_COPY_DEST);
            direct.cmd->CopyBufferRegion(native->handle.Get(), (UINT64)native->mappedOffset, native->mappedStaging.Get(), 0, native->mappedSize);
            dx_staging_t staging = {};
            staging.buffer = native->mappedStaging;
            direct.pendingStaging.push_back(std::move(staging));
        }
        native->mappedStaging.Reset();
    }
    else if (native->handle)
    {
        native->handle->Unmap(0, nullptr);
    }
    native->mapped = nullptr;
    native->mappedOffset = 0;
    native->mappedSize = 0;
    native->mappedReadback = false;
}

rt_texture_t dx_create_texture(rt_texture_info_t const& info)
{
    if (info.usages == 0)
    {
        fprintf(stderr, "Texture usage must not be 0");
        abort();
    }
    rt_texture_t result = {};
    if (!direct.device || info.width == 0) return result;
    if (info.target != RT_TEXTURE_1D && info.height == 0) return result;

    uint32_t handle = direct.textureID + 1;
    auto& native = direct.textures[handle];
    native.format = rt_to_dx_texture_format(info.format);
    native.rtFormat = info.format;
    native.usages = info.usages;
    native.width = info.width;
    native.height = info.target == RT_TEXTURE_1D ? 1 : info.height;
    native.depth = info.depth ? info.depth : 1;
    native.target = info.target;
    native.layers = (info.target == RT_TEXTURE_2D_ARRAY) ? native.depth : 1;
    native.samples = rt_to_dx_sample_count(info.samples);
    if (info.target == RT_TEXTURE_1D || info.target == RT_TEXTURE_3D)
        native.samples = 1;
    native.levels = 1;
    if (native.samples == 1 && info.mipmaps == 0 && rt_has_mipmap_filter(info.min_filter))
    {
        uint32_t maxDim = std::max(native.width, native.height);
        while (maxDim >>= 1) native.levels++;
    }
    else if (native.samples == 1 && info.mipmaps > 1)
        native.levels = info.mipmaps;

    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = (info.target == RT_TEXTURE_3D) ? D3D12_RESOURCE_DIMENSION_TEXTURE3D :
                     (info.target == RT_TEXTURE_1D) ? D3D12_RESOURCE_DIMENSION_TEXTURE1D :
                     D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = native.width;
    desc.Height = native.height;
    desc.DepthOrArraySize = (UINT16)((info.target == RT_TEXTURE_3D) ? native.depth : native.layers);
    desc.MipLevels = (UINT16)native.levels;
    desc.Format = dx_typeless(native.format);
    desc.SampleDesc.Count = native.samples;
    desc.Flags = D3D12_RESOURCE_FLAG_NONE;
    if (dx_is_depth(native.format))
    {
        if (info.usages & RT_TEXTURE_USAGE_RENDER_ATTACHMENT)
            desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    }
    else
    {
        if (info.usages & RT_TEXTURE_USAGE_STORAGE_BINDING)
            desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        if (info.usages & RT_TEXTURE_USAGE_RENDER_ATTACHMENT)
            desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    }
    D3D12_CLEAR_VALUE clear = {};
    clear.Format = native.format;
    if (dx_is_depth(native.format))
        clear.DepthStencil.Depth = 1.0f;
    D3D12_CLEAR_VALUE* pClear = (desc.Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) ? &clear : nullptr;
    D3D12_RESOURCE_STATES init = D3D12_RESOURCE_STATE_COMMON;
    HRESULT texResult = direct.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, init, pClear, IID_PPV_ARGS(&native.handle));
    if (FAILED(texResult))
    {
        fprintf(stderr, "DirectX: create texture failed hr=0x%08X %ux%u format=%d usages=%u flags=%u\n", (unsigned)texResult, native.width, native.height, (int)native.format, info.usages, (unsigned)desc.Flags);
        dx_dump_debug_messages();
        direct.textures.erase(handle);
        return {};
    }
    native.state = init;

    if (info.data && native.samples == 1)
    {
        size_t bytes = (size_t)native.width * native.height * ((info.target == RT_TEXTURE_3D) ? native.depth : 1) * dx_format_bytes(native.format);
        dx_upload_slice_t slice = {};
        if (dx_upload_alloc(bytes, slice))
        {
            std::memcpy(slice.mapped, info.data, bytes);
            dx_transition_image(native, D3D12_RESOURCE_STATE_COPY_DEST);
            D3D12_TEXTURE_COPY_LOCATION dst = {};
            dst.pResource = native.handle.Get();
            dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            D3D12_TEXTURE_COPY_LOCATION src = {};
            src.pResource = slice.buffer;
            src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            src.PlacedFootprint.Offset = slice.offset;
            src.PlacedFootprint.Footprint.Format = native.format;
            src.PlacedFootprint.Footprint.Width = native.width;
            src.PlacedFootprint.Footprint.Height = native.height;
            src.PlacedFootprint.Footprint.Depth = (info.target == RT_TEXTURE_3D) ? native.depth : 1;
            src.PlacedFootprint.Footprint.RowPitch = native.width * dx_format_bytes(native.format);
            direct.cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        }
        D3D12_RESOURCE_STATES shaderState = (info.usages & RT_TEXTURE_USAGE_STORAGE_BINDING)
            ? D3D12_RESOURCE_STATE_UNORDERED_ACCESS
            : (D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        if (info.usages & RT_TEXTURE_USAGE_RENDER_ATTACHMENT)
            shaderState = dx_is_depth(native.format) ? D3D12_RESOURCE_STATE_DEPTH_WRITE : D3D12_RESOURCE_STATE_RENDER_TARGET;
        dx_transition_image(native, shaderState);
    }
    else
    {
        D3D12_RESOURCE_STATES initialState = D3D12_RESOURCE_STATE_COMMON;
        if (info.usages & RT_TEXTURE_USAGE_RENDER_ATTACHMENT)
            initialState = dx_is_depth(native.format) ? D3D12_RESOURCE_STATE_DEPTH_WRITE : D3D12_RESOURCE_STATE_RENDER_TARGET;
        else if (info.usages & RT_TEXTURE_USAGE_STORAGE_BINDING)
            initialState = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
        else if (info.usages & RT_TEXTURE_USAGE_TEXTURE_BINDING)
            initialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        dx_transition_image(native, initialState);
    }

    if (native.samples == 4 && (native.target == RT_TEXTURE_2D || native.target == RT_TEXTURE_2D_MULTISAMPLE))
        native.target = RT_TEXTURE_2D_MULTISAMPLE;
    direct.textureID = handle;
    result.handle = handle;
    result.width = native.width;
    result.height = native.height;
    result.depth = native.depth;
    result.target = native.target;
    result.format = native.rtFormat;
    result.samples = native.samples > 1 ? RT_TEXTURE_SAMPLE_4X : RT_TEXTURE_SAMPLE_1X;
    result.usages = native.usages;
    result.mipmaps = native.levels;
    result.min_filter = info.min_filter;
    result.mag_filter = info.mag_filter;
    result.address_u = info.address_u;
    result.address_v = info.address_v;
    result.address_w = info.address_w;
    for (int i = 0; i < 4; ++i)
        result.border[i] = info.border[i];
    result.native = &native;
    result.default_view = dx_create_texture_view(result, {
        .target = native.target,
        .format = native.rtFormat,
        .aspect = RT_TEXTURE_ASPECT_ALL,
        .usages = info.usages,
        .layer_count = native.layers,
        .level_count = native.levels,
    });
    return result;
}

void dx_destroy_texture(rt_texture_t& texture)
{
    if (auto* native = dx_texture_native(texture))
    {
        for (auto it = direct.textureViews.begin(); it != direct.textureViews.end(); )
        {
            if (it->second.texture == native)
            {
                dx_release_bindless_texture_view(it->second);
                it = direct.textureViews.erase(it);
            }
            else
                ++it;
        }
        direct.textures.erase(texture.handle);
    }
    texture = {};
}


rt_texture_view_t dx_create_texture_view(rt_texture_t& texture, rt_texture_view_info_t const& info)
{
    auto* tex = dx_texture_native(texture);
    rt_texture_format_t format = info.format != RT_TEXTURE_NONE ? info.format : (tex ? tex->rtFormat : RT_TEXTURE_NONE);
    rt_texture_usages_t usages = info.usages ? info.usages : (tex ? tex->usages : 0);
    rt_texture_view_t result{
        .target = info.target,
        .format = format,
        .aspect = info.aspect,
        .usages = usages,
        .base_layer = info.base_layer,
        .layer_count = info.layer_count,
        .base_level = info.base_level,
        .level_count = info.level_count,
    };
    if (!tex || !tex->handle) return result;
    uint32_t levelCount = info.level_count ? info.level_count : tex->levels - info.base_level;
    if (info.base_level >= tex->levels || levelCount == 0) return result;
    if (info.base_level + levelCount > tex->levels)
        levelCount = tex->levels - info.base_level;
    uint32_t baseLayer = 0;
    uint32_t layerCount = 1;
    if (info.target != RT_TEXTURE_3D)
    {
        baseLayer = info.base_layer;
        layerCount = info.layer_count ? info.layer_count : (tex->layers > baseLayer ? tex->layers - baseLayer : 0);
        if (baseLayer >= tex->layers || layerCount == 0) return result;
        if (baseLayer + layerCount > tex->layers)
            layerCount = tex->layers - baseLayer;
    }
    result.base_layer = baseLayer;
    result.layer_count = layerCount;
    result.base_level = info.base_level;
    result.level_count = levelCount;

    DXGI_FORMAT dxFormat = result.format != RT_TEXTURE_NONE ? rt_to_dx_texture_format(result.format) : tex->format;
    UINT plane = 0;
    DXGI_FORMAT srvFormat = dx_srv_format(dxFormat);
    if (info.aspect == RT_TEXTURE_ASPECT_STENCIL)
    {
        if (tex->format == DXGI_FORMAT_D24_UNORM_S8_UINT)
            srvFormat = DXGI_FORMAT_X24_TYPELESS_G8_UINT;
        else if (tex->format == DXGI_FORMAT_D32_FLOAT_S8X24_UINT)
            srvFormat = DXGI_FORMAT_X32_TYPELESS_G8X24_UINT;
        plane = 1;
    }
    else if (dx_is_depth(tex->format) || dx_is_depth(dxFormat))
        srvFormat = dx_srv_format(tex->format);

    D3D12_SHADER_RESOURCE_VIEW_DESC srv = {};
    srv.Format = srvFormat;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    if (info.target == RT_TEXTURE_3D)
    {
        srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D;
        srv.Texture3D.MostDetailedMip = info.base_level;
        srv.Texture3D.MipLevels = levelCount;
    }
    else if (info.target == RT_TEXTURE_1D)
    {
        srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1D;
        srv.Texture1D.MostDetailedMip = info.base_level;
        srv.Texture1D.MipLevels = levelCount;
    }
    else if (tex->samples > 1)
    {
        srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
    }
    else if (info.target == RT_TEXTURE_2D_ARRAY || layerCount > 1 || baseLayer != 0)
    {
        srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
        srv.Texture2DArray.MostDetailedMip = info.base_level;
        srv.Texture2DArray.MipLevels = levelCount;
        srv.Texture2DArray.FirstArraySlice = baseLayer;
        srv.Texture2DArray.ArraySize = layerCount;
        srv.Texture2DArray.PlaneSlice = plane;
    }
    else
    {
        srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srv.Texture2D.MostDetailedMip = info.base_level;
        srv.Texture2D.MipLevels = levelCount;
        srv.Texture2D.PlaneSlice = plane;
    }

    uint32_t handle = direct.textureViewID + 1;
    auto& native = direct.textureViews[handle];
    native.texture = tex;
    native.srv = srv;
    direct.textureViewID = handle;
    result.handle = handle;
    result.native = &native;
    if ((usages & RT_TEXTURE_USAGE_TEXTURE_BINDLESS) && tex->handle)
    {
        uint32_t index = dx_alloc_bindless_texture_view();
        if (index)
        {
            direct.device->CreateShaderResourceView(tex->handle.Get(), &srv, dx_srv_cpu_index(index));
            native.bindlessTexture = index;
            result.bindless = index;
        }
    }
    return result;
}

void dx_destroy_texture_view(rt_texture_view_t& view)
{
    if (auto* native = dx_texture_view_native(view))
    {
        dx_release_bindless_texture_view(*native);
        direct.textureViews.erase(view.handle);
    }
    view = {};
}

rt_sampler_t dx_create_sampler(rt_sampler_info_t const& info)
{
    rt_sampler_t result = {};
    uint32_t handle = direct.samplerID + 1;
    auto& native = direct.samplers[handle];
    native.desc.Filter = rt_to_dx_filter(info.min_filter, info.mag_filter);
    native.desc.AddressU = rt_to_dx_address(info.address_u);
    native.desc.AddressV = rt_to_dx_address(info.address_v);
    native.desc.AddressW = rt_to_dx_address(info.address_w);
    native.desc.MaxLOD = rt_has_mipmap_filter(info.min_filter) ? D3D12_FLOAT32_MAX : 0.0f;
    native.desc.MinLOD = 0.0f;
    direct.samplerID = handle;
    result.handle = handle;
    result.native = &native;
    return result;
}

void dx_destroy_sampler(rt_sampler_t& sampler)
{
    if (sampler.native)
        direct.samplers.erase(sampler.handle);
    sampler = {};
}


static dx_layout_native_t* dx_layout_native(rt_layout_t const& layout)
{
    if (!layout.native || layout.handle == 0) return nullptr;
    return (dx_layout_native_t*)layout.native;
}

static dx_binding_native_t* dx_binding_native(rt_binding_t const& binding)
{
    if (!binding.native || binding.handle == 0) return nullptr;
    return (dx_binding_native_t*)binding.native;
}

static void dx_use_layout(dx_module_native_t& native, rt_layout_t const& layout, rt_module_layout_t* dst)
{
    auto* src = dx_layout_native(layout);
    if (!src || !src->rootSignature)
    {
        fprintf(stderr, "DirectX: module requires a layout (layout=%p native=%p)\n", (void*)&layout, layout.native);
        dx_dump_debug_messages();
        abort();
    }
    native.rootSignature = src->rootSignature;
    native.descriptorCount = src->count;
    native.bindlessTextureRoot = src->bindlessTextureRoot;
    native.bindlessBufferRoot = src->bindlessBufferRoot;
    for (uint32_t i = 0; i < src->count; ++i)
    {
        native.kinds[i] = src->kinds[i];
        native.descriptorBindings[i] = src->bindings[i];
    }
    for (size_t i = 0; i < RT_MAX_BINDING_HANDLE_NUM; ++i)
    {
        dst[i].binding = layout.entry[i].binding;
        dst[i].stages = layout.entry[i].stages;
        dst[i].type = layout.entry[i].type;
    }
}

rt_layout_t dx_create_layout(rt_layout_info_t const& info)
{
    rt_layout_t result = {};
    if (!direct.device) return result;
    auto handle = direct.layoutID + 1;
    auto& native = direct.layouts[handle];
    D3D12_DESCRIPTOR_RANGE ranges[RT_MAX_BINDING_HANDLE_NUM] = {};
    D3D12_ROOT_PARAMETER params[3 + RT_MAX_BINDING_HANDLE_NUM] = {};
    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[0].Constants.ShaderRegister = 16;
    params[0].Constants.RegisterSpace = 0;
    params[0].Constants.Num32BitValues = 32;
    params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    uint32_t paramCount = 1;
    bool hasSamplerRegister0 = false;
    for (uint32_t i = 0; i < RT_MAX_BINDING_HANDLE_NUM; ++i)
    {
        result.entry[i] = info.entry[i];
        dx_binding_kind_t kind = DX_KIND_NONE;
        D3D12_DESCRIPTOR_RANGE_TYPE rangeType = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
        if (info.entry[i].type == RT_BINDING_UNIFORM_BUFFER)
        {
            kind = DX_KIND_CBV;
            rangeType = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
        }
        else if (info.entry[i].type == RT_BINDING_STORAGE_BUFFER)
        {
            kind = DX_KIND_STORAGE;
            rangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
        }
        else if (info.entry[i].type == RT_BINDING_TEXTURE)
        {
            kind = DX_KIND_SRV;
            rangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        }
        else if (info.entry[i].type == RT_BINDING_STORAGE_TEXTURE)
        {
            kind = DX_KIND_UAV;
            rangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
        }
        else if (info.entry[i].type == RT_BINDING_SAMPLER)
        {
            kind = DX_KIND_SAMPLER;
            rangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
            if (info.entry[i].binding == 0) hasSamplerRegister0 = true;
        }
        else continue;
        native.kinds[native.count] = kind;
        native.bindings[native.count] = info.entry[i].binding;
        native.entryIndex[native.count] = i;
        ranges[native.count].RangeType = rangeType;
        ranges[native.count].NumDescriptors = 1;
        ranges[native.count].BaseShaderRegister = info.entry[i].binding;
        ranges[native.count].RegisterSpace = 0;
        ranges[native.count].OffsetInDescriptorsFromTableStart = 0;
        params[paramCount].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        params[paramCount].DescriptorTable.NumDescriptorRanges = 1;
        params[paramCount].DescriptorTable.pDescriptorRanges = &ranges[native.count];
        params[paramCount].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        native.count++;
        paramCount++;
    }
    D3D12_DESCRIPTOR_RANGE bindlessTextureRange = {};
    bindlessTextureRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    bindlessTextureRange.NumDescriptors = DX_BINDLESS_TEXTURE_CAPACITY;
    bindlessTextureRange.BaseShaderRegister = 2;
    bindlessTextureRange.RegisterSpace = 1;
    params[paramCount].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[paramCount].DescriptorTable.NumDescriptorRanges = 1;
    params[paramCount].DescriptorTable.pDescriptorRanges = &bindlessTextureRange;
    params[paramCount].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    native.bindlessTextureRoot = paramCount;
    paramCount++;
    D3D12_DESCRIPTOR_RANGE bindlessBufferRange = {};
    bindlessBufferRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    bindlessBufferRange.NumDescriptors = DX_BINDLESS_BUFFER_CAPACITY;
    bindlessBufferRange.BaseShaderRegister = 2;
    bindlessBufferRange.RegisterSpace = 2;
    bindlessBufferRange.OffsetInDescriptorsFromTableStart = DX_BINDLESS_TEXTURE_CAPACITY;
    params[paramCount].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[paramCount].DescriptorTable.NumDescriptorRanges = 1;
    params[paramCount].DescriptorTable.pDescriptorRanges = &bindlessBufferRange;
    params[paramCount].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    native.bindlessBufferRoot = paramCount;
    paramCount++;
    D3D12_STATIC_SAMPLER_DESC bindlessSampler = {};
    bindlessSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    bindlessSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    bindlessSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    bindlessSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    bindlessSampler.MipLODBias = 0;
    bindlessSampler.MaxAnisotropy = 1;
    bindlessSampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    bindlessSampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    bindlessSampler.MinLOD = 0.0f;
    bindlessSampler.MaxLOD = D3D12_FLOAT32_MAX;
    bindlessSampler.ShaderRegister = 0;
    bindlessSampler.RegisterSpace = 0;
    bindlessSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    D3D12_ROOT_SIGNATURE_DESC desc = {};
    desc.NumParameters = paramCount;
    desc.pParameters = params;
    desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    if (!hasSamplerRegister0)
    {
        desc.NumStaticSamplers = 1;
        desc.pStaticSamplers = &bindlessSampler;
    }
    ComPtr<ID3DBlob> blob, error;
    HRESULT sigResult = 0;
    if (FAILED(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error)) || blob == nullptr)
    {
        fprintf(stderr, "DirectX: failed to serialize root signature\n");
        if (error) fprintf(stderr, "%.*s\n", (int)error->GetBufferSize(), (const char*)error->GetBufferPointer());
        direct.layouts.erase(handle);
        return {};
    }
    sigResult = direct.device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&native.rootSignature));
    if (FAILED(sigResult))
    {
        fprintf(stderr, "DirectX: failed to create root signature hr=0x%08X\n", (unsigned)sigResult);
        dx_dump_debug_messages();
        direct.layouts.erase(handle);
        return {};
    }
    direct.layoutID = handle;
    result.handle = handle;
    result.native = &native;
    return result;
}

void dx_destroy_layout(rt_layout_t& layout)
{
    if (auto* native = dx_layout_native(layout))
    {
        native->rootSignature.Reset();
        direct.layouts.erase(layout.handle);
    }
    layout = {};
}

rt_binding_t dx_create_binding(rt_binding_info_t const& info)
{
    auto* layout = dx_layout_native(info.layout);
    if (!layout || !layout->rootSignature)
    {
        fprintf(stderr, "Binding requires a layout");
        abort();
    }
    rt_binding_t result = {};
    auto handle = direct.bindingID + 1;
    auto& native = direct.bindings[handle];
    native.layout = layout;
    for (size_t i = 0; i < std::size(info.entry); ++i)
    {
        result.entry[i] = info.entry[i];
        native.entry[i] = info.entry[i];
    }
    direct.bindingID = handle;
    result.handle = handle;
    result.native = &native;
    return result;
}

void dx_destroy_binding(rt_binding_t& binding)
{
    if (auto* native = dx_binding_native(binding))
    {
        if (direct.currentBindingGroup == native)
            direct.currentBindingGroup = nullptr;
        direct.bindings.erase(binding.handle);
    }
    binding = {};
}

void dx_bind_binding(rt_binding_t& binding)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* native = dx_binding_native(binding);
    if (!native || !native->layout)
        return;
    for (size_t i = 0; i < RT_MAX_BINDING_HANDLE_NUM; ++i)
        native->entry[i] = binding.entry[i];
    direct.currentBindingGroup = native;
}

rt_module_compute_t dx_create_module_compute(rt_module_compute_info_t const& info)
{
    rt_module_compute_t result = {};
    if (!info.cshader.code || !info.cshader.size || !direct.device) return result;
    uint32_t handle = direct.moduleID + 1;
    auto& native = direct.modules[handle];
    native.ccode.assign((const uint8_t*)info.cshader.code, (const uint8_t*)info.cshader.code + info.cshader.size);
    native.cshader.pShaderBytecode = native.ccode.data();
    native.cshader.BytecodeLength = native.ccode.size();
    dx_use_layout(native, info.layout, result.layout);
    D3D12_COMPUTE_PIPELINE_STATE_DESC pso = {};
    pso.pRootSignature = native.rootSignature.Get();
    pso.CS = native.cshader;
    HRESULT createResult = direct.device->CreateComputePipelineState(&pso, IID_PPV_ARGS(&native.pipeline));
    if (FAILED(createResult))
    {
        fprintf(stderr, "DirectX: compute pipeline creation failed hr=0x%08X (cs=%p/%u)\n",
            (unsigned)createResult, info.cshader.code, info.cshader.size);
        dx_dump_debug_messages();
        result.native = &native;
        dx_destroy_module_native(handle, result.native);
        return {};
    }
    direct.moduleID = handle;
    result.handle = handle;
    result.native = &native;
    return result;
}

struct dx_mesh_pso_stream_t
{
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE rootType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE;
    ID3D12RootSignature* root = nullptr;
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE asType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS;
    D3D12_SHADER_BYTECODE as = {};
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE msType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS;
    D3D12_SHADER_BYTECODE ms = {};
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE psType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS;
    D3D12_SHADER_BYTECODE ps = {};
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE blendType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND;
    D3D12_BLEND_DESC blend = {};
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE sampleMaskType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_MASK;
    UINT sampleMask = UINT_MAX;
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE rasterizerType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER;
    D3D12_RASTERIZER_DESC rasterizer = {};
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE depthStencilType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL;
    D3D12_DEPTH_STENCIL_DESC depthStencil = {};
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE topologyType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY;
    D3D12_PRIMITIVE_TOPOLOGY_TYPE topology = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE rtvType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS;
    D3D12_RT_FORMAT_ARRAY rtv = {};
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE dsvType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL_FORMAT;
    DXGI_FORMAT dsv = DXGI_FORMAT_UNKNOWN;
    alignas(void*) D3D12_PIPELINE_STATE_SUBOBJECT_TYPE sampleDescType = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC;
    DXGI_SAMPLE_DESC sampleDesc = {1, 0};
};

static HRESULT dx_create_graphics_pipeline(dx_module_native_t& native, D3D12_GRAPHICS_PIPELINE_STATE_DESC const& pso, ComPtr<ID3D12PipelineState>& pipeline)
{
    if (pso.VS.pShaderBytecode)
        return direct.device->CreateGraphicsPipelineState(&pso, IID_PPV_ARGS(&pipeline));
    // 网格着色器管线需要通过 pipeline state stream 创建
    dx_mesh_pso_stream_t stream;
    stream.root = pso.pRootSignature;
    stream.as = native.tshader;
    stream.ms = native.mshader;
    stream.ps = native.fshader;
    stream.blend = pso.BlendState;
    stream.sampleMask = pso.SampleMask;
    stream.rasterizer = pso.RasterizerState;
    stream.depthStencil = pso.DepthStencilState;
    stream.topology = pso.PrimitiveTopologyType;
    stream.rtv.NumRenderTargets = pso.NumRenderTargets;
    for (uint32_t i = 0; i < RT_MAX_COLOR_TEXTURE_NUM; ++i)
        stream.rtv.RTFormats[i] = pso.RTVFormats[i];
    stream.dsv = pso.DSVFormat;
    stream.sampleDesc = pso.SampleDesc;
    D3D12_PIPELINE_STATE_STREAM_DESC streamDesc = {};
    streamDesc.SizeInBytes = sizeof(stream);
    streamDesc.pPipelineStateSubobjectStream = &stream;
    ComPtr<ID3D12Device2> device2;
    if (SUCCEEDED(direct.device.As(&device2)))
        return device2->CreatePipelineState(&streamDesc, IID_PPV_ARGS(&pipeline));
    fprintf(stderr, "Mesh shader pipeline requires ID3D12Device2");
    return E_FAIL;
}

static ID3D12PipelineState* dx_module_pipeline_for_depth(dx_module_native_t& native, DXGI_FORMAT depthFormat)
{
    if (!native.hasPsoDesc || depthFormat == native.psoDepthFormat)
        return native.pipeline.Get();
    uint32_t key = (uint32_t)depthFormat;
    auto it = native.depthPipelines.find(key);
    if (it != native.depthPipelines.end())
        return it->second.Get();
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pso = native.psoDesc;
    pso.DSVFormat = depthFormat;
    if (depthFormat == DXGI_FORMAT_UNKNOWN)
    {
        pso.DepthStencilState.DepthEnable = FALSE;
        pso.DepthStencilState.StencilEnable = FALSE;
    }
    else if (depthFormat == DXGI_FORMAT_D32_FLOAT || depthFormat == DXGI_FORMAT_D16_UNORM)
    {
        pso.DepthStencilState.StencilEnable = FALSE;
    }
    ComPtr<ID3D12PipelineState> variant;
    HRESULT hr = dx_create_graphics_pipeline(native, pso, variant);
    if (FAILED(hr))
    {
        fprintf(stderr, "DirectX: graphics pipeline depth variant failed hr=0x%08X dsv=%d\n", (unsigned)hr, (int)depthFormat);
        dx_dump_debug_messages();
        return nullptr;
    }
    auto& stored = native.depthPipelines[key];
    stored = variant;
    return stored.Get();
}

rt_module_render_t dx_create_module_render(rt_module_render_info_t const& info)
{
    rt_module_render_t result = {};
    if (!direct.device) return result;
    uint32_t handle = direct.moduleID + 1;
    auto& native = direct.modules[handle];
    if (info.vshader.code && info.vshader.size)
    {
        native.vcode.assign((const uint8_t*)info.vshader.code, (const uint8_t*)info.vshader.code + info.vshader.size);
        native.vshader.pShaderBytecode = native.vcode.data();
        native.vshader.BytecodeLength = native.vcode.size();
    }
    else if (info.mshader.code && info.mshader.size)
    {
        if (info.tshader.code && info.tshader.size)
        {
            native.tcode.assign((const uint8_t*)info.tshader.code, (const uint8_t*)info.tshader.code + info.tshader.size);
            native.tshader.pShaderBytecode = native.tcode.data();
            native.tshader.BytecodeLength = native.tcode.size();
        }
        native.mcode.assign((const uint8_t*)info.mshader.code, (const uint8_t*)info.mshader.code + info.mshader.size);
        native.mshader.pShaderBytecode = native.mcode.data();
        native.mshader.BytecodeLength = native.mcode.size();
    }
    else
    {
        direct.modules.erase(handle);
        fprintf(stderr, "Render module requires a vertex shader or a mesh shader (vs=%p/%u ms=%p/%u ts=%p/%u fs=%p/%u)\n",
            info.vshader.code, info.vshader.size, info.mshader.code, info.mshader.size,
            info.tshader.code, info.tshader.size, info.fshader.code, info.fshader.size);
        if (info.vshader.code && info.vshader.size >= 4)
            fprintf(stderr, "  vs bytes: %02X %02X %02X %02X\n", (unsigned char)info.vshader.code[0], (unsigned char)info.vshader.code[1], (unsigned char)info.vshader.code[2], (unsigned char)info.vshader.code[3]);
        if (info.fshader.code && info.fshader.size >= 4)
            fprintf(stderr, "  fs bytes: %02X %02X %02X %02X\n", (unsigned char)info.fshader.code[0], (unsigned char)info.fshader.code[1], (unsigned char)info.fshader.code[2], (unsigned char)info.fshader.code[3]);
        abort();
    }
    if (info.fshader.code && info.fshader.size)
    {
        native.fcode.assign((const uint8_t*)info.fshader.code, (const uint8_t*)info.fshader.code + info.fshader.size);
        native.fshader.pShaderBytecode = native.fcode.data();
        native.fshader.BytecodeLength = native.fcode.size();
    }
    dx_use_layout(native, info.layout, result.layout);
    native.inputElements.clear();
    for (uint32_t i = 0; i < RT_MAX_VERTEX_BUFFER_NUM; ++i)
    {
        for (auto& attrib : info.vertex[i].attrib)
        {
            if (attrib.format == RT_VERTEX_NONE) continue;
            D3D12_INPUT_ELEMENT_DESC element = {};
            element.SemanticName = "TEXCOORD";
            element.SemanticIndex = attrib.location;
            element.Format = rt_to_dx_vertex_format(attrib.format);
            element.InputSlot = i;
            element.AlignedByteOffset = attrib.offset;
            element.InputSlotClass = info.vertex[i].instance ?
                D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA : D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
            element.InstanceDataStepRate = info.vertex[i].instance ? 1 : 0;
            native.inputElements.push_back(element);
        }
    }
    const bool depthEnabled = (info.depth.func != RT_ALWAYS || info.depth.write);
    const bool stencilEnabled =
        (info.stencil.back.func != RT_ALWAYS || info.stencil.back.sfail != RT_STENCIL_KEEP ||
         info.stencil.back.zfail != RT_STENCIL_KEEP || info.stencil.back.zpass != RT_STENCIL_KEEP ||
         info.stencil.front.func != RT_ALWAYS || info.stencil.front.sfail != RT_STENCIL_KEEP ||
         info.stencil.front.zfail != RT_STENCIL_KEEP || info.stencil.front.zpass != RT_STENCIL_KEEP);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pso = {};
    pso.pRootSignature = native.rootSignature.Get();
    pso.VS = native.vshader;
    pso.PS = native.fshader;
    pso.InputLayout = {native.inputElements.empty() ? nullptr : native.inputElements.data(), (UINT)native.inputElements.size()};
    pso.PrimitiveTopologyType = rt_to_dx_topology_type(info.primitive);
    pso.RasterizerState.FillMode = rt_to_dx_fill(info.fill_mode);
    pso.RasterizerState.CullMode = rt_to_dx_cull(info.cull_mode);
    pso.RasterizerState.FrontCounterClockwise = (info.wind_mode != RT_CW);
    pso.RasterizerState.DepthBias = (INT)info.depth.bias;
    pso.RasterizerState.DepthBiasClamp = info.depth.biasClamp;
    pso.RasterizerState.SlopeScaledDepthBias = info.depth.biasSlope;
    pso.RasterizerState.DepthClipEnable = TRUE;
    pso.BlendState.AlphaToCoverageEnable = FALSE;
    pso.BlendState.IndependentBlendEnable = TRUE;
    uint32_t colorCount = 0;
    for (uint32_t i = 0; i < RT_MAX_COLOR_TEXTURE_NUM; ++i)
    {
        if (info.colors[i].format == RT_TEXTURE_NONE)
        {
            pso.RTVFormats[i] = DXGI_FORMAT_UNKNOWN;
            continue;
        }
        colorCount = i + 1;
        auto& rt = pso.BlendState.RenderTarget[i];
        bool blend =
            (info.colors[i].color.func != RT_FUNC_ADD || info.colors[i].color.src != RT_BLEND_ONE ||
             info.colors[i].color.dst != RT_BLEND_ZERO || info.colors[i].alpha.func != RT_FUNC_ADD ||
             info.colors[i].alpha.src != RT_BLEND_ONE || info.colors[i].alpha.dst != RT_BLEND_ZERO);
        rt.BlendEnable = blend;
        rt.SrcBlend = rt_to_dx_blend(info.colors[i].color.src);
        rt.DestBlend = rt_to_dx_blend(info.colors[i].color.dst);
        rt.BlendOp = rt_to_dx_blend_op(info.colors[i].color.func);
        rt.SrcBlendAlpha = rt_to_dx_blend(info.colors[i].alpha.src);
        rt.DestBlendAlpha = rt_to_dx_blend(info.colors[i].alpha.dst);
        rt.BlendOpAlpha = rt_to_dx_blend_op(info.colors[i].alpha.func);
        rt.RenderTargetWriteMask = (info.colors[i].write.r ? D3D12_COLOR_WRITE_ENABLE_RED : 0) | (info.colors[i].write.g ? D3D12_COLOR_WRITE_ENABLE_GREEN : 0) |
            (info.colors[i].write.b ? D3D12_COLOR_WRITE_ENABLE_BLUE : 0) | (info.colors[i].write.a ? D3D12_COLOR_WRITE_ENABLE_ALPHA : 0);
        pso.RTVFormats[i] = rt_to_dx_texture_format(info.colors[i].format);
    }
    native.colorCount = colorCount;
    pso.NumRenderTargets = colorCount;
    pso.SampleMask = UINT_MAX;
    pso.SampleDesc.Count = 1;
    pso.DepthStencilState.DepthEnable = depthEnabled;
    pso.DepthStencilState.DepthWriteMask = info.depth.write ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    pso.DepthStencilState.DepthFunc = rt_to_dx_compare(info.depth.func);
    pso.DepthStencilState.StencilEnable = stencilEnabled;
    pso.DepthStencilState.StencilReadMask = (UINT8)info.stencil.read;
    pso.DepthStencilState.StencilWriteMask = (UINT8)info.stencil.write;
    pso.DepthStencilState.FrontFace.StencilFailOp = rt_to_dx_stencil_op(info.stencil.front.sfail);
    pso.DepthStencilState.FrontFace.StencilDepthFailOp = rt_to_dx_stencil_op(info.stencil.front.zfail);
    pso.DepthStencilState.FrontFace.StencilPassOp = rt_to_dx_stencil_op(info.stencil.front.zpass);
    pso.DepthStencilState.FrontFace.StencilFunc = rt_to_dx_compare(info.stencil.front.func);
    pso.DepthStencilState.BackFace.StencilFailOp = rt_to_dx_stencil_op(info.stencil.back.sfail);
    pso.DepthStencilState.BackFace.StencilDepthFailOp = rt_to_dx_stencil_op(info.stencil.back.zfail);
    pso.DepthStencilState.BackFace.StencilPassOp = rt_to_dx_stencil_op(info.stencil.back.zpass);
    pso.DepthStencilState.BackFace.StencilFunc = rt_to_dx_compare(info.stencil.back.func);
    if (stencilEnabled) pso.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    else if (depthEnabled) pso.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    native.topology = rt_to_dx_topology(info.primitive);
    native.psoDesc = pso;
    native.psoDepthFormat = pso.DSVFormat;
    native.hasPsoDesc = true;
    HRESULT hr = dx_create_graphics_pipeline(native, pso, native.pipeline);
    if (FAILED(hr))
    {
        fprintf(stderr, "DirectX: graphics pipeline creation failed hr=0x%08X (vs=%p/%u fs=%p/%u)\n",
            (unsigned)hr, info.vshader.code, info.vshader.size, info.fshader.code, info.fshader.size);
        dx_dump_debug_messages();
        result.native = &native;
        dx_destroy_module_native(handle, result.native);
        return {};
    }
    direct.moduleID = handle;
    result.handle = handle;
    result.native = &native;
    for (size_t i = 0; i < std::size(info.colors); ++i)
    {
        result.colors[i].format = info.colors[i].format;
        result.colors[i].write.r = info.colors[i].write.r;
        result.colors[i].write.g = info.colors[i].write.g;
        result.colors[i].write.b = info.colors[i].write.b;
        result.colors[i].write.a = info.colors[i].write.a;
        result.colors[i].color.func = info.colors[i].color.func;
        result.colors[i].color.src = info.colors[i].color.src;
        result.colors[i].color.dst = info.colors[i].color.dst;
        result.colors[i].alpha.func = info.colors[i].alpha.func;
        result.colors[i].alpha.src = info.colors[i].alpha.src;
        result.colors[i].alpha.dst = info.colors[i].alpha.dst;
    }
    result.depth.write = info.depth.write;
    result.depth.bias = info.depth.bias;
    result.depth.biasSlope = info.depth.biasSlope;
    result.depth.biasClamp = info.depth.biasClamp;
    result.depth.func = info.depth.func;
    result.stencil.read = info.stencil.read;
    result.stencil.write = info.stencil.write;
    result.stencil.back.func = info.stencil.back.func;
    result.stencil.back.sfail = info.stencil.back.sfail;
    result.stencil.back.zfail = info.stencil.back.zfail;
    result.stencil.back.zpass = info.stencil.back.zpass;
    result.stencil.front.func = info.stencil.front.func;
    result.stencil.front.sfail = info.stencil.front.sfail;
    result.stencil.front.zfail = info.stencil.front.zfail;
    result.stencil.front.zpass = info.stencil.front.zpass;
    result.index_type = info.index_type;
    for (size_t i = 0; i < std::size(info.vertex); ++i)
        result.vertex[i] = info.vertex[i];
    result.cull_mode = info.cull_mode;
    result.wind_mode = info.wind_mode;
    result.fill_mode = info.fill_mode;
    result.primitive = info.primitive;
    return result;
}

void dx_destroy_module_render(rt_module_render_t& module)
{
    dx_destroy_module_native(module.handle, module.native);
    module.handle = 0;
}

void dx_destroy_module_compute(rt_module_compute_t& module)
{
    dx_destroy_module_native(module.handle, module.native);
    module.handle = 0;
}

static ID3D12CommandSignature* dx_indirect_signature(D3D12_INDIRECT_ARGUMENT_TYPE type, UINT stride)
{
    ComPtr<ID3D12CommandSignature>* slot = &direct.dispatchSignature;
    if (type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW)
        slot = &direct.drawSignature;
    else if (type == D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED)
        slot = &direct.drawIndexedSignature;
    else if (type == D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH)
    {
        if (direct.meshSignature && direct.meshStride != stride)
            direct.meshSignature.Reset();
        slot = &direct.meshSignature;
    }
    if (slot->Get())
        return slot->Get();

    D3D12_INDIRECT_ARGUMENT_DESC arg = {};
    arg.Type = type;
    D3D12_COMMAND_SIGNATURE_DESC desc = {};
    desc.ByteStride = stride;
    desc.NumArgumentDescs = 1;
    desc.pArgumentDescs = &arg;
    HRESULT sigResult = direct.device->CreateCommandSignature(&desc, nullptr, IID_PPV_ARGS(&(*slot)));
    if (FAILED(sigResult))
    {
        fprintf(stderr, "DirectX: failed to create command signature (type=%d, stride=%u, hr=0x%08X)\n", (int)type, stride, (unsigned)sigResult);
        dx_dump_debug_messages();
        abort();
    }
    if (type == D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH)
        direct.meshStride = stride;
    return slot->Get();
}

void dx_begin_compute(rt_pass_compute_t& pass)
{
    if (direct.currentPipeline)
    {
        fprintf(stderr, "Pipeline not end");
        abort();
    }
    for (auto& binding : direct.currentBinding)
        binding = {};
    direct.currentBindingGroup = nullptr;
    direct.pushCount = 0;
    auto handle = direct.passID + 1;
    auto& native = direct.computePasses[handle];
    pass.handle = handle;
    pass.native = &native;
    direct.currentPassType = RT_MODULE_COMPUTE;
    direct.currentComputePass = &pass;
    direct.currentComputeModule = nullptr;
    direct.passID = handle;
}

void dx_end_compute(rt_pass_compute_t& pass)
{
    if (direct.currentComputePass != &pass)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    direct.computePasses.erase(pass.handle);
    pass.handle = 0;
    pass.native = nullptr;
    direct.currentPassType = RT_MODULE_NONE;
    direct.currentPipeline = nullptr;
    direct.currentComputeModule = nullptr;
    direct.currentBindingGroup = nullptr;
    for (auto& binding : direct.currentBinding)
        binding = {};
    direct.pushCount = 0;
}

void dx_bind_module_compute(rt_module_compute_t& module)
{
    if (direct.currentPipeline == nullptr || direct.currentPassType != RT_MODULE_COMPUTE)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* native = (dx_module_native_t*)module.native;
    if (module.handle == 0 || !native || !native->pipeline)
    {
        fprintf(stderr, "Pipeline module is not created");
        abort();
    }
    direct.currentComputeModule = &module;
    direct.cmd->SetPipelineState(native->pipeline.Get());
    if (native->rootSignature)
        direct.cmd->SetComputeRootSignature(native->rootSignature.Get());
}

void dx_dispatch_compute(uint32_t groupX, uint32_t groupY, uint32_t groupZ)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_COMPUTE)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentComputeModule == nullptr)
    {
        fprintf(stderr, "Pipeline module not bound");
        abort();
    }
    dx_flush_descriptors();
    direct.cmd->Dispatch(std::max(1u, groupX), std::max(1u, groupY), std::max(1u, groupZ));
}

void dx_dispatch_compute_indirect(rt_buffer_t& indirect, size_t offset)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_COMPUTE)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentComputeModule == nullptr)
    {
        fprintf(stderr, "Pipeline module not bound");
        abort();
    }
    auto* native = dx_buffer_native(indirect);
    if (!native || !native->handle)
        return;
    dx_flush_descriptors();
    if (native->heap != D3D12_HEAP_TYPE_UPLOAD)
        dx_transition_buffer(*native, D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);
    auto* signature = dx_indirect_signature(D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH, sizeof(D3D12_DISPATCH_ARGUMENTS));
    direct.cmd->ExecuteIndirect(signature, 1, native->handle.Get(), (UINT64)offset, nullptr, 0);
}

void dx_dispatch_compute_indirect_multi(rt_buffer_t& indirect, size_t offset, uint32_t dispatch_count, uint32_t dispatch_stride)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_COMPUTE)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentComputeModule == nullptr)
    {
        fprintf(stderr, "Pipeline module not bound");
        abort();
    }
    auto* native = dx_buffer_native(indirect);
    if (!native || !native->handle)
        return;
    dx_flush_descriptors();
    if (native->heap != D3D12_HEAP_TYPE_UPLOAD)
        dx_transition_buffer(*native, D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);
    UINT packed = sizeof(D3D12_DISPATCH_ARGUMENTS);
    UINT stride = dispatch_stride ? dispatch_stride : packed;
    auto* signature = dx_indirect_signature(D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH, packed);
    if (stride == packed)
        direct.cmd->ExecuteIndirect(signature, dispatch_count, native->handle.Get(), (UINT64)offset, nullptr, 0);
    else
    {
        for (uint32_t i = 0; i < dispatch_count; ++i)
            direct.cmd->ExecuteIndirect(signature, 1, native->handle.Get(), (UINT64)offset + (UINT64)stride * i, nullptr, 0);
    }
}

static size_t dx_buffer_view_size(rt_buffer_view_t const& view)
{
    if (view.size != (size_t)-1U)
        return view.size;
    return view.buffer.size > view.offset ? view.buffer.size - view.offset : 0;
}

static void dx_bind_draw_vbos(rt_buffer_view_t vbo[], uint32_t vbo_num)
{
    rt_module_render_t const& module = dx_current_render_module();
    uint32_t count = vbo_num;
    if (count > (uint32_t)std::size(module.vertex))
        count = (uint32_t)std::size(module.vertex);
    for (uint32_t i = 0; i < count; ++i)
    {
        uint32_t stride = rt_to_dx_vertex_stride(module.vertex[i]);
        if (stride == 0 || !vbo || vbo[i].buffer.handle == 0)
            continue;
        auto* native = dx_buffer_native(vbo[i].buffer);
        if (!native || !native->handle)
            continue;
        dx_transition_buffer(*native, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
        D3D12_VERTEX_BUFFER_VIEW view = {};
        view.BufferLocation = native->handle->GetGPUVirtualAddress() + (UINT64)vbo[i].offset;
        view.SizeInBytes = (UINT)dx_buffer_view_size(vbo[i]);
        view.StrideInBytes = stride;
        direct.cmd->IASetVertexBuffers(i, 1, &view);
    }
}

static void dx_create_rtv_for_view(rt_texture_view_t const& textureView, dx_texture_view_native_t* view, D3D12_CPU_DESCRIPTOR_HANDLE rtv)
{
    auto* tex = view->texture;
    D3D12_RENDER_TARGET_VIEW_DESC rtvDesc = {};
    rtvDesc.Format = tex->format;
    if (textureView.target == RT_TEXTURE_2D_ARRAY || textureView.layer_count > 1 || textureView.base_layer != 0 || tex->layers > 1)
    {
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
        rtvDesc.Texture2DArray.MipSlice = textureView.base_level;
        rtvDesc.Texture2DArray.FirstArraySlice = textureView.base_layer;
        rtvDesc.Texture2DArray.ArraySize = std::max(1u, textureView.layer_count);
    }
    else
    {
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        rtvDesc.Texture2D.MipSlice = textureView.base_level;
    }
    direct.device->CreateRenderTargetView(tex->handle.Get(), &rtvDesc, rtv);
}

static void dx_create_dsv_for_view(rt_texture_view_t const& textureView, dx_texture_view_native_t* view, D3D12_CPU_DESCRIPTOR_HANDLE dsv)
{
    auto* tex = view->texture;
    D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
    dsvDesc.Format = tex->format;
    if (textureView.target == RT_TEXTURE_2D_ARRAY || textureView.layer_count > 1 || textureView.base_layer != 0 || tex->layers > 1)
    {
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
        dsvDesc.Texture2DArray.MipSlice = textureView.base_level;
        dsvDesc.Texture2DArray.FirstArraySlice = textureView.base_layer;
        dsvDesc.Texture2DArray.ArraySize = std::max(1u, textureView.layer_count);
    }
    else
    {
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
        dsvDesc.Texture2D.MipSlice = textureView.base_level;
    }
    direct.device->CreateDepthStencilView(tex->handle.Get(), &dsvDesc, dsv);
}

static void dx_bind_pass_attachments(rt_pass_render_t& pass, bool clear)
{
    D3D12_CPU_DESCRIPTOR_HANDLE rtvs[RT_MAX_COLOR_TEXTURE_NUM] = {};
    uint32_t colorCount = 0;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvStart = direct.rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (uint32_t i = 0; i < RT_MAX_COLOR_TEXTURE_NUM; ++i)
    {
        if (pass.colors[i].texture.format == RT_TEXTURE_NONE)
            continue;
        auto* view = dx_texture_view_native(pass.colors[i].texture);
        if (!view || !view->texture || !view->texture->handle) continue;
        auto* tex = view->texture;
        dx_transition_image(*tex, D3D12_RESOURCE_STATE_RENDER_TARGET);
        D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvStart;
        rtv.ptr += (SIZE_T)i * direct.rtvSize;
        dx_create_rtv_for_view(pass.colors[i].texture, view, rtv);
        rtvs[i] = rtv;
        if (clear && pass.colors[i].clear)
        {
            float clearValue[4] = {pass.colors[i].value.r, pass.colors[i].value.g, pass.colors[i].value.b, pass.colors[i].value.a};
            direct.cmd->ClearRenderTargetView(rtv, clearValue, 0, nullptr);
        }
        colorCount = i + 1;
    }
    D3D12_CPU_DESCRIPTOR_HANDLE dsv = {};
    bool hasDepth = false;
    if (auto* view = dx_texture_view_native(pass.depth.texture))
    {
        if (view->texture && view->texture->handle)
        {
            auto* tex = view->texture;
            dx_transition_image(*tex, D3D12_RESOURCE_STATE_DEPTH_WRITE);
            dsv = direct.dsvHeap->GetCPUDescriptorHandleForHeapStart();
            dx_create_dsv_for_view(pass.depth.texture, view, dsv);
            if (clear && (pass.depth.clear || pass.stencil.clear))
            {
                D3D12_CLEAR_FLAGS flags = {};
                if (pass.depth.clear) flags |= D3D12_CLEAR_FLAG_DEPTH;
                if (pass.stencil.clear) flags |= D3D12_CLEAR_FLAG_STENCIL;
                direct.cmd->ClearDepthStencilView(dsv, flags, pass.depth.value, (UINT8)pass.stencil.value, 0, nullptr);
            }
            hasDepth = true;
        }
    }
    direct.cmd->OMSetRenderTargets(colorCount, colorCount ? rtvs : nullptr, FALSE, hasDepth ? &dsv : nullptr);
    direct.currentDepthFormat = hasDepth ? (dx_texture_view_native(pass.depth.texture)->texture->format) : DXGI_FORMAT_UNKNOWN;
}

void dx_begin_render(rt_pass_render_t& pass)
{
    if (direct.currentPipeline)
    {
        fprintf(stderr, "Pipeline not end");
        abort();
    }
    for (auto& binding : direct.currentBinding)
        binding = {};
    direct.currentBindingGroup = nullptr;
    direct.pushCount = 0;
    direct.currentPassType = RT_MODULE_RENDER;
    direct.currentRenderPass = &pass;
    direct.currentRenderModule = nullptr;

    D3D12_CPU_DESCRIPTOR_HANDLE rtvs[RT_MAX_COLOR_TEXTURE_NUM] = {};
    uint32_t colorCount = 0;
    uint32_t width = 0, height = 0;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvStart = direct.rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (uint32_t i = 0; i < RT_MAX_COLOR_TEXTURE_NUM; ++i)
    {
        if (pass.colors[i].texture.format == RT_TEXTURE_NONE)
            continue;
        auto* view = dx_texture_view_native(pass.colors[i].texture);
        if (!view || !view->texture || !view->texture->handle) continue;
        auto* tex = view->texture;
        dx_transition_image(*tex, D3D12_RESOURCE_STATE_RENDER_TARGET);
        D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvStart;
        rtv.ptr += (SIZE_T)i * direct.rtvSize;
        dx_create_rtv_for_view(pass.colors[i].texture, view, rtv);
        rtvs[i] = rtv;
        if (pass.colors[i].clear)
        {
            float clear[4] = {pass.colors[i].value.r, pass.colors[i].value.g, pass.colors[i].value.b, pass.colors[i].value.a};
            direct.cmd->ClearRenderTargetView(rtv, clear, 0, nullptr);
        }
        uint32_t mip = std::min(pass.colors[i].texture.base_level, 31u);
        width = std::max(width, std::max(1u, tex->width >> mip));
        height = std::max(height, std::max(1u, tex->height >> mip));
        colorCount = i + 1;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE dsv = {};
    bool hasDepth = false;
    if (auto* view = dx_texture_view_native(pass.depth.texture))
    {
        if (view->texture && view->texture->handle)
        {
            auto* tex = view->texture;
            dx_transition_image(*tex, D3D12_RESOURCE_STATE_DEPTH_WRITE);
            dsv = direct.dsvHeap->GetCPUDescriptorHandleForHeapStart();
            dx_create_dsv_for_view(pass.depth.texture, view, dsv);
            if (pass.depth.clear || pass.stencil.clear)
            {
                D3D12_CLEAR_FLAGS flags = {};
                if (pass.depth.clear) flags |= D3D12_CLEAR_FLAG_DEPTH;
                if (pass.stencil.clear) flags |= D3D12_CLEAR_FLAG_STENCIL;
                direct.cmd->ClearDepthStencilView(dsv, flags, pass.depth.value, (UINT8)pass.stencil.value, 0, nullptr);
            }
            uint32_t mip = std::min(pass.depth.texture.base_level, 31u);
            width = std::max(width, std::max(1u, tex->width >> mip));
            height = std::max(height, std::max(1u, tex->height >> mip));
            hasDepth = true;
        }
    }

    direct.cmd->OMSetRenderTargets(colorCount, colorCount ? rtvs : nullptr, FALSE, hasDepth ? &dsv : nullptr);
    direct.currentDepthFormat = hasDepth ? (dx_texture_view_native(pass.depth.texture)->texture->format) : DXGI_FORMAT_UNKNOWN;
    dx_set_viewport(0.0f, 0.0f, (float)width, (float)height, 0.0f, 1.0f);
    dx_set_scissor(0, 0, (int32_t)width, (int32_t)height);
    dx_set_blend_constant(0.0f, 0.0f, 0.0f, 0.0f);
    dx_set_stencil_reference(pass.stencil.refer);
}

void dx_end_render(rt_pass_render_t& pass)
{
    if (direct.currentRenderPass != &pass)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    for (auto& color : pass.colors)
        if (auto* view = dx_texture_view_native(color.texture))
            if (view->texture)
                dx_transition_image(*view->texture, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    if (auto* view = dx_texture_view_native(pass.depth.texture))
        if (view->texture)
            dx_transition_image(*view->texture, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    pass.handle = 0;
    pass.native = nullptr;
    direct.currentPassType = RT_MODULE_NONE;
    direct.currentPipeline = nullptr;
    direct.currentRenderModule = nullptr;
    direct.currentBindingGroup = nullptr;
    direct.currentDepthFormat = DXGI_FORMAT_UNKNOWN;
    for (auto& binding : direct.currentBinding)
        binding = {};
    direct.pushCount = 0;
}

void dx_bind_module_render(rt_module_render_t& module)
{
    if (direct.currentPipeline == nullptr || direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* native = (dx_module_native_t*)module.native;
    if (module.handle == 0 || !native || !native->pipeline)
    {
        fprintf(stderr, "Pipeline module is not created");
        abort();
    }
    direct.currentRenderModule = &module;
    auto* pipeline = dx_module_pipeline_for_depth(*native, direct.currentDepthFormat);
    if (!pipeline)
    {
        fprintf(stderr, "Pipeline depth variant is not created");
        abort();
    }
    direct.cmd->SetPipelineState(pipeline);
    if (native->rootSignature)
        direct.cmd->SetGraphicsRootSignature(native->rootSignature.Get());
    direct.cmd->IASetPrimitiveTopology(native->topology);
}

void dx_set_viewport(float x, float y, float width, float height, float minDepth, float maxDepth)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    D3D12_VIEWPORT viewport = {x, y, width, height, minDepth, maxDepth};
    direct.lastViewport = viewport;
    direct.hasViewport = true;
    direct.cmd->RSSetViewports(1, &viewport);
}

void dx_set_scissor(int32_t x, int32_t y, int32_t width, int32_t height)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    D3D12_RECT scissor = {x, y, x + std::max(0, width), y + std::max(0, height)};
    direct.lastScissor = scissor;
    direct.hasScissor = true;
    direct.cmd->RSSetScissorRects(1, &scissor);
}

void dx_set_blend_constant(float r, float g, float b, float a)
{
    if (direct.currentPipeline == nullptr || direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    const float factor[4] = {r, g, b, a};
    direct.lastBlendConstant[0] = r;
    direct.lastBlendConstant[1] = g;
    direct.lastBlendConstant[2] = b;
    direct.lastBlendConstant[3] = a;
    direct.cmd->OMSetBlendFactor(factor);
}

void dx_set_stencil_reference(int32_t refer)
{
    if (direct.currentPipeline == nullptr || direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    direct.lastStencilReference = refer;
    direct.cmd->OMSetStencilRef((UINT)refer);
}

void dx_draw_array(rt_buffer_view_t vbo[], uint32_t vbo_num, uint32_t vertex_num, uint32_t instance_num, uint32_t vertex_start, uint32_t instance_start)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    dx_flush_descriptors();
    dx_bind_draw_vbos(vbo, vbo_num);
    direct.cmd->DrawInstanced(vertex_num, instance_num, vertex_start, instance_start);
}

void dx_draw_index(rt_buffer_view_t vbo[], uint32_t vbo_num, rt_buffer_view_t& ebo, uint32_t index_num, uint32_t instance_num, uint32_t index_start, uint32_t vertex_start, uint32_t instance_start)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* indexNative = dx_buffer_native(ebo.buffer);
    if (!indexNative || !indexNative->handle)
        return;
    dx_flush_descriptors();
    dx_bind_draw_vbos(vbo, vbo_num);
    dx_transition_buffer(*indexNative, D3D12_RESOURCE_STATE_INDEX_BUFFER);
    D3D12_INDEX_BUFFER_VIEW view = {};
    view.BufferLocation = indexNative->handle->GetGPUVirtualAddress() + (UINT64)ebo.offset;
    view.SizeInBytes = (UINT)dx_buffer_view_size(ebo);
    view.Format = rt_to_dx_index_type(dx_current_render_module().index_type);
    direct.cmd->IASetIndexBuffer(&view);
    direct.cmd->DrawIndexedInstanced(index_num, instance_num, index_start, (INT)vertex_start, instance_start);
}

void dx_draw_array_indirect(rt_buffer_view_t vbo[], uint32_t vbo_num, rt_buffer_t& indirect, size_t offset, uint32_t draw_count, uint32_t draw_stride)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* indirectNative = dx_buffer_native(indirect);
    if (!indirectNative || !indirectNative->handle)
        return;
    dx_flush_descriptors();
    dx_bind_draw_vbos(vbo, vbo_num);
    if (indirectNative->heap != D3D12_HEAP_TYPE_UPLOAD)
        dx_transition_buffer(*indirectNative, D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);
    UINT packed = sizeof(D3D12_DRAW_ARGUMENTS);
    UINT stride = draw_stride ? draw_stride : packed;
    auto* signature = dx_indirect_signature(D3D12_INDIRECT_ARGUMENT_TYPE_DRAW, packed);
    if (stride == packed)
        direct.cmd->ExecuteIndirect(signature, draw_count, indirectNative->handle.Get(), (UINT64)offset, nullptr, 0);
    else
    {
        for (uint32_t i = 0; i < draw_count; ++i)
            direct.cmd->ExecuteIndirect(signature, 1, indirectNative->handle.Get(), (UINT64)offset + (UINT64)stride * i, nullptr, 0);
    }
}

void dx_draw_index_indirect(rt_buffer_view_t vbo[], uint32_t vbo_num, rt_buffer_view_t& ebo, rt_buffer_t& indirect, size_t offset, uint32_t draw_count, uint32_t draw_stride)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* indexNative = dx_buffer_native(ebo.buffer);
    auto* indirectNative = dx_buffer_native(indirect);
    if (!indexNative || !indexNative->handle || !indirectNative || !indirectNative->handle)
        return;
    dx_flush_descriptors();
    dx_bind_draw_vbos(vbo, vbo_num);
    dx_transition_buffer(*indexNative, D3D12_RESOURCE_STATE_INDEX_BUFFER);
    D3D12_INDEX_BUFFER_VIEW view = {};
    view.BufferLocation = indexNative->handle->GetGPUVirtualAddress() + (UINT64)ebo.offset;
    view.SizeInBytes = (UINT)dx_buffer_view_size(ebo);
    view.Format = rt_to_dx_index_type(dx_current_render_module().index_type);
    direct.cmd->IASetIndexBuffer(&view);
    if (indirectNative->heap != D3D12_HEAP_TYPE_UPLOAD)
        dx_transition_buffer(*indirectNative, D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);
    UINT packed = sizeof(D3D12_DRAW_INDEXED_ARGUMENTS);
    UINT stride = draw_stride ? draw_stride : packed;
    auto* signature = dx_indirect_signature(D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED, packed);
    if (stride == packed)
        direct.cmd->ExecuteIndirect(signature, draw_count, indirectNative->handle.Get(), (UINT64)offset, nullptr, 0);
    else
    {
        for (uint32_t i = 0; i < draw_count; ++i)
            direct.cmd->ExecuteIndirect(signature, 1, indirectNative->handle.Get(), (UINT64)offset + (UINT64)stride * i, nullptr, 0);
    }
}

void dx_draw_mesh_task(uint32_t groupX, uint32_t groupY, uint32_t groupZ)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    (void)dx_current_render_module();
    dx_flush_descriptors();
    if (direct.cmdMesh)
        direct.cmdMesh->DispatchMesh(std::max(1u, groupX), std::max(1u, groupY), std::max(1u, groupZ));
}

void dx_draw_mesh_task_indirect(rt_buffer_t& indirect, size_t offset, uint32_t draw_count, uint32_t draw_stride)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    (void)dx_current_render_module();
    auto* native = dx_buffer_native(indirect);
    if (!native || !native->handle || !direct.cmdMesh)
        return;
    dx_flush_descriptors();
    if (native->heap != D3D12_HEAP_TYPE_UPLOAD)
        dx_transition_buffer(*native, D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);
    auto* signature = dx_indirect_signature(D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH, draw_stride);
    direct.cmdMesh->ExecuteIndirect(signature, draw_count, native->handle.Get(), (UINT64)offset, nullptr, 0);
}

void dx_push_constant(uint8_t const* buffer, size_t length)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* native = dx_current_module_native();
    if (!buffer || length == 0 || !native) return;
    uint32_t count = (uint32_t)((length + 3) / 4);
    if (count > 32) count = 32;
    std::memcpy(direct.pushData, buffer, (size_t)count * 4);
    direct.pushCount = count;
    if (native->cshader.BytecodeLength)
        direct.cmd->SetComputeRoot32BitConstants(0, count, direct.pushData, 0);
    else
        direct.cmd->SetGraphicsRoot32BitConstants(0, count, direct.pushData, 0);
}

void dx_push_const_int(const char*, int32_t)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_int");
    abort();
}

void dx_push_const_uint(const char*, uint32_t)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_uint");
    abort();
}

void dx_push_const_float(const char*, float)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_float");
    abort();
}

void dx_push_const_vec2(const char*, const float*)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_vec2");
    abort();
}

void dx_push_const_vec3(const char*, const float*)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_vec3");
    abort();
}

void dx_push_const_vec4(const char*, const float*)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_vec4");
    abort();
}

void dx_push_const_mat3(const char*, const float*)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_mat3");
    abort();
}

void dx_push_const_mat4(const char*, const float*)
{
    fprintf(stderr, "DirectX: does not support rt_push_const_mat4");
    abort();
}

static void dx_fill_placed(D3D12_PLACED_SUBRESOURCE_FOOTPRINT& footprint, dx_texture_native_t& tex, uint32_t bytesPerRow, rt_size_t copySize)
{
    footprint.Footprint.Format = tex.format;
    footprint.Footprint.Width = copySize.x;
    footprint.Footprint.Height = copySize.y;
    footprint.Footprint.Depth = copySize.z ? copySize.z : 1;
    footprint.Footprint.RowPitch = bytesPerRow ? bytesPerRow : (copySize.x * dx_format_bytes(tex.format));
}

void dx_begin_transfer(rt_pass_transfer_t& pass)
{
    if (direct.currentPipeline)
    {
        fprintf(stderr, "Pipeline not end");
        abort();
    }
    auto handle = direct.passID + 1;
    auto& native = direct.transferPasses[handle];
    pass.handle = handle;
    pass.native = &native;
    direct.currentPassType = RT_MODULE_TRANSFER;
    direct.currentTransferPass = &pass;
    direct.passID = handle;
}

void dx_end_transfer(rt_pass_transfer_t& pass)
{
    if (direct.currentTransferPass != &pass)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    direct.transferPasses.erase(pass.handle);
    pass.handle = 0;
    pass.native = nullptr;
    direct.currentPassType = RT_MODULE_NONE;
    direct.currentPipeline = nullptr;
}

void dx_copy_buffer(rt_buffer_copy_t source, rt_buffer_copy_t destination, size_t copySize)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_TRANSFER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* src = dx_buffer_native(source.buffer);
    auto* dst = dx_buffer_native(destination.buffer);
    if (!src || !dst || copySize == 0) return;
    if (source.offset + copySize > source.buffer.size || destination.offset + copySize > destination.buffer.size)
        return;
    if (src->heap == D3D12_HEAP_TYPE_UPLOAD && dst->heap == D3D12_HEAP_TYPE_UPLOAD)
    {
        void* srcPtr = nullptr;
        void* dstPtr = nullptr;
        D3D12_RANGE readRange = {source.offset, source.offset + copySize};
        D3D12_RANGE writeRange = {destination.offset, destination.offset + copySize};
        if (SUCCEEDED(src->handle->Map(0, &readRange, &srcPtr)) && SUCCEEDED(dst->handle->Map(0, &writeRange, &dstPtr)))
        {
            std::memcpy((uint8_t*)dstPtr + destination.offset, (uint8_t*)srcPtr + source.offset, copySize);
            dst->handle->Unmap(0, nullptr);
            src->handle->Unmap(0, nullptr);
            return;
        }
        if (srcPtr) src->handle->Unmap(0, nullptr);
        if (dstPtr) dst->handle->Unmap(0, nullptr);
    }
    dx_transition_buffer(*src, D3D12_RESOURCE_STATE_COPY_SOURCE);
    dx_transition_buffer(*dst, D3D12_RESOURCE_STATE_COPY_DEST);
    direct.cmd->CopyBufferRegion(dst->handle.Get(), destination.offset, src->handle.Get(), source.offset, copySize);
}

void dx_copy_buffer_data(rt_buffer_data_t source, rt_buffer_copy_t destination, size_t copySize)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_TRANSFER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* dst = dx_buffer_native(destination.buffer);
    if (!source.data || !dst || copySize == 0) return;
    if (source.offset + copySize > source.size || destination.offset + copySize > destination.buffer.size)
        return;
    if (dst->heap == D3D12_HEAP_TYPE_UPLOAD)
    {
        void* mapped = nullptr;
        D3D12_RANGE range = {destination.offset, destination.offset + copySize};
        if (SUCCEEDED(dst->handle->Map(0, &range, &mapped)))
        {
            std::memcpy((uint8_t*)mapped + destination.offset, source.data + source.offset, copySize);
            dst->handle->Unmap(0, nullptr);
            return;
        }
    }
    dx_upload_slice_t slice = {};
    if (!dx_upload_alloc(copySize, slice)) return;
    std::memcpy(slice.mapped, source.data + source.offset, copySize);
    dx_transition_buffer(*dst, D3D12_RESOURCE_STATE_COPY_DEST);
    direct.cmd->CopyBufferRegion(dst->handle.Get(), destination.offset, slice.buffer, slice.offset, copySize);
}

void dx_copy_buffer_texture(rt_texture_copy_t source, rt_buffer_texel_t destination, rt_size_t copySize)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_TRANSFER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* src = dx_texture_native(source.texture);
    auto* dst = dx_buffer_native(destination.buffer);
    if (!src || !dst || copySize.x == 0 || copySize.y == 0) return;
    dx_transition_image(*src, D3D12_RESOURCE_STATE_COPY_SOURCE);
    dx_transition_buffer(*dst, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION srcLoc = {};
    srcLoc.pResource = src->handle.Get();
    srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    srcLoc.SubresourceIndex = source.mipLevel;
    D3D12_TEXTURE_COPY_LOCATION dstLoc = {};
    dstLoc.pResource = dst->handle.Get();
    dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dstLoc.PlacedFootprint.Offset = destination.offset;
    dx_fill_placed(dstLoc.PlacedFootprint, *src, destination.bytesPerRow, copySize);
    D3D12_BOX box = {source.origin.x, source.origin.y, source.origin.z,
                     (source.origin.x + copySize.x), (source.origin.y + copySize.y),
                     (source.origin.z + (copySize.z ? copySize.z : 1))};
    direct.cmd->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, &box);
}

void dx_copy_texture(rt_texture_copy_t source, rt_texture_copy_t destination, rt_size_t copySize)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_TRANSFER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* src = dx_texture_native(source.texture);
    auto* dst = dx_texture_native(destination.texture);
    if (!src || !dst || copySize.x == 0 || copySize.y == 0) return;
    dx_transition_image(*src, D3D12_RESOURCE_STATE_COPY_SOURCE);
    dx_transition_image(*dst, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION srcLoc = {};
    srcLoc.pResource = src->handle.Get();
    srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    srcLoc.SubresourceIndex = source.mipLevel;
    D3D12_TEXTURE_COPY_LOCATION dstLoc = {};
    dstLoc.pResource = dst->handle.Get();
    dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLoc.SubresourceIndex = destination.mipLevel;
    D3D12_BOX box = {source.origin.x, source.origin.y, source.origin.z,
                     (source.origin.x + copySize.x), (source.origin.y + copySize.y),
                     (source.origin.z + (copySize.z ? copySize.z : 1))};
    direct.cmd->CopyTextureRegion(&dstLoc, destination.origin.x, destination.origin.y, destination.origin.z, &srcLoc, &box);
}

void dx_copy_texture_data(rt_texture_data_t source, rt_texture_copy_t destination, rt_size_t copySize)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_TRANSFER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* dst = dx_texture_native(destination.texture);
    if (!source.data || !dst || copySize.x == 0 || copySize.y == 0) return;
    uint32_t bpp = dx_format_bytes(dst->format);
    size_t bytes = source.size ? source.size : (size_t)std::max(copySize.x * bpp, 1u) * copySize.y * std::max(1u, copySize.z);
    dx_upload_slice_t slice = {};
    if (!dx_upload_alloc(bytes, slice)) return;
    std::memcpy(slice.mapped, source.data + source.offset, std::min(bytes, source.size ? source.size - source.offset : bytes));
    dx_transition_image(*dst, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dstLoc = {};
    dstLoc.pResource = dst->handle.Get();
    dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLoc.SubresourceIndex = destination.mipLevel;
    D3D12_TEXTURE_COPY_LOCATION srcLoc = {};
    srcLoc.pResource = slice.buffer;
    srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dx_fill_placed(srcLoc.PlacedFootprint, *dst, source.bytesPerRow, copySize);
    srcLoc.PlacedFootprint.Offset = slice.offset;
    direct.cmd->CopyTextureRegion(&dstLoc, destination.origin.x, destination.origin.y, destination.origin.z, &srcLoc, nullptr);
}

void dx_copy_texture_buffer(rt_buffer_texel_t source, rt_texture_copy_t destination, rt_size_t copySize)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_TRANSFER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    auto* src = dx_buffer_native(source.buffer);
    auto* dst = dx_texture_native(destination.texture);
    if (!src || !dst || copySize.x == 0 || copySize.y == 0) return;
    dx_transition_image(*dst, D3D12_RESOURCE_STATE_COPY_DEST);
    dx_transition_buffer(*src, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION dstLoc = {};
    dstLoc.pResource = dst->handle.Get();
    dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLoc.SubresourceIndex = destination.mipLevel;
    D3D12_TEXTURE_COPY_LOCATION srcLoc = {};
    srcLoc.pResource = src->handle.Get();
    srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    srcLoc.PlacedFootprint.Offset = source.offset;
    dx_fill_placed(srcLoc.PlacedFootprint, *dst, source.bytesPerRow, copySize);
    direct.cmd->CopyTextureRegion(&dstLoc, destination.origin.x, destination.origin.y, destination.origin.z, &srcLoc, nullptr);
}

static void dx_draw_mesh_impl(rt_mesh_t& mesh, uint32_t instanceCount)
{
    if (direct.currentPipeline == nullptr)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    if (direct.currentPassType != RT_MODULE_RENDER)
    {
        fprintf(stderr, "Pipeline not begin");
        abort();
    }
    dx_flush_descriptors();
    rt_module_render_t const& module = dx_current_render_module();
    uint32_t vertex_count = 0;
    for (uint32_t i = 0; i < std::size(module.vertex); ++i)
    {
        rt_vertex_t const& layout = module.vertex[i];
        uint32_t stride = rt_to_dx_vertex_stride(layout);
        if (stride == 0) continue;
        bool bound = false;
        for (uint32_t k = 0; k < std::size(mesh.vertex) && !bound; ++k)
        {
            if (mesh.vertex[k].handle == 0) continue;
            for (auto& attrib : layout.attrib)
            {
                if (attrib.format == RT_VERTEX_NONE || mesh.location[k] != attrib.location) continue;
                auto* native = dx_buffer_native(mesh.vertex[k]);
                if (!native) break;
                dx_transition_buffer(*native, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
                D3D12_VERTEX_BUFFER_VIEW view = {};
                view.BufferLocation = native->handle->GetGPUVirtualAddress();
                view.SizeInBytes = (UINT)mesh.vertex[k].size;
                view.StrideInBytes = stride;
                direct.cmd->IASetVertexBuffers(i, 1, &view);
                if (vertex_count == 0)
                    vertex_count = (uint32_t)(mesh.vertex[k].size / stride);
                bound = true;
                break;
            }
        }
    }
    if (mesh.index.handle)
    {
        auto* native = dx_buffer_native(mesh.index);
        if (!native) return;
        uint32_t indexStride = rt_to_dx_index_size(module.index_type);
        dx_transition_buffer(*native, D3D12_RESOURCE_STATE_INDEX_BUFFER);
        D3D12_INDEX_BUFFER_VIEW view = {};
        view.BufferLocation = native->handle->GetGPUVirtualAddress();
        view.SizeInBytes = (UINT)mesh.index.size;
        view.Format = rt_to_dx_index_type(module.index_type);
        direct.cmd->IASetIndexBuffer(&view);
        direct.cmd->DrawIndexedInstanced((UINT)(mesh.index.size / indexStride), instanceCount, 0, 0, 0);
    }
    else
        direct.cmd->DrawInstanced(vertex_count, instanceCount, 0, 0);
}

rt_mesh_t dx_create_mesh(const float* vertices, const float* normals, const float* uvs, size_t vertex_count, const unsigned int* indices, size_t index_count)
{
    rt_mesh_t result = {};
    if (!vertices || vertex_count == 0) return result;
    uint32_t handle = direct.meshID + 1;
    auto& native = direct.meshes[handle];
    native.vertexCount = (uint32_t)vertex_count;
    native.indexCount = (uint32_t)index_count;
    if (vertices)
        result.vertex[0] = dx_create_buffer({.size = vertex_count * 3 * sizeof(float), .usages = RT_BUFFER_USAGE_VERTEX | RT_BUFFER_USAGE_COPY_DST, .data = vertices});
    if (normals)
        result.vertex[1] = dx_create_buffer({.size = vertex_count * 3 * sizeof(float), .usages = RT_BUFFER_USAGE_VERTEX | RT_BUFFER_USAGE_COPY_DST, .data = normals});
    if (uvs)
        result.vertex[2] = dx_create_buffer({.size = vertex_count * 2 * sizeof(float), .usages = RT_BUFFER_USAGE_VERTEX | RT_BUFFER_USAGE_COPY_DST, .data = uvs});
    if (indices)
        result.index = dx_create_buffer({.size = index_count * sizeof(uint32_t), .usages = RT_BUFFER_USAGE_INDEX | RT_BUFFER_USAGE_COPY_DST, .data = indices});
    std::iota(result.location, result.location + std::size(result.location), 0);
    direct.meshID = handle;
    result.handle = handle;
    result.native = &native;
    return result;
}

void dx_destroy_mesh(rt_mesh_t& mesh)
{
    for (auto& vertex : mesh.vertex)
        dx_destroy_buffer(vertex);
    dx_destroy_buffer(mesh.index);
    direct.meshes.erase(mesh.handle);
    mesh.handle = 0;
    mesh.native = nullptr;
}

void dx_draw_mesh(rt_mesh_t& mesh)
{
    dx_draw_mesh_impl(mesh, 1);
}

void dx_draw_mesh_multi(rt_mesh_t& mesh, uint32_t count)
{
    dx_draw_mesh_impl(mesh, std::max(1u, count));
}



void dx_draw_meshlet(rt_mesh_t& mesh)
{
    if (!mesh.index.handle)
        return;
    rt_module_render_t const& module = dx_current_render_module();
    uint32_t indexStride = rt_to_dx_index_size(module.index_type);
    uint32_t tasks = indexStride ? (uint32_t)(mesh.index.size / indexStride) / 3 : 0;
    dx_draw_mesh_task(tasks, 1, 1);
}

void dx_submit()
{
    if (!direct.cmd) return;
    static int submitCount = 0;
    ++submitCount;
    HRESULT closeResult = direct.cmd->Close();
    if (FAILED(closeResult))
    {
        fprintf(stderr, "DirectX: failed to close command list (count=%d, hr=0x%08X, removed=0x%08X)\n", submitCount, (unsigned)closeResult, (unsigned)direct.device->GetDeviceRemovedReason());
        dx_dump_debug_messages();
        abort();
    }
    ID3D12CommandList* lists[] = {direct.cmd.Get()};
    if (direct.queue)
        direct.queue->ExecuteCommandLists(1, lists);
    dx_wait_gpu();
    dx_flush_staging();
    dx_reset_upload_chunks();
    direct.allocator->Reset();
    if (FAILED(direct.cmd->Reset(direct.allocator.Get(), nullptr)))
    {
        fprintf(stderr, "DirectX: failed to reset command list");
        abort();
    }
    if (direct.currentPassType == RT_MODULE_RENDER && direct.currentRenderPass)
    {
        dx_bind_pass_attachments(*direct.currentRenderPass, false);
        if (direct.hasViewport) direct.cmd->RSSetViewports(1, &direct.lastViewport);
        if (direct.hasScissor) direct.cmd->RSSetScissorRects(1, &direct.lastScissor);
        direct.cmd->OMSetBlendFactor(direct.lastBlendConstant);
        direct.cmd->OMSetStencilRef((UINT)direct.lastStencilReference);
        if (direct.currentRenderModule)
        {
            auto* native = (dx_module_native_t*)direct.currentRenderModule->native;
            if (native && native->pipeline)
            {
                auto* pipeline = dx_module_pipeline_for_depth(*native, direct.currentDepthFormat);
                if (pipeline) direct.cmd->SetPipelineState(pipeline);
                if (native->rootSignature) direct.cmd->SetGraphicsRootSignature(native->rootSignature.Get());
                direct.cmd->IASetPrimitiveTopology(native->topology);
            }
        }
    }
    else if (direct.currentPassType == RT_MODULE_COMPUTE && direct.currentComputeModule)
    {
        auto* native = (dx_module_native_t*)direct.currentComputeModule->native;
        if (native && native->pipeline)
        {
            direct.cmd->SetPipelineState(native->pipeline.Get());
            if (native->rootSignature) direct.cmd->SetComputeRootSignature(native->rootSignature.Get());
        }
    }
}

#endif
#endif
