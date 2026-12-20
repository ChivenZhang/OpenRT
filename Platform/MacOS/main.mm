/*=================================================
* Copyright © 2020-2026 ChivenZhang.
* All Rights Reserved.
* =====================Note=========================
*
* macOS (Metal) sample: draw one triangle with OpenRT.
*
* ====================History=======================
* Created by chivenzhang@gmail.com.
*
* =================================================*/
#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>
#include "OpenRT.h"
#include "Example/Slang/Metal-Default.h"
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>
#include <QuartzCore/CAMetalLayer.hpp>
#include <cstdio>
#include <cstring>

static MTL::Device* gDevice = nullptr;
static MTL::CommandQueue* gQueue = nullptr;
static CA::MetalLayer* gLayer = nullptr;

static rt_mesh_t create_triangle_mesh()
{
    static const float positions[] = {
        -0.5f, -0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,
         0.0f,  0.5f, 0.0f,
    };
    static const float normals[] = {
        0.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,
        0.0f, 0.0f, 1.0f,
    };
    static const float uvs[] = {
        0.0f, 0.0f,
        1.0f, 0.0f,
        0.5f, 1.0f,
    };
    static const unsigned int indices[] = {0, 1, 2};
    return rt_create_mesh(positions, normals, uvs, 3, indices, 3);
}

static rt_texture_t create_color_texture(uint32_t width, uint32_t height)
{
    return rt_create_texture({
        .width = width, .height = height, .depth = 1, .mipmaps = 1, .target = RT_TEXTURE_2D,
        .format = RT_TEXTURE_BGRA8UNORM,
        .usages = RT_TEXTURE_USAGE_COPY_SRC | RT_TEXTURE_USAGE_COPY_DST | RT_TEXTURE_USAGE_TEXTURE_BINDING | RT_TEXTURE_USAGE_STORAGE_BINDING | RT_TEXTURE_USAGE_RENDER_ATTACHMENT,
        .min_filter = RT_LINEAR, .mag_filter = RT_LINEAR,
        .address_u = RT_CLAMP_TO_EDGE, .address_v = RT_CLAMP_TO_EDGE, .address_w = RT_CLAMP_TO_EDGE,
    });
}

static void present(rt_texture_t& color, uint32_t width, uint32_t height)
{
    NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();
    if (!gLayer)
    {
        pool->drain();
        return;
    }
    CGSize drawableSize = {(CGFloat)width, (CGFloat)height};
    gLayer->setDrawableSize(drawableSize);
    CA::MetalDrawable* drawable = gLayer->nextDrawable();
    if (!drawable)
    {
        fprintf(stderr, "[Metal][ERROR] nextDrawable failed\n");
        pool->drain();
        return;
    }

    MTL::CommandBuffer* cmd = gQueue->commandBuffer();
    MTL::BlitCommandEncoder* blit = cmd->blitCommandEncoder();
    MTL::Texture* src = *reinterpret_cast<MTL::Texture**>(color.native);
    blit->copyFromTexture(src, drawable->texture());
    blit->endEncoding();
    cmd->presentDrawable(drawable);
    cmd->commit();
    cmd->waitUntilCompleted();
    pool->drain();
}

static void frame(uint32_t width, uint32_t height)
{
    static auto layout = rt_create_layout({});
    static auto module = rt_create_module_render({
        .layout = layout,
        .vshader = {.code = (const char*)VS, .size = sizeof(VS), .entry = VS_ENTRY},
        .fshader = {.code = (const char*)FS, .size = sizeof(FS), .entry = FS_ENTRY},
        .colors = {{.format = RT_TEXTURE_BGRA8UNORM,}},
        .vertex = {rt_vertex_vertex, rt_vertex_normal, rt_vertex_uv,},
    });
    static uint32_t colorWidth = 0, colorHeight = 0;
    static rt_texture_t pass_color = {};
    if (pass_color.handle == 0 || colorWidth != width || colorHeight != height)
    {
        if (pass_color.handle) rt_destroy_texture(pass_color);
        pass_color = create_color_texture(width, height);
        colorWidth = width;
        colorHeight = height;
    }
    {
        rt_pass_render_t pass = {.colors = {{.texture = pass_color.default_view, .clear = true,}},};
        rt_begin_render(pass);
        rt_bind_module_render(module);

        static auto mesh = create_triangle_mesh();
        rt_draw_mesh(mesh);

        rt_end_render(pass);
    }

    rt_submit();
    present(pass_color, width, height);
}

