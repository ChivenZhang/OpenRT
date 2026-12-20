/*=================================================
* Copyright © 2020-2026 ChivenZhang.
* All Rights Reserved.
* =====================Note=========================
*
* iPhone (Metal) sample: draw one triangle with OpenRT.
*
* ====================History=======================
* Created by chivenzhang@gmail.com.
*
* =================================================*/
#import <UIKit/UIKit.h>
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

@interface OpenRTMetalView : UIView
@end

@implementation OpenRTMetalView

+ (Class)layerClass
{
    return [CAMetalLayer class];
}

- (BOOL)isOpaque
{
    return YES;
}

@end

@interface OpenRTViewController : UIViewController
@property (strong, nonatomic) OpenRTMetalView* metalView;
@property (strong, nonatomic) CADisplayLink* displayLink;
@end

@implementation OpenRTViewController

- (void)viewDidLoad
{
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor blackColor];

    self.metalView = [[OpenRTMetalView alloc] initWithFrame:self.view.bounds];
    self.metalView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:self.metalView];

    gDevice = MTL::CreateSystemDefaultDevice();
    if (!gDevice)
    {
        NSLog(@"[Metal][ERROR] MTLCreateSystemDefaultDevice failed");
        return;
    }
    gQueue = gDevice->newCommandQueue();
    if (!gQueue)
    {
        NSLog(@"[Metal][ERROR] newCommandQueue failed");
        return;
    }

    CAMetalLayer* nativeLayer = (CAMetalLayer*)self.metalView.layer;
    nativeLayer.contentsScale = [UIScreen mainScreen].scale;
    gLayer = reinterpret_cast<CA::MetalLayer*>((__bridge void*)nativeLayer);
    gLayer->setDevice(gDevice);
    gLayer->setPixelFormat(MTL::PixelFormatBGRA8Unorm);
    gLayer->setFramebufferOnly(false);

    rt_load_library({.backend = RT_METAL, .metal = {.device = gDevice, .queue = gQueue}});

    self.displayLink = [CADisplayLink displayLinkWithTarget:self selector:@selector(renderFrame)];
    [self.displayLink addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}

- (void)viewDidLayoutSubviews
{
    [super viewDidLayoutSubviews];
    CGSize size = self.view.bounds.size;
    CGFloat scale = [UIScreen mainScreen].scale;
    self.metalView.frame = self.view.bounds;
    CAMetalLayer* nativeLayer = (CAMetalLayer*)self.metalView.layer;
    nativeLayer.contentsScale = scale;
    if (gLayer)
    {
        CGSize drawableSize = {(CGFloat)(size.width * scale), (CGFloat)(size.height * scale)};
        gLayer->setDrawableSize(drawableSize);
    }
}

- (void)renderFrame
{
    if (!gLayer || !gDevice || !gQueue) return;
    CGSize size = self.metalView.bounds.size;
    CGFloat scale = [UIScreen mainScreen].scale;
    uint32_t width = (uint32_t)(size.width * scale);
    uint32_t height = (uint32_t)(size.height * scale);
    if (width < 1 || height < 1) return;
    frame(width, height);
}

- (void)dealloc
{
    if (self.displayLink)
    {
        [self.displayLink invalidate];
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

@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@property (strong, nonatomic) UIWindow* window;
@end

@implementation AppDelegate

- (BOOL)application:(UIApplication*)application didFinishLaunchingWithOptions:(NSDictionary*)launchOptions
{
    self.window = [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
    self.window.rootViewController = [[OpenRTViewController alloc] init];
    [self.window makeKeyAndVisible];
    return YES;
}

@end

int main(int argc, char* argv[])
{
    @autoreleasepool
    {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([AppDelegate class]));
    }
}
