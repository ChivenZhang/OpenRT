# Light Weight WebGPU-like RHI in C

#### 1 Support OpenGL backend
#### 2 Support Vulkan/DirectX/Metal/WGPU already
#### 3 Support VS+FS/TS+MS+FS/CS/Transfer pass

# Have a good day !

```c++
void frame(int width, int height)
{
    static auto layout = rt_create_layout({});
    static auto module = rt_create_module_render({
        .layout = layout,
        .vshader = {VS}, .fshader = {FS},
        .colors = {{.format = RT_TEXTURE_RGBA8UNORM,}},
        .vertex = {rt_vertex_vertex, rt_vertex_normal, rt_vertex_uv,},
    });
    static auto pass_color = rt_create_texture_color(width, height);
    {
        rt_pass_render_t pass = {.colors = {{.texture = pass_color.default_view, .clear = true,}},};
        rt_begin_render(pass);
        rt_bind_module_render(module);

        static auto mesh = rt_create_mesh_triangle(1);
        rt_draw_mesh(mesh);

        rt_end_render(pass);
    }

    present(width, height, pass_color);
    rt_submit();
}
```
<img src="Example/OpenGL/Default.png"/>
<img src="Example/OpenGL/Render.png"/>
<img src="Example/OpenGL/Meshlet.png"/>
