@binding(2) @group(0) var colorTexture_0 : texture_2d<f32>;

@binding(3) @group(0) var colorSampler_0 : sampler;

struct ParticleFSParams_std140_0
{
    @align(16) color_0 : vec4<f32>,
};

@binding(1) @group(0) var<uniform> uboFS_0 : ParticleFSParams_std140_0;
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
    @location(0) currentStageTextureCoord_0 : vec2<f32>,
    @location(1) nextStageTextureCoord_0 : vec2<f32>,
    @location(2) currentNextStageBlendFactor_0 : f32,
};

@fragment
fn fragmentMain( _S2 : pixelInput_0, @builtin(position) position_0 : vec4<f32>) -> pixelOutput_0
{
    var _S3 : pixelOutput_0 = pixelOutput_0( EncodeColor_0(uboFS_0.color_0 * mix((textureSample((colorTexture_0), (colorSampler_0), (_S2.currentStageTextureCoord_0))), (textureSample((colorTexture_0), (colorSampler_0), (_S2.nextStageTextureCoord_0))), vec4<f32>(_S2.currentNextStageBlendFactor_0))) );
    return _S3;
}

