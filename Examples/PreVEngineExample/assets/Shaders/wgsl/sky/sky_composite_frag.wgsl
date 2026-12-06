@binding(0) @group(0) var colorTex_0 : texture_2d<f32>;

@binding(1) @group(0) var colorSampler_0 : sampler;

@binding(2) @group(0) var depthTex_0 : texture_2d<f32>;

@binding(3) @group(0) var depthSampler_0 : sampler;

@id(0) override ENCODE_SRGB_0 : bool = false;

fn EncodeColor_0( color_0 : vec4<f32>) -> vec4<f32>
{
    if(!ENCODE_SRGB_0)
    {
        return color_0;
    }
    var _S1 : vec3<f32> = color_0.xyz;
    return vec4<f32>(select(vec3<f32>(1.0549999475479126f) * pow(_S1, vec3<f32>(0.4166666567325592f)) - vec3<f32>(0.05499999970197678f), _S1 * vec3<f32>(12.92000007629394531f), _S1 <= vec3<f32>(0.00313080009073019f)), color_0.w);
}

struct FragmentOutput_0
{
    @location(0) color_1 : vec4<f32>,
    @builtin(frag_depth) depth_0 : f32,
};

struct pixelInput_0
{
    @location(0) textureCoord_0 : vec2<f32>,
};

@fragment
fn fragmentMain( _S2 : pixelInput_0, @builtin(position) position_0 : vec4<f32>) -> FragmentOutput_0
{
    var output_0 : FragmentOutput_0;
    var _S3 : vec4<f32> = (textureSample((colorTex_0), (colorSampler_0), (_S2.textureCoord_0)));
    output_0.depth_0 = clamp((textureSample((depthTex_0), (depthSampler_0), (_S2.textureCoord_0))).x, 0.0f, 1.0f);
    output_0.color_1 = EncodeColor_0(_S3);
    return output_0;
}

