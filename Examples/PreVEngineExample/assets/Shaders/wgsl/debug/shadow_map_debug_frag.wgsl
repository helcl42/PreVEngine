struct PushConsts_std430_0
{
    @align(4) cascadeIndex_0 : u32,
    @align(4) nearClippingPlane_0 : f32,
    @align(4) farClippingPlane_0 : f32,
};

var<uniform> pushConsts_0 : PushConsts_std430_0;
@binding(0) @group(0) var depthTexture_0 : texture_2d_array<f32>;

@binding(1) @group(0) var depthSampler_0 : sampler;

@id(0) override ENCODE_SRGB_0 : bool = false;

fn LinearizeDepth_0( near_0 : f32,  far_0 : f32,  depth_0 : f32) -> f32
{
    return 2.0f * near_0 / (far_0 + near_0 - depth_0 * (far_0 - near_0));
}

fn EncodeColor_0( color_0 : vec4<f32>) -> vec4<f32>
{
    if(!ENCODE_SRGB_0)
    {
        return color_0;
    }
    var _S1 : vec3<f32> = color_0.xyz;
    return vec4<f32>(select(vec3<f32>(1.0549999475479126f) * pow(_S1, vec3<f32>(0.4166666567325592f)) - vec3<f32>(0.05499999970197678f), _S1 * vec3<f32>(12.92000007629394531f), _S1 <= vec3<f32>(0.00313080009073019f)), color_0.w);
}

struct pixelOutput_0
{
    @location(0) output_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) textureCoord_0 : vec2<f32>,
};

@fragment
fn fragmentMain( _S2 : pixelInput_0, @builtin(position) position_0 : vec4<f32>) -> pixelOutput_0
{
    var _S3 : vec3<f32> = vec3<f32>(_S2.textureCoord_0, f32(pushConsts_0.cascadeIndex_0));
    var value_0 : f32 = 1.0f - LinearizeDepth_0(pushConsts_0.nearClippingPlane_0, pushConsts_0.farClippingPlane_0, (textureSample((depthTexture_0), (depthSampler_0), ((_S3)).xy, i32(((_S3)).z))).x);
    var _S4 : pixelOutput_0 = pixelOutput_0( EncodeColor_0(vec4<f32>(value_0, value_0, value_0, 1.0f)) );
    return _S4;
}

