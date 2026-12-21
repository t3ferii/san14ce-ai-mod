// 포위점령 도우미 픽셀 셰이더(encircle1218). 정점 셰이더는 route_display.hlsl의 vs_main을 그대로 쓴다.
// uv.x < 0 = 단색. 아니면 알파를 미리 곱한 그림(창, 둥근 단추, 이름표, 테두리의 번진 부분)을 투명도까지 섞는다.
// 만들기: fxc /T ps_4_0 /E ps_main /Vn encircle_ps /Fh src/encircle_ps.h src/encircle.hlsl
Texture2D<float4> picture : register(t0);
SamplerState picked : register(s0);
struct Vertex {float4 position:SV_POSITION;float4 colour:COLOR0;float2 uv:TEXCOORD0;};
float4 ps_main(Vertex v):SV_TARGET {
    if(v.uv.x<0)return float4(v.colour.rgb*v.colour.a,v.colour.a);
    return picture.SampleLevel(picked,v.uv,0)*float4(v.colour.rgb*v.colour.a,v.colour.a);
}
