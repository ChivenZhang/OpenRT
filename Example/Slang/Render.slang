struct VSIn
{
    float3 in_vertex : TEXCOORD0;
    float3 in_normal : TEXCOORD1;
    float2 in_uv : TEXCOORD2;
};

struct VSOut
{
    float4 position : SV_Position;
    float3 vertex : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

struct Frame
{
    float4x4 projView;
    float4x4 meshMat;
};

[[vk::binding(3, 0)]]
ConstantBuffer<Frame> frame : register(b3);

#ifdef OPENRT_OPENGL
Sampler2D texture0;
#else
[[vk::binding(0, 0)]]
Texture2D texture0 : register(t0);
[[vk::binding(1, 0)]]
SamplerState sampler0 : register(s1);
#endif

[shader("vertex")]
VSOut vertexMain(VSIn input)
{
    VSOut output;
    output.vertex = mul(frame.meshMat, float4(input.in_vertex, 1.0)).xyz;
    output.normal = mul(frame.meshMat, float4(input.in_normal, 0.0)).xyz;
    output.uv = input.in_uv;
    output.position = mul(frame.projView, float4(output.vertex, 1.0));
    return output;
}

static const float3 LIGHT_POSITION = float3(5.0, 5.0, 5.0);
static const float3 LIGHT_COLOR = float3(1.0, 0.98, 0.94);
static const float LIGHT_INTENSITY = 1.5;
static const float3 AMBIENT_COLOR = float3(0.1, 0.1, 0.1);
static const float3 DIFFUSE_COLOR = float3(1.0, 1.0, 1.0);
static const float3 SPECULAR_COLOR = float3(0.5, 0.5, 0.5);
static const float SHININESS = 32.0;
static const float3 CAMERA_POSITION = float3(0.0, 0.0, 10.0);

[shader("fragment")]
float4 fragmentMain(VSOut input) : SV_Target0
{
    float3 N = normalize(input.normal);
    float3 L = normalize(LIGHT_POSITION - input.vertex);
    float3 V = normalize(CAMERA_POSITION - input.vertex);
    float3 H = normalize(L + V);
    float3 ambient = AMBIENT_COLOR;
    float diff = max(dot(N, L), 0.0);
#ifdef OPENRT_OPENGL
    float3 sampled = texture0.Sample(input.uv).rgb;
#else
    float3 sampled = texture0.Sample(sampler0, input.uv).rgb;
#endif
    float3 diffuse = diff * DIFFUSE_COLOR * sampled;
    float spec = pow(max(dot(N, H), 0.0), SHININESS);
    float3 specular = spec * SPECULAR_COLOR;
    float3 result = ambient + LIGHT_INTENSITY * LIGHT_COLOR * (diffuse + specular);
    return float4(result, 1.0);
}
