// 경로선·소요일 표시 (2026-12-10 hl1210-12/13). CPU가 클립 좌표를 계산한다.
// uv.x < 0 = 단색(선): 색 × 알파를 미리 곱해 낸다. 아니면 t0 글자판(불투명 상자)을 색 알파만큼 섞는다.
Texture2D<float4> labels : register(t0);
SamplerState linear_clamp : register(s0);
struct Vertex {float4 position:SV_POSITION;float4 colour:COLOR0;float2 uv:TEXCOORD0;};
Vertex vs_main(float4 position:POSITION,float4 colour:COLOR0,float2 uv:TEXCOORD0) {
    Vertex v;v.position=position;v.colour=colour;v.uv=uv;return v;
}
float4 ps_main(Vertex v):SV_TARGET {
    if(v.uv.x<0)return float4(v.colour.rgb*v.colour.a,v.colour.a);
    float4 t=labels.Sample(linear_clamp,v.uv);
    return float4(t.rgb*v.colour.a,v.colour.a);
}
