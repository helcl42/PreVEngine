struct FontFSParams_std140_0
{
    @align(16) color_0 : vec4<f32>,
    @align(16) width_0 : vec4<f32>,
    @align(16) edge_0 : vec4<f32>,
    @align(16) bias_0 : vec4<f32>,
    @align(16) hasEffect_0 : u32,
    @align(16) borderWidth_0 : vec4<f32>,
    @align(16) borderEdge_0 : vec4<f32>,
    @align(16) outlineColor_0 : vec4<f32>,
    @align(16) outlineOffset_0 : vec4<f32>,
};

@binding(1) @group(0) var<uniform> uboFS_0 : FontFSParams_std140_0;
@binding(2) @group(0) var alphaTexture_0 : texture_2d<f32>;

@binding(3) @group(0) var alphaSampler_0 : sampler;

@id(0) override ENCODE_SRGB_0 : bool = false;

fn EncodeColor_0( color_1 : vec4<f32>) -> vec4<f32>
{
    if(!ENCODE_SRGB_0)
    {
        return color_1;
    }
    var _S1 : vec3<f32> = color_1.xyz;
    return vec4<f32>(select(vec3<f32>(1.0549999475479126f) * pow(_S1, vec3<f32>(0.4166666567325592f)) - vec3<f32>(0.05499999970197678f), _S1 * vec3<f32>(12.92000007629394531f), _S1 <= vec3<f32>(0.00313080009073019f)), color_1.w);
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
    var _S3 : f32 = _S2.textureCoord_0.x;
    var _S4 : f32 = _S2.textureCoord_0.y;
    var alpha_0 : f32 = 1.0f - smoothstep(uboFS_0.width_0.x, uboFS_0.width_0.x + uboFS_0.edge_0.x, 1.0f - (textureSample((alphaTexture_0), (alphaSampler_0), (vec2<f32>(_S3 + uboFS_0.bias_0.x, _S4 + uboFS_0.bias_0.y)))).w);
    if((uboFS_0.hasEffect_0) != u32(0))
    {
        var overallAlpha_0 : f32 = alpha_0 + (1.0f - alpha_0) * (1.0f - smoothstep(uboFS_0.borderWidth_0.x, uboFS_0.borderWidth_0.x + uboFS_0.borderEdge_0.x, 1.0f - (textureSample((alphaTexture_0), (alphaSampler_0), (vec2<f32>(_S3, _S4) + uboFS_0.outlineOffset_0.xy))).w));
        var _S5 : pixelOutput_0 = pixelOutput_0( EncodeColor_0(vec4<f32>(mix(uboFS_0.outlineColor_0.xyz, uboFS_0.color_0.xyz, vec3<f32>((alpha_0 / overallAlpha_0))), overallAlpha_0 * uboFS_0.color_0.w)) );
        return _S5;
    }
    else
    {
        var _S6 : pixelOutput_0 = pixelOutput_0( EncodeColor_0(vec4<f32>(uboFS_0.color_0.xyz, alpha_0 * uboFS_0.color_0.w)) );
        return _S6;
    }
}

