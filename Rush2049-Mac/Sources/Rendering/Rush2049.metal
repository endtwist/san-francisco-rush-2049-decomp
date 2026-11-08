#include <metal_stdlib>
using namespace metal;

// MARK: - Structures

struct Vertex {
    float3 position [[attribute(0)]];
    float3 normal [[attribute(1)]];
    float2 texCoord [[attribute(2)]];
    float4 color [[attribute(3)]];
};

struct Uniforms {
    float4x4 viewMatrix;
    float4x4 projectionMatrix;
    float4x4 viewProjectionMatrix;
    float time;
    float3 padding;
};

struct VertexOut {
    float4 position [[position]];
    float3 worldPosition;
    float3 normal;
    float2 texCoord;
    float4 color;
};

// MARK: - Vertex Shader

vertex VertexOut vertex_main(
    uint vertexID [[vertex_id]],
    constant Vertex* vertices [[buffer(0)]],
    constant Uniforms& uniforms [[buffer(1)]]
) {
    Vertex in = vertices[vertexID];
    
    VertexOut out;
    
    // Simple transformation (no model matrix for now)
    float4 worldPos = float4(in.position, 1.0);
    out.worldPosition = worldPos.xyz;
    
    // Transform to clip space
    out.position = uniforms.viewProjectionMatrix * worldPos;
    
    // Pass through other attributes
    out.normal = in.normal;
    out.texCoord = in.texCoord;
    out.color = in.color;
    
    return out;
}

// MARK: - Fragment Shader

fragment float4 fragment_main(
    VertexOut in [[stage_in]]
) {
    // Simple lighting
    float3 lightDir = normalize(float3(0.5, 1.0, 0.3));
    float3 normal = normalize(in.normal);
    
    // Diffuse lighting
    float diffuse = max(dot(normal, lightDir), 0.0);
    
    // Ambient light
    float ambient = 0.3;
    
    // Final color
    float3 finalColor = in.color.rgb * (diffuse + ambient);
    
    return float4(finalColor, in.color.a);
}

// MARK: - Textured fragment (N64-style: texture × vertex color, lighting baked in vertex colors)

fragment float4 fragment_textured(
    VertexOut in [[stage_in]],
    texture2d<float> albedoTexture [[texture(0)]],
    sampler texSampler [[sampler(0)]]
) {
    float4 texColor = albedoTexture.sample(texSampler, in.texCoord);
    // N64 combiner: texture * vertex color (vertex colors carry baked lighting)
    float3 finalColor = texColor.rgb * in.color.rgb;
    return float4(finalColor, texColor.a * in.color.a);
}

// MARK: - Post-processing (future)

// TODO: Add bloom, motion blur, chromatic aberration
// TODO: Add CRT scanline effect for retro feel
// TODO: Add speed lines when going fast
