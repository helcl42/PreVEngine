// Color output module
module color_space;

// Set by a pipeline whose content is linear but whose target applies no sRGB curve
[vk::constant_id(0)] public const bool ENCODE_SRGB = false;

public float4 EncodeColor(float4 color)
{
    if (!ENCODE_SRGB) {
        return color;
    }
    const float3 encoded = select(color.rgb <= 0.0031308, color.rgb * 12.92, 1.055 * pow(color.rgb, 1.0 / 2.4) - 0.055);
    return float4(encoded, color.a);
}
