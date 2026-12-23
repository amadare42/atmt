// The shaders of text_prefilter.cpp. Compiled ahead of time into text_prefilter_shaders.h: run
// tools/gen_shaders.py after a change.
Texture2D<float4> src : register(t0);
cbuffer Params : register(b0) {
    float2 origin;   // texel coordinate at the quad's corner
    float2 shrink;   // texels per pixel
    float2 corner;   // the corner's pixel fraction
    float weight;
    float unused;
};
void vs(uint id : SV_VertexID, out float4 pos : SV_Position) {
    float2 uv = float2((id << 1) & 2, id & 2);
    pos = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1);
}
float lanczos2(float x) {
    x = abs(x);
    if (x >= 2) return 0;
    if (x < 1e-4) return 1;
    float px = 3.14159265 * x;
    return 2 * sin(px) * sin(px * 0.5) / (px * px);
}
float4 ps(float4 pos : SV_Position) : SV_Target {
    uint w, h;
    src.GetDimensions(w, h);
    // The screen pixel this texel falls in, and that pixel's centre in texels.
    float2 pixel = floor((pos.xy - origin) / shrink + corner);
    float2 centre = origin + (pixel + 0.5 - corner) * shrink;
    float2 reach = shrink * 2;
    int2 lo = max(int2(floor(centre - reach)), 0);
    int2 hi = min(int2(ceil(centre + reach)), int2(w, h));
    float3 rgb = 0;
    float a = 0;
    float total = 0;
    for (int y = lo.y; y < hi.y; ++y) {
        float wy = lanczos2((y + 0.5 - centre.y) / shrink.y);
        for (int x = lo.x; x < hi.x; ++x) {
            float k = wy * lanczos2((x + 0.5 - centre.x) / shrink.x);
            float4 t = src.Load(int3(x, y, 0));
            rgb += t.rgb * t.a * k;
            a += t.a * k;
            total += k;
        }
    }
    float coverage = saturate(a / max(total, 1e-4));
    coverage = 1 - pow(1 - coverage, weight);   // stem darkening
    return float4(a > 1e-4 ? saturate(rgb / a) : 0, coverage);
}
