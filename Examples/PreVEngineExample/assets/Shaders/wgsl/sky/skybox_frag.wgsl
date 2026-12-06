@binding(2) @group(0) var cubeMap1Texture_0 : texture_cube<f32>;

@binding(3) @group(0) var cubeMap1Sampler_0 : sampler;

struct SkyboxFSParams_std140_0
{
    @align(16) fogColor_0 : vec4<f32>,
    @align(16) lowerLimit_0 : vec4<f32>,
    @align(16) upperLimit_0 : vec4<f32>,
};

@binding(1) @group(0) var<uniform> uboFS_0 : SkyboxFSParams_std140_0;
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

struct pixelOutput_0
{
    @location(0) output_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) textureCoord_0 : vec3<f32>,
};

@fragment
fn fragmentMain( _S2 : pixelInput_0, @builtin(position) position_0 : vec4<f32>) -> pixelOutput_0
{
    var _S3 : f32 = _S2.textureCoord_0.y;
    var _S4 : pixelOutput_0 = pixelOutput_0( EncodeColor_0(mix(vec4<f32>(uboFS_0.fogColor_0.xyz, 1.0f), (textureSample((cubeMap1Texture_0), (cubeMap1Sampler_0), (vec3<f32>(- _S2.textureCoord_0.x, _S3, _S2.textureCoord_0.z)))), vec4<f32>(clamp((_S3 - uboFS_0.lowerLimit_0.x) / (uboFS_0.upperLimit_0.x - uboFS_0.lowerLimit_0.x), 0.0f, 1.0f)))) );
    return _S4;
}