@interface OpenRTMetalView : NSView
@end

@implementation OpenRTMetalView

- (CALayer*)makeBackingLayer
{
    return [CAMetalLayer layer];
}

- (BOOL)isOpaque
{
    return YES;
}

- (void)drawRect:(NSRect)dirtyRect
{
    [super drawRect:dirtyRect];
    if (!gLayer || !gDevice || !gQueue) return;
    CGFloat scale = self.window ? self.window.backingScaleFactor : 1.0;
    uint32_t width = (uint32_t)(self.bounds.size.width * scale);
    uint32_t height = (uint32_t)(self.bounds.size.height * scale);
    if (width < 1 || height < 1) return;
    frame(width, height);
}

@end

@interface AppDelegate : NSObject <NSApplicationDelegate>
@property (strong, nonatomic) NSWindow* window;
@property (strong, nonatomic) NSTimer* timer;
@end

@implementation AppDelegate

- (void)applicationDidFinishLaunching:(NSNotification*)notification
{
    NSRect bounds = NSMakeRect(0, 0, 600, 600);
    NSWindow* window = [[NSWindow alloc] initWithContentRect:bounds
        styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable)
        backing:NSBackingStoreBuffered defer:NO];
    window.title = @"C++ OpenRT - macOS - Metal";
    [window center];

    OpenRTMetalView* view = [[OpenRTMetalView alloc] initWithFrame:bounds];
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [view setWantsLayer:YES];
    view.layerContentsRedrawPolicy = NSViewLayerContentsRedrawOnSetNeedsDisplay;
    window.contentView = view;
    [window makeKeyAndOrderFront:nil];
    self.window = window;
    [NSApp activateIgnoringOtherApps:YES];

    gDevice = MTL::CreateSystemDefaultDevice();
    if (!gDevice)
    {
        fprintf(stderr, "[Metal][ERROR] MTLCreateSystemDefaultDevice failed\n");
        [NSApp terminate:nil];
        return;
    }
    gQueue = gDevice->newCommandQueue();
    if (!gQueue)
    {
        fprintf(stderr, "[Metal][ERROR] newCommandQueue failed\n");
        [NSApp terminate:nil];
        return;
    }

    CAMetalLayer* nativeLayer = (CAMetalLayer*)view.layer;
    nativeLayer.contentsScale = window.backingScaleFactor;
    gLayer = reinterpret_cast<CA::MetalLayer*>((__bridge void*)nativeLayer);
    gLayer->setDevice(gDevice);
    gLayer->setPixelFormat(MTL::PixelFormatBGRA8Unorm);
    gLayer->setFramebufferOnly(false);

    rt_load_library({.backend = RT_METAL, .metal = {.device = gDevice, .queue = gQueue}});

    __weak NSView* weakView = view;
    self.timer = [NSTimer timerWithTimeInterval:1.0 / 60.0 repeats:YES block:^(NSTimer* timer) {
        [weakView setNeedsDisplay:YES];
    }];
    [[NSRunLoop mainRunLoop] addTimer:self.timer forMode:NSRunLoopCommonModes];
}

- (void)applicationWillTerminate:(NSNotification*)notification
{
    if (self.timer)
    {
        [self.timer invalidate];
        self.timer = nil;
    }
    if (rt_unload_library)
    {
        rt_unload_library();
        rt_unload_library = nullptr;
    }
    if (gQueue)
    {
        gQueue->release();
        gQueue = nullptr;
    }
    if (gDevice)
    {
        gDevice->release();
        gDevice = nullptr;
    }
    gLayer = nullptr;
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender
{
    return YES;
}

@end

int main(int argc, const char* argv[])
{
    @autoreleasepool
    {
        NSApplication* app = [NSApplication sharedApplication];
        AppDelegate* delegate = [[AppDelegate alloc] init];
        app.delegate = delegate;
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        [app run];
    }
    return 0;
}
