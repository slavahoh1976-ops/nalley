// СОЗДАНО gen.py из шейдеров программы (index.html) — не править руками.
#pragma once
namespace ms { namespace fxgen {
struct Src { const char* key; const char* kind; const char* hlsl; };
inline const Src kSrc[] = {
  {"_copy", "post", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_tr", "post", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float4 h = H.SampleLevel(_H_sampler, u, 0.0f) * _35_P[0];
    o = max(c, h);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_br", "post", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 k = float2(_35_P[1], _35_P[2]);
    float2 param_1 = u + (k * (-1.0f).xx);
    float2 param_2 = u + (k * float2(1.0f, -1.0f));
    float2 param_3 = u + (k * float2(-1.0f, 1.0f));
    float2 param_4 = u + k;
    float4 s = (((tx(param_1) + tx(param_2)) + tx(param_3)) + tx(param_4)) * 0.25f;
    float4 s0 = (((H.SampleLevel(_H_sampler, u + (k * (-1.0f).xx), 0.0f) + H.SampleLevel(_H_sampler, u + (k * float2(1.0f, -1.0f)), 0.0f)) + H.SampleLevel(_H_sampler, u + (k * float2(-1.0f, 1.0f)), 0.0f)) + H.SampleLevel(_H_sampler, u + k, 0.0f)) * 0.25f;
    float3 cc = max((s.xyz * clamp(s.w, 0.0f, 1.0f)) - ((s0.xyz * clamp(s0.w, 0.0f, 1.0f)) * _35_P[3]), 0.0f.xxx);
    float l = max(cc.x, max(cc.y, cc.z));
    float th = _35_P[0];
    float kn = (th * 0.5f) + 9.9999997473787516355514526367188e-05f;
    float sf = clamp((l - th) + kn, 0.0f, 2.0f * kn);
    sf = (sf * sf) / (4.0f * kn);
    o = float4((cc * max(sf, l - th)) / max(l, 9.9999997473787516355514526367188e-05f).xxx, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_dn", "post", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 k = float2(_35_P[0], _35_P[1]);
    float2 param_1 = u + (k * (-1.0f).xx);
    float2 param_2 = u + (k * float2(1.0f, -1.0f));
    float2 param_3 = u + (k * float2(-1.0f, 1.0f));
    float2 param_4 = u + k;
    o = (((tx(param_1) + tx(param_2)) + tx(param_3)) + tx(param_4)) * 0.25f;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_bl", "post", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 k = float2(_35_P[0], _35_P[1]);
    float2 param_1 = u;
    float2 param_2 = u + (k * 1.3849999904632568359375f);
    float2 param_3 = u - (k * 1.3849999904632568359375f);
    float2 param_4 = u + (k * 3.23099994659423828125f);
    float2 param_5 = u - (k * 3.23099994659423828125f);
    o = ((tx(param_1) * 0.2269999980926513671875f) + ((tx(param_2) + tx(param_3)) * 0.3160000145435333251953125f)) + ((tx(param_4) + tx(param_5)) * 0.07029999792575836181640625f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_up", "post", R"FX(cbuffer UB : register(b0)
{
    float2 _153_R : packoffset(c0);
    float _153_t : packoffset(c0.z);
    float _153_B : packoffset(c0.w);
    float _153_Bi : packoffset(c1);
    float _153_ri : packoffset(c1.y);
    float _153_KC : packoffset(c1.z);
    float _153_P[8] : packoffset(c2);
    float4 _153_C0 : packoffset(c10);
    float4 _153_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

uint2 spvTextureSize(Texture2D<float4> Tex, uint Level, out uint Param)
{
    uint2 ret;
    Tex.GetDimensions(Level, ret.x, ret.y, Param);
    return ret;
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float3 tent(Texture2D<float4> S, SamplerState _S_sampler, float2 p)
{
    uint _37_dummy_parameter;
    float2 e = 1.0f.xx / float2(int2(spvTextureSize(S, uint(0), _37_dummy_parameter)));
    float3 _138 = ((((S.SampleLevel(_S_sampler, p + float2(-e.x, -e.y), 0.0f).xyz + S.SampleLevel(_S_sampler, p + float2(e.x, -e.y), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(-e.x, e.y), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(e.x, e.y), 0.0f).xyz) + ((((S.SampleLevel(_S_sampler, p + float2(0.0f, -e.y), 0.0f).xyz + S.SampleLevel(_S_sampler, p + float2(0.0f, e.y), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(-e.x, 0.0f), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(e.x, 0.0f), 0.0f).xyz) * 2.0f)) + (S.SampleLevel(_S_sampler, p, 0.0f).xyz * 4.0f);
    return _138 / 16.0f.xxx;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _153_R;
    float asp = _153_R.x / _153_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    o = float4(c.xyz + (tent(H, _H_sampler, param_1) * 1.25f), 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_cloner", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _78_R : packoffset(c0);
    float _78_t : packoffset(c0.z);
    float _78_B : packoffset(c0.w);
    float _78_Bi : packoffset(c1);
    float _78_ri : packoffset(c1.y);
    float _78_KC : packoffset(c1.z);
    float _78_P[8] : packoffset(c2);
    float4 _78_C0 : packoffset(c10);
    float4 _78_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float2 u = uv;
    float asp = _78_R.x / _78_R.y;
    int n = int(clamp(_78_P[0], 1.0f, 16.0f));
    float rad = _78_P[1] / 100.0f;
    float sc = max(0.0199999995529651641845703125f, _78_P[2] / 100.0f);
    float sp = _78_P[3] / 100.0f;
    float4 acc = 0.0f.xxxx;
    for (int i = 15; i >= 0; i--)
    {
        if (i >= n)
        {
            continue;
        }
        float a = (((6.283185482025146484375f * float(i)) / float(n)) + (_78_t * sp)) + radians(_78_P[4]);
        float2 c = 0.5f.xx + (float2(cos(a) / asp, sin(a)) * rad);
        float2 q = ((u - c) / sc.xx) + 0.5f.xx;
        float2 param = q;
        float4 s = txc(param);
        acc = s + (acc * (1.0f - s.w));
    }
    o = acc;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_colorama", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _93_R : packoffset(c0);
    float _93_t : packoffset(c0.z);
    float _93_B : packoffset(c0.w);
    float _93_Bi : packoffset(c1);
    float _93_ri : packoffset(c1.y);
    float _93_KC : packoffset(c1.z);
    float _93_P[8] : packoffset(c2);
    float4 _93_C0 : packoffset(c10);
    float4 _93_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float3 hsv(float h)
{
    float3 k = abs((frac(h.xxx + float3(0.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx;
    return clamp(k, 0.0f.xxx, 1.0f.xxx);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float3 _68;
    if (c.w > 0.0f)
    {
        _68 = c.xyz / c.w.xxx;
    }
    else
    {
        _68 = 0.0f.xxx;
    }
    float3 rgb = _68;
    float l = dot(rgb, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
    float param_1 = ((l * _93_P[0]) + (_93_P[1] / 360.0f)) + ((_93_t * _93_P[2]) / 100.0f);
    float3 m = hsv(param_1);
    o = float4(lerp(rgb, m, (_93_P[3] / 100.0f).xxx) * c.w, c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_infzoom", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _81_R : packoffset(c0);
    float _81_t : packoffset(c0.z);
    float _81_B : packoffset(c0.w);
    float _81_Bi : packoffset(c1);
    float _81_ri : packoffset(c1.y);
    float _81_KC : packoffset(c1.z);
    float _81_P[8] : packoffset(c2);
    float4 _81_C0 : packoffset(c10);
    float4 _81_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float2 d = uv - 0.5f.xx;
    float z = frac((_81_t * _81_P[0]) / 100.0f);
    float2 dz = d * exp2(-z);
    float m = max(max(abs(dz.x), abs(dz.y)) * 2.0f, 9.9999997473787516355514526367188e-05f);
    float n = max(0.0f, floor(-log2(m)));
    float2 q = 0.5f.xx + (dz * exp2(n));
    float2 param = q;
    o = txc(param);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_lumakey", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _65_R : packoffset(c0);
    float _65_t : packoffset(c0.z);
    float _65_B : packoffset(c0.w);
    float _65_Bi : packoffset(c1);
    float _65_ri : packoffset(c1.y);
    float _65_KC : packoffset(c1.z);
    float _65_P[8] : packoffset(c2);
    float4 _65_C0 : packoffset(c10);
    float4 _65_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float3 _41;
    if (c.w > 0.0f)
    {
        _41 = c.xyz / c.w.xxx;
    }
    else
    {
        _41 = 0.0f.xxx;
    }
    float3 rgb = _41;
    float l = dot(rgb, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
    float th = _65_P[0] / 100.0f;
    float sf = max(0.001000000047497451305389404296875f, _65_P[1] / 100.0f);
    float k = smoothstep(th - sf, th + sf, l);
    if (_65_P[2] > 0.5f)
    {
        k = 1.0f - k;
    }
    o = c * k;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_mirrorquad", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _76_R : packoffset(c0);
    float _76_t : packoffset(c0.z);
    float _76_B : packoffset(c0.w);
    float _76_Bi : packoffset(c1);
    float _76_ri : packoffset(c1.y);
    float _76_KC : packoffset(c1.z);
    float _76_P[8] : packoffset(c2);
    float4 _76_C0 : packoffset(c10);
    float4 _76_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float2 c = 0.5f.xx + (float2(_76_P[0], _76_P[1]) / 200.0f.xx);
    float2 d = abs(uv - c);
    float2 q = 0.5f.xx + (d * (100.0f / max(1.0f, _76_P[2])));
    float2 param = q;
    o = txc(param);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_polarkal", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _74_R : packoffset(c0);
    float _74_t : packoffset(c0.z);
    float _74_B : packoffset(c0.w);
    float _74_Bi : packoffset(c1);
    float _74_ri : packoffset(c1.y);
    float _74_KC : packoffset(c1.z);
    float _74_P[8] : packoffset(c2);
    float4 _74_C0 : packoffset(c10);
    float4 _74_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float asp = _74_R.x / _74_R.y;
    float2 d = (uv - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float a = (atan2(d.y, d.x) + radians(_74_P[1])) + ((_74_t * _74_P[3]) / 100.0f);
    float seg = 6.283185482025146484375f / max(2.0f, _74_P[0]);
    a = abs(mod(a, seg) - (seg * 0.5f));
    float2 q = 0.5f.xx + (float2(cos(a) / asp, sin(a)) * (r * (100.0f / max(1.0f, _74_P[2]))));
    float2 param = q;
    o = txc(param);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_transform2d", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _95_R : packoffset(c0);
    float _95_t : packoffset(c0.z);
    float _95_B : packoffset(c0.w);
    float _95_Bi : packoffset(c1);
    float _95_ri : packoffset(c1.y);
    float _95_KC : packoffset(c1.z);
    float _95_P[8] : packoffset(c2);
    float4 _95_C0 : packoffset(c10);
    float4 _95_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _38 = p.x < 0.0f;
    bool _46;
    if (!_38)
    {
        _46 = p.y < 0.0f;
    }
    else
    {
        _46 = _38;
    }
    bool _54;
    if (!_46)
    {
        _54 = p.x > 1.0f;
    }
    else
    {
        _54 = _46;
    }
    bool _61;
    if (!_54)
    {
        _61 = p.y > 1.0f;
    }
    else
    {
        _61 = _54;
    }
    float4 _63;
    if (_61)
    {
        _63 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _63 = tx(param);
    }
    return _63;
}

void frag_main()
{
    float asp = _95_R.x / _95_R.y;
    float2 d = ((uv - 0.5f.xx) - (float2(_95_P[0], _95_P[1]) / 100.0f.xx)) * float2(asp, 1.0f);
    float param = -radians(_95_P[3]);
    d = mul(d, rot(param));
    float2 s = max(0.001000000047497451305389404296875f.xx, float2(_95_P[2] * _95_P[4], _95_P[2] * _95_P[5]) / 10000.0f.xx);
    float2 q = 0.5f.xx + ((d / s) / float2(asp, 1.0f));
    float2 param_1 = q;
    o = txc(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_noise", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _53_R : packoffset(c0);
    float _53_t : packoffset(c0.z);
    float _53_B : packoffset(c0.w);
    float _53_Bi : packoffset(c1);
    float _53_ri : packoffset(c1.y);
    float _53_KC : packoffset(c1.z);
    float _53_P[8] : packoffset(c2);
    float4 _53_C0 : packoffset(c10);
    float4 _53_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float hash(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 cell = floor((uv * _53_R) / max(1.0f, _53_P[2]).xx);
    float f = floor(_53_t * 30.0f);
    float3 _86;
    if (_53_P[1] > 0.5f)
    {
        float2 param_1 = cell + f.xx;
        float2 param_2 = (cell + f.xx) + 17.299999237060546875f.xx;
        float2 param_3 = (cell + f.xx) + 41.700000762939453125f.xx;
        _86 = float3(hash(param_1), hash(param_2), hash(param_3));
    }
    else
    {
        float2 param_4 = cell + f.xx;
        _86 = hash(param_4).xxx;
    }
    float3 n = _86;
    float a = _53_P[0] / 100.0f;
    o = float4(lerp(c.xyz, n * max(c.w, a), a.xxx), max(c.w, a));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_dotscreen", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _56_R : packoffset(c0);
    float _56_t : packoffset(c0.z);
    float _56_B : packoffset(c0.w);
    float _56_Bi : packoffset(c1);
    float _56_ri : packoffset(c1.y);
    float _56_KC : packoffset(c1.z);
    float _56_P[8] : packoffset(c2);
    float4 _56_C0 : packoffset(c10);
    float4 _56_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 p = uv * _56_R;
    float s = max(2.0f, _56_P[0]);
    float param = radians(_56_P[1]);
    float2 r = mul(p, rot(param));
    float2 cell = (floor(r / s.xx) * s) + (s * 0.5f).xx;
    float param_1 = radians(_56_P[1]);
    float2 cp = mul(cell, transpose(rot(param_1)));
    float2 param_2 = cp / _56_R;
    float4 c = tx(param_2);
    float3 _117;
    if (c.w > 0.0f)
    {
        _117 = c.xyz / c.w.xxx;
    }
    else
    {
        _117 = 0.0f.xxx;
    }
    float3 rgb = _117;
    float l = dot(rgb, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
    float d = length(r - cell) / (s * 0.5f);
    float k = 1.0f - smoothstep(sqrt(l) - 0.07999999821186065673828125f, sqrt(l) + 0.07999999821186065673828125f, d);
    bool3 _163 = (_56_P[2] > 0.5f).xxx;
    float3 col = float3(_163.x ? rgb.x : 1.0f.xxx.x, _163.y ? rgb.y : 1.0f.xxx.y, _163.z ? rgb.z : 1.0f.xxx.z);
    o = float4((col * k) * c.w, c.w * k);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_plane3d", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _137_R : packoffset(c0);
    float _137_t : packoffset(c0.z);
    float _137_B : packoffset(c0.w);
    float _137_Bi : packoffset(c1);
    float _137_ri : packoffset(c1.y);
    float _137_KC : packoffset(c1.z);
    float _137_P[8] : packoffset(c2);
    float4 _137_C0 : packoffset(c10);
    float4 _137_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float3x3 rz(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float3x3(float3(c, s, 0.0f), float3(-s, c, 0.0f), float3(0.0f, 0.0f, 1.0f));
}

float3x3 ry(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float3x3(float3(c, 0.0f, -s), float3(0.0f, 1.0f, 0.0f), float3(s, 0.0f, c));
}

float3x3 rx(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float3x3(float3(1.0f, 0.0f, 0.0f), float3(0.0f, c, s), float3(0.0f, -s, c));
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _45 = p.x < 0.0f;
    bool _53;
    if (!_45)
    {
        _53 = p.y < 0.0f;
    }
    else
    {
        _53 = _45;
    }
    bool _61;
    if (!_53)
    {
        _61 = p.x > 1.0f;
    }
    else
    {
        _61 = _53;
    }
    bool _68;
    if (!_61)
    {
        _68 = p.y > 1.0f;
    }
    else
    {
        _68 = _61;
    }
    float4 _70;
    if (_68)
    {
        _70 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _70 = tx(param);
    }
    return _70;
}

void frag_main()
{
    float asp = _137_R.x / _137_R.y;
    float2 p = (uv - 0.5f.xx) * float2(asp, 1.0f);
    float f = 1.60000002384185791015625f;
    float3 ro = float3(0.0f, 0.0f, (-f) * max(0.100000001490116119384765625f, _137_P[3] / 100.0f));
    float3 rd = normalize(float3(p, f));
    float param = radians(_137_P[2]) + ((_137_t * _137_P[5]) / 100.0f);
    float param_1 = radians(_137_P[1]);
    float param_2 = radians(_137_P[0]);
    float3x3 M = mul(rx(param_2), mul(ry(param_1), rz(param)));
    float3 n = mul(float3(0.0f, 0.0f, 1.0f), M);
    float dn = dot(n, rd);
    if (abs(dn) < 9.9999997473787516355514526367188e-06f)
    {
        o = 0.0f.xxxx;
        return;
    }
    float h = (-dot(n, ro)) / dn;
    if (h <= 0.0f)
    {
        o = 0.0f.xxxx;
        return;
    }
    float3 hit = ro + (rd * h);
    float3 l = mul(hit, transpose(M));
    float2 q = 0.5f.xx + ((l.xy / float2(asp, 1.0f)) * (f / f));
    if (_137_P[4] > 0.5f)
    {
        q = frac(q);
    }
    float2 param_3 = q;
    o = txc(param_3) * clamp(abs(dn) * 1.39999997615814208984375f, 0.3499999940395355224609375f, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_cylinder", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _53_R : packoffset(c0);
    float _53_t : packoffset(c0.z);
    float _53_B : packoffset(c0.w);
    float _53_Bi : packoffset(c1);
    float _53_ri : packoffset(c1.y);
    float _53_KC : packoffset(c1.z);
    float _53_P[8] : packoffset(c2);
    float4 _53_C0 : packoffset(c10);
    float4 _53_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float asp = _53_R.x / _53_R.y;
    float2 p = (uv - 0.5f.xx) * float2(asp, 1.0f);
    float param = radians(_53_P[3]);
    p = mul(p, rot(param));
    float r = (max(0.0500000007450580596923828125f, _53_P[2] / 100.0f) * 0.5f) * asp;
    if (abs(p.x) >= r)
    {
        o = 0.0f.xxxx;
        return;
    }
    float th = asin(p.x / r);
    float ang = radians(_53_P[1]) + ((((_53_t * _53_P[0]) / 100.0f) * 2.0f) * 3.1415927410125732421875f);
    float2 q = float2(frac(0.5f + (((th + ang) / 6.283185482025146484375f) * _53_P[4])), p.y + 0.5f);
    bool _146 = q.y < 0.0f;
    bool _153;
    if (!_146)
    {
        _153 = q.y > 1.0f;
    }
    else
    {
        _153 = _146;
    }
    if (_153)
    {
        o = 0.0f.xxxx;
        return;
    }
    float2 param_1 = q;
    o = tx(param_1) * (0.449999988079071044921875f + (0.550000011920928955078125f * cos(th)));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_stingy", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _31_R : packoffset(c0);
    float _31_t : packoffset(c0.z);
    float _31_B : packoffset(c0.w);
    float _31_Bi : packoffset(c1);
    float _31_ri : packoffset(c1.y);
    float _31_KC : packoffset(c1.z);
    float _31_P[8] : packoffset(c2);
    float4 _31_C0 : packoffset(c10);
    float4 _31_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float asp = _31_R.x / _31_R.y;
    float2 d = (uv - 0.5f.xx) * float2(asp, 1.0f);
    float a = atan2(d.y, d.x);
    float r = length(d);
    float R0 = max(0.0500000007450580596923828125f, _31_P[0] / 100.0f) * 0.4000000059604644775390625f;
    float sp = pow(abs(sin(((a * max(1.0f, _31_P[1])) * 0.5f) + (((_31_t * _31_P[3]) / 100.0f) * 2.0f))), max(1.0f, 12.0f - (_31_P[2] / 10.0f)));
    float Rr = R0 * (1.0f + ((sp * _31_P[2]) / 100.0f));
    if (r > Rr)
    {
        o = 0.0f.xxxx;
        return;
    }
    float z = sqrt(max(0.0f, 1.0f - ((r / Rr) * (r / Rr))));
    float2 n = d / Rr.xx;
    float lon = atan2(n.x, z) + ((_31_t * _31_P[4]) / 100.0f);
    float lat = asin(clamp(n.y, -1.0f, 1.0f));
    float2 q = float2(frac((lon / 6.283185482025146484375f) + 0.5f), (lat / 3.1415927410125732421875f) + 0.5f);
    float2 param = q;
    o = tx(param) * (0.3499999940395355224609375f + (0.64999997615814208984375f * z));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_torus", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _100_R : packoffset(c0);
    float _100_t : packoffset(c0.z);
    float _100_B : packoffset(c0.w);
    float _100_Bi : packoffset(c1);
    float _100_ri : packoffset(c1.y);
    float _100_KC : packoffset(c1.z);
    float _100_P[8] : packoffset(c2);
    float4 _100_C0 : packoffset(c10);
    float4 _100_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float3x3 rym(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float3x3(float3(c, 0.0f, -s), float3(0.0f, 1.0f, 0.0f), float3(s, 0.0f, c));
}

float3x3 rxm(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float3x3(float3(1.0f, 0.0f, 0.0f), float3(0.0f, c, s), float3(0.0f, -s, c));
}

float sdT(float3 p, float2 tt)
{
    float2 q = float2(length(p.xz) - tt.x, p.y);
    return length(q) - tt.y;
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float asp = _100_R.x / _100_R.y;
    float2 p = (uv - 0.5f.xx) * float2(asp, 1.0f);
    float3 ro = float3(0.0f, 0.0f, -3.0f);
    float3 rd = normalize(float3(p, 1.5f));
    float param = ((_100_t * _100_P[1]) / 100.0f) * 2.0f;
    float param_1 = radians(_100_P[0]);
    float3x3 M = mul(rxm(param_1), rym(param));
    float3x3 Mi = transpose(M);
    float2 tt = float2(1.0f, max(0.0500000007450580596923828125f, _100_P[2] / 100.0f));
    float dist = 0.0f;
    bool hit = false;
    float3 q;
    for (int i = 0; i < 80; i++)
    {
        q = mul(ro + (rd * dist), Mi);
        float3 param_2 = q;
        float2 param_3 = tt;
        float h = sdT(param_2, param_3);
        if (h < 0.00200000009499490261077880859375f)
        {
            hit = true;
            break;
        }
        dist += h;
        if (dist > 8.0f)
        {
            break;
        }
    }
    if (!hit)
    {
        o = 0.0f.xxxx;
        return;
    }
    float U = (atan2(q.z, q.x) / 6.283185482025146484375f) + 0.5f;
    float2 rq = float2(length(q.xz) - tt.x, q.y);
    float V = (atan2(rq.y, rq.x) / 6.283185482025146484375f) + 0.5f;
    float3 e = float3(0.00200000009499490261077880859375f, 0.0f, 0.0f);
    float3 param_4 = q + e.xyy;
    float2 param_5 = tt;
    float3 param_6 = q - e.xyy;
    float2 param_7 = tt;
    float3 param_8 = q + e.yxy;
    float2 param_9 = tt;
    float3 param_10 = q - e.yxy;
    float2 param_11 = tt;
    float3 param_12 = q + e.yyx;
    float2 param_13 = tt;
    float3 param_14 = q - e.yyx;
    float2 param_15 = tt;
    float3 nn = normalize(float3(sdT(param_4, param_5) - sdT(param_6, param_7), sdT(param_8, param_9) - sdT(param_10, param_11), sdT(param_12, param_13) - sdT(param_14, param_15)));
    float lt = 0.3499999940395355224609375f + (0.64999997615814208984375f * max(0.0f, dot(mul(nn, M), float3(-0.33686077594757080078125f, 0.4210759699344635009765625f, -0.842151939868927001953125f))));
    float2 param_16 = float2(frac(U * _100_P[3]), V);
    o = tx(param_16) * lt;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_terrain", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _69_R : packoffset(c0);
    float _69_t : packoffset(c0.z);
    float _69_B : packoffset(c0.w);
    float _69_Bi : packoffset(c1);
    float _69_ri : packoffset(c1.y);
    float _69_KC : packoffset(c1.z);
    float _69_P[8] : packoffset(c2);
    float4 _69_C0 : packoffset(c10);
    float4 _69_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float hgt(float2 q)
{
    float2 param = frac(q);
    float4 c = tx(param);
    float3 _44;
    if (c.w > 0.0f)
    {
        _44 = c.xyz / c.w.xxx;
    }
    else
    {
        _44 = 0.0f.xxx;
    }
    float3 rgb = _44;
    return dot(rgb, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float asp = _69_R.x / _69_R.y;
    float2 p = (uv - 0.5f.xx) * float2(asp, 1.0f);
    float camH = 0.60000002384185791015625f + ((_69_P[1] / 100.0f) * 0.60000002384185791015625f);
    float tilt = radians(_69_P[2]);
    float3 ro = float3(0.0f, camH, ((_69_t * _69_P[3]) / 100.0f) * 0.300000011920928955078125f);
    float3 rd = normalize(float3(p.x, (p.y * cos(tilt)) - (sin(tilt) * 1.2000000476837158203125f), (1.2000000476837158203125f * cos(tilt)) + (p.y * sin(tilt))));
    float amp = (_69_P[0] / 100.0f) * 0.5f;
    float d = 0.0199999995529651641845703125f;
    for (int i = 0; i < 96; i++)
    {
        float3 x = ro + (rd * d);
        float2 g = float2((x.x * 0.5f) + 0.5f, x.z * 0.5f);
        float2 param = g;
        float h = hgt(param) * amp;
        if (x.y < h)
        {
            float2 param_1 = frac(g);
            float4 c = tx(param_1);
            float fog = exp((-d) * 0.3499999940395355224609375f);
            o = c * fog;
            return;
        }
        d += max(0.00999999977648258209228515625f, (x.y - h) * 0.3499999940395355224609375f);
        if (d > 12.0f)
        {
            break;
        }
    }
    o = 0.0f.xxxx;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x3_pagecurl", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _74_R : packoffset(c0);
    float _74_t : packoffset(c0.z);
    float _74_B : packoffset(c0.w);
    float _74_Bi : packoffset(c1);
    float _74_ri : packoffset(c1.y);
    float _74_KC : packoffset(c1.z);
    float _74_P[8] : packoffset(c2);
    float4 _74_C0 : packoffset(c10);
    float4 _74_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float asp = _74_R.x / _74_R.y;
    float2 p = uv * float2(asp, 1.0f);
    float ang = radians(_74_P[1]);
    float2 dir = float2(cos(ang), sin(ang));
    float prog = clamp(_74_P[0] / 100.0f, 0.0f, 1.0f);
    float len = (asp * abs(dir.x)) + abs(dir.y);
    float2 start = float2((dir.x < 0.0f) ? asp : 0.0f, float(dir.y < 0.0f));
    float rad = max(0.00999999977648258209228515625f, _74_P[2] / 100.0f) * 0.300000011920928955078125f;
    float pos = dot(p - start, dir) - (((len * (1.0f + (2.0f * rad))) * (1.0f - prog)) - rad);
    float4 c;
    if (pos > 0.0f)
    {
        c = 0.0f.xxxx;
    }
    else
    {
        if (pos > (-rad))
        {
            float a = asin(clamp((-pos) / rad, -1.0f, 1.0f));
            float back = rad * (3.1415927410125732421875f - a);
            float2 q2 = p - (dir * (pos + back));
            float2 q1 = p - (dir * ((pos + (rad * a)) - (-pos)));
            float2 param = q2 / float2(asp, 1.0f);
            float4 bk = txc(param);
            float4 _214;
            if (bk.w > 0.0f)
            {
                _214 = float4((bk.xyz * 0.60000002384185791015625f) + (0.25f * bk.w).xxx, bk.w);
            }
            else
            {
                float2 param_1 = p / float2(asp, 1.0f);
                _214 = txc(param_1) * (0.699999988079071044921875f + (0.300000011920928955078125f * ((-pos) / rad)));
            }
            c = _214;
        }
        else
        {
            float2 q2_1 = (p - (dir * (pos + (rad * 3.1415927410125732421875f)))) + ((dir * ((-pos) - rad)) * 0.0f);
            float2 param_2 = (p - (dir * ((2.0f * pos) + (rad * 3.1415927410125732421875f)))) / float2(asp, 1.0f);
            float4 bk_1 = txc(param_2);
            bool _285 = bk_1.w > 0.0f;
            bool _294;
            if (_285)
            {
                _294 = ((2.0f * pos) + (rad * 3.1415927410125732421875f)) < 0.0f;
            }
            else
            {
                _294 = _285;
            }
            float4 _295;
            if (_294)
            {
                _295 = float4((bk_1.xyz * 0.60000002384185791015625f) + (0.25f * bk_1.w).xxx, bk_1.w);
            }
            else
            {
                float2 param_3 = p / float2(asp, 1.0f);
                _295 = txc(param_3);
            }
            c = _295;
        }
    }
    o = c;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_trw", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _93_R : packoffset(c0);
    float _93_t : packoffset(c0.z);
    float _93_B : packoffset(c0.w);
    float _93_Bi : packoffset(c1);
    float _93_ri : packoffset(c1.y);
    float _93_KC : packoffset(c1.z);
    float _93_P[8] : packoffset(c2);
    float4 _93_C0 : packoffset(c10);
    float4 _93_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _41 = p.x < 0.0f;
    bool _49;
    if (!_41)
    {
        _49 = p.y < 0.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _57;
    if (!_49)
    {
        _57 = p.x > 1.0f;
    }
    else
    {
        _57 = _49;
    }
    bool _64;
    if (!_57)
    {
        _64 = p.y > 1.0f;
    }
    else
    {
        _64 = _57;
    }
    float4 _66;
    if (_64)
    {
        _66 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _66 = tx(param);
    }
    return _66;
}

float hash(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 cubeFace(float a)
{
    float A = _93_R.x / _93_R.y;
    float2 s = ((uv * 2.0f) - 1.0f.xx) * float2(A, 1.0f);
    float camD = 3.0f * A;
    float F = camD - A;
    float3 d = float3(s, F);
    float3 cam = float3(0.0f, 0.0f, -camD);
    float ca = cos(a);
    float sa = sin(a);
    float3 n = float3(-sa, 0.0f, -ca);
    float nd = dot(n, d);
    if (nd >= 0.0f)
    {
        return 0.0f.xxxx;
    }
    float tt = (A - dot(n, cam)) / nd;
    if (tt <= 0.0f)
    {
        return 0.0f.xxxx;
    }
    float3 p = cam + (d * tt);
    float u = (p.x * ca) - (p.z * sa);
    float v = p.y;
    bool _190 = abs(u) > A;
    bool _197;
    if (!_190)
    {
        _197 = abs(v) > 1.0f;
    }
    else
    {
        _197 = _190;
    }
    if (_197)
    {
        return 0.0f.xxxx;
    }
    float2 param = float2(((u / A) * 0.5f) + 0.5f, (v * 0.5f) + 0.5f);
    return txc(param);
}

void frag_main()
{
    float k = clamp(_93_P[0], 0.0f, 1.0f);
    int kind = int(_93_P[1] + 0.5f);
    bool inn = _93_P[2] > 0.5f;
    float2 param = uv;
    float4 c = txc(param);
    float A = _93_R.x / _93_R.y;
    if (kind == 12)
    {
        if (inn)
        {
            float2 d = (uv - 0.5f.xx) * 1.0f.xx;
            float r = length(d / 0.5f.xx) / 1.41419994831085205078125f;
            o = c * smoothstep(k + 0.0199999995529651641845703125f, k - 0.0199999995529651641845703125f, r);
        }
        else
        {
            o = c;
        }
        return;
    }
    if (kind == 13)
    {
        float2 param_1 = floor((uv * _93_R) / 2.0f.xx);
        float h = hash(param_1);
        float4 _295;
        if (inn)
        {
            _295 = c * step(h, k);
        }
        else
        {
            _295 = c * step(k, h);
        }
        o = _295;
        return;
    }
    if (kind == 14)
    {
        if (inn)
        {
            o = c * k;
            return;
        }
        float n = 1.0f + floor(k * 8.0f);
        float2 param_2 = frac(uv * n);
        o = txc(param_2) * (1.0f - k);
        return;
    }
    if (kind == 15)
    {
        float th = k * 1.5707962512969970703125f;
        float4 _349;
        if (inn)
        {
            float param_3 = th - 1.5707962512969970703125f;
            _349 = cubeFace(param_3);
        }
        else
        {
            float param_4 = th;
            _349 = cubeFace(param_4);
        }
        o = _349;
        return;
    }
    if (kind == 16)
    {
        float4 w = 1.0f.xxxx;
        if (inn)
        {
            float4 _374;
            if (k < 0.5f)
            {
                _374 = 0.0f.xxxx;
            }
            else
            {
                _374 = lerp(w, c, ((2.0f * k) - 1.0f).xxxx);
            }
            o = _374;
        }
        else
        {
            float4 _389;
            if (k < 0.5f)
            {
                _389 = lerp(c, w, (2.0f * k).xxxx);
            }
            else
            {
                _389 = 0.0f.xxxx;
            }
            o = _389;
        }
        return;
    }
    if (kind == 17)
    {
        float s = sin(3.141590118408203125f * k) * 0.0599999986588954925537109375f;
        float2 param_5 = uv + float2(s, 0.0f);
        float4 r_1 = txc(param_5);
        float2 param_6 = uv - float2(s, 0.0f);
        float4 b = txc(param_6);
        float4 m = float4(r_1.x, c.y, b.z, max(c.w, max(r_1.w, b.w)));
        float _446;
        if (inn)
        {
            _446 = k;
        }
        else
        {
            _446 = 1.0f - k;
        }
        o = m * _446;
        return;
    }
    if (kind == 18)
    {
        float st = floor(k * 14.0f);
        float2 param_7 = float2(st, 3.0f);
        float on = step(0.3499999940395355224609375f, hash(param_7));
        float2 param_8 = float2(st, 1.0f);
        float2 param_9 = float2(st, 2.0f);
        float2 off = (((float2(hash(param_8), hash(param_9)) - 0.5f.xx) * 0.25f) * sin(3.141590118408203125f * k)) * on;
        float2 param_10 = uv + off;
        float4 m_1 = txc(param_10);
        float4 _500;
        if (inn)
        {
            _500 = m_1 * step(0.5f, k);
        }
        else
        {
            _500 = m_1 * step(k, 0.5f);
        }
        o = _500;
        return;
    }
    if (kind == 19)
    {
        float px = max(1.0f, floor(lerp(1.0f, 64.0f, sin(3.141590118408203125f * k))));
        float2 q = ((floor((uv * _93_R) / px.xx) + 0.5f.xx) * px) / _93_R;
        float2 param_11 = q;
        float4 m_2 = txc(param_11);
        float4 _548;
        if (inn)
        {
            _548 = m_2 * step(0.5f, k);
        }
        else
        {
            _548 = m_2 * step(k, 0.5f);
        }
        o = _548;
        return;
    }
    if (kind == 20)
    {
        float2 param_12 = floor((uv * _93_R) / 2.0f.xx) + floor(k * 60.0f).xx;
        float nz = hash(param_12);
        float am = sin(3.141590118408203125f * k);
        float4 m_3 = lerp(c, float4(nz.xxx, 1.0f), am.xxxx);
        float4 _599;
        if (inn)
        {
            _599 = m_3 * step(0.5f, k);
        }
        else
        {
            _599 = m_3 * step(k, 0.5f);
        }
        o = _599;
        return;
    }
    o = c;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_chm", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _36_R : packoffset(c0);
    float _36_t : packoffset(c0.z);
    float _36_B : packoffset(c0.w);
    float _36_Bi : packoffset(c1);
    float _36_ri : packoffset(c1.y);
    float _36_KC : packoffset(c1.z);
    float _36_P[8] : packoffset(c2);
    float4 _36_C0 : packoffset(c10);
    float4 _36_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    if (_36_P[0] < 0.5f)
    {
        c.x = 0.0f;
    }
    if (_36_P[1] < 0.5f)
    {
        c.y = 0.0f;
    }
    if (_36_P[2] < 0.5f)
    {
        c.z = 0.0f;
    }
    if (_36_P[3] < 0.5f)
    {
        float3 _80;
        if (c.w > 0.001000000047497451305389404296875f)
        {
            _80 = c.xyz / c.w.xxx;
        }
        else
        {
            _80 = c.xyz;
        }
        c.x = _80.x;
        c.y = _80.y;
        c.z = _80.z;
        c.w = 1.0f;
    }
    o = c;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x5_radclone", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _98_R : packoffset(c0);
    float _98_t : packoffset(c0.z);
    float _98_B : packoffset(c0.w);
    float _98_Bi : packoffset(c1);
    float _98_ri : packoffset(c1.y);
    float _98_KC : packoffset(c1.z);
    float _98_P[8] : packoffset(c2);
    float4 _98_C0 : packoffset(c10);
    float4 _98_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _38 = p.x < 0.0f;
    bool _46;
    if (!_38)
    {
        _46 = p.y < 0.0f;
    }
    else
    {
        _46 = _38;
    }
    bool _54;
    if (!_46)
    {
        _54 = p.x > 1.0f;
    }
    else
    {
        _54 = _46;
    }
    bool _61;
    if (!_54)
    {
        _61 = p.y > 1.0f;
    }
    else
    {
        _61 = _54;
    }
    float4 _63;
    if (_61)
    {
        _63 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _63 = tx(param);
    }
    return _63;
}

void frag_main()
{
    float2 px = uv * _98_R;
    float2 c0 = _98_R * 0.5f;
    float mn = min(_98_R.x, _98_R.y);
    int n = int(clamp(_98_P[0], 1.0f, 32.0f));
    float rad = ((_98_P[1] / 100.0f) * mn) * 0.5f;
    float sc = max(0.0199999995529651641845703125f, _98_P[2] / 100.0f);
    float a0 = radians(_98_P[3]) + (radians(_98_P[5]) * _98_t);
    float4 acc = 0.0f.xxxx;
    for (int i = 0; i < 32; i++)
    {
        if (i >= n)
        {
            break;
        }
        float a = a0 + ((6.283185482025146484375f * float(i)) / float(n));
        float2 cc = c0 + (float2(cos(a), sin(a)) * rad);
        float2 d = px - cc;
        if (_98_P[4] > 0.5f)
        {
            float param = -(a - 1.5707962512969970703125f);
            d = mul(d, rot(param));
        }
        float2 q = (d / (_98_R * sc)) + 0.5f.xx;
        float2 param_1 = q;
        float4 s = txc(param_1);
        acc = s + (acc * (1.0f - s.w));
    }
    o = acc;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x5_shapemask", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _61_R : packoffset(c0);
    float _61_t : packoffset(c0.z);
    float _61_B : packoffset(c0.w);
    float _61_Bi : packoffset(c1);
    float _61_ri : packoffset(c1.y);
    float _61_KC : packoffset(c1.z);
    float _61_P[8] : packoffset(c2);
    float4 _61_C0 : packoffset(c10);
    float4 _61_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 px = uv * _61_R;
    float2 ce = (float2(_61_P[1], _61_P[2]) / 100.0f.xx) * _61_R;
    float2 hs = max(1.0f.xx, ((float2(_61_P[3], _61_P[4]) / 100.0f.xx) * _61_R) * 0.5f);
    float param_1 = radians(_61_P[5]);
    float2 d = mul(px - ce, rot(param_1));
    float2 q = d / hs;
    float _123;
    if (int(_61_P[0] + 0.5f) == 0)
    {
        _123 = length(q);
    }
    else
    {
        float _134;
        if (int(_61_P[0] + 0.5f) == 1)
        {
            _134 = max(abs(q.x), abs(q.y));
        }
        else
        {
            float _152;
            if (int(_61_P[0] + 0.5f) == 2)
            {
                _152 = abs(q.x) + abs(q.y);
            }
            else
            {
                _152 = max((abs(q.x) * 0.865999996662139892578125f) + (q.y * 0.5f), -q.y);
            }
            _134 = _152;
        }
        _123 = _134;
    }
    float k = _123;
    float f = max(0.0005000000237487256526947021484375f, _61_P[6] / 100.0f);
    float m = 1.0f - smoothstep(1.0f - f, 1.0f + (f * 0.001000000047497451305389404296875f), k);
    if (_61_P[7] > 0.5f)
    {
        m = 1.0f - m;
    }
    o = c * m;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x5_strokes", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _31_R : packoffset(c0);
    float _31_t : packoffset(c0.z);
    float _31_B : packoffset(c0.w);
    float _31_Bi : packoffset(c1);
    float _31_ri : packoffset(c1.y);
    float _31_KC : packoffset(c1.z);
    float _31_P[8] : packoffset(c2);
    float4 _31_C0 : packoffset(c10);
    float4 _31_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 e = max(1.0f, _31_P[0]).xx / _31_R;
    int k = 0;
    float l[9];
    for (int y = -1; y <= 1; y++)
    {
        for (int x = -1; x <= 1; x++)
        {
            float2 param = uv + (float2(float(x), float(y)) * e);
            float4 s = tx(param);
            int _84 = k;
            k = _84 + 1;
            l[_84] = dot(s.xyz, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f)) + (s.w * 0.25f);
        }
    }
    float gx = ((((l[2] + (2.0f * l[5])) + l[8]) - l[0]) - (2.0f * l[3])) - l[6];
    float gy = ((((l[6] + (2.0f * l[7])) + l[8]) - l[0]) - (2.0f * l[1])) - l[2];
    float g = length(float2(gx, gy));
    float th = _31_P[1] / 100.0f;
    float m = smoothstep(th, th + 0.07999999821186065673828125f, g);
    float4 ln = float4(_31_C0.xyz, 1.0f) * m;
    float2 param_1 = uv;
    float4 c = tx(param_1);
    float4 _190;
    if (_31_P[2] > 0.5f)
    {
        _190 = ln;
    }
    else
    {
        _190 = ln + (c * (1.0f - m));
    }
    o = _190;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},  // переходы-шейдеры слоя (эллипс, растворение, плитки, куб, белое, RGB, дёрганье, пиксели, помехи)
  {"x4_tint", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _93_R : packoffset(c0);
    float _93_t : packoffset(c0.z);
    float _93_B : packoffset(c0.w);
    float _93_Bi : packoffset(c1);
    float _93_ri : packoffset(c1.y);
    float _93_KC : packoffset(c1.z);
    float _93_P[8] : packoffset(c2);
    float4 _93_C0 : packoffset(c10);
    float4 _93_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float3 hsv(float h)
{
    float3 k = abs((frac(h.xxx + float3(0.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx;
    return clamp(k, 0.0f.xxx, 1.0f.xxx);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float3 _68;
    if (c.w > 0.0f)
    {
        _68 = c.xyz / c.w.xxx;
    }
    else
    {
        _68 = 0.0f.xxx;
    }
    float3 rgb = _68;
    float l = dot(rgb, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
    float param_1 = _93_P[0] / 360.0f;
    float3 tc = lerp(1.0f.xxx, hsv(param_1), (_93_P[1] / 100.0f).xxx) * l;
    o = float4(lerp(rgb, tc, (_93_P[2] / 100.0f).xxx) * c.w, c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_solid", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _68_R : packoffset(c0);
    float _68_t : packoffset(c0.z);
    float _68_B : packoffset(c0.w);
    float _68_Bi : packoffset(c1);
    float _68_ri : packoffset(c1.y);
    float _68_KC : packoffset(c1.z);
    float _68_P[8] : packoffset(c2);
    float4 _68_C0 : packoffset(c10);
    float4 _68_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float3 hsv(float h)
{
    float3 k = abs((frac(h.xxx + float3(0.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx;
    return clamp(k, 0.0f.xxx, 1.0f.xxx);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float param_1 = _68_P[0] / 360.0f;
    float3 s = (lerp(1.0f.xxx, hsv(param_1), (_68_P[1] / 100.0f).xxx) * _68_P[2]) / 100.0f.xxx;
    float a = _68_P[3] / 100.0f;
    o = float4(lerp(c.xyz, s, a.xxx), lerp(c.w, 1.0f, a));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_dither", "fx", R"FX(static const float _65[16] = { 0.0f, 8.0f, 2.0f, 10.0f, 12.0f, 4.0f, 14.0f, 6.0f, 3.0f, 11.0f, 1.0f, 9.0f, 15.0f, 7.0f, 13.0f, 5.0f };

cbuffer UB : register(b0)
{
    float2 _84_R : packoffset(c0);
    float _84_t : packoffset(c0.z);
    float _84_B : packoffset(c0.w);
    float _84_Bi : packoffset(c1);
    float _84_ri : packoffset(c1.y);
    float _84_KC : packoffset(c1.z);
    float _84_P[8] : packoffset(c2);
    float4 _84_C0 : packoffset(c10);
    float4 _84_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float bay(float2 p)
{
    int2 q = int2(mod(p, 4.0f.xx));
    int i = q.x + (q.y * 4);
    return _65[i] / 16.0f;
}

void frag_main()
{
    float2 px = floor((uv * _84_R) / max(_84_P[1], 1.0f).xx);
    float2 param = ((px + 0.5f.xx) * max(_84_P[1], 1.0f)) / _84_R;
    float4 c = tx(param);
    float n = max(_84_P[0] - 1.0f, 1.0f);
    float2 param_1 = px;
    float d = bay(param_1) - 0.5f;
    o = float4(clamp(floor(((c.xyz * n) + d.xxx) + 0.5f.xxx) / n.xxx, 0.0f.xxx, 1.0f.xxx) * c.w, c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_polkadot", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _53_R : packoffset(c0);
    float _53_t : packoffset(c0.z);
    float _53_B : packoffset(c0.w);
    float _53_Bi : packoffset(c1);
    float _53_ri : packoffset(c1.y);
    float _53_KC : packoffset(c1.z);
    float _53_P[8] : packoffset(c2);
    float4 _53_C0 : packoffset(c10);
    float4 _53_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float param = (_53_P[2] * 3.1415927410125732421875f) / 180.0f;
    float2 p = mul(uv * _53_R, rot(param));
    float s = max(_53_P[0], 2.0f);
    float2 cell = (floor(p / s.xx) * s) + (s * 0.5f).xx;
    float param_1 = ((-_53_P[2]) * 3.1415927410125732421875f) / 180.0f;
    float2 cu = mul(cell, rot(param_1)) / _53_R;
    float2 param_2 = cu;
    float4 c = tx(param_2);
    float l = dot(c.xyz, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
    float r = (((s * 0.5f) * _53_P[1]) / 100.0f) * sqrt(l);
    float d = length(p - cell);
    float m = clamp((r - d) + 0.5f, 0.0f, 1.0f);
    o = c * m;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_hatched", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _70_R : packoffset(c0);
    float _70_t : packoffset(c0.z);
    float _70_B : packoffset(c0.w);
    float _70_Bi : packoffset(c1);
    float _70_ri : packoffset(c1.y);
    float _70_KC : packoffset(c1.z);
    float _70_P[8] : packoffset(c2);
    float4 _70_C0 : packoffset(c10);
    float4 _70_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float l = dot(c.xyz, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
    float2 p = uv * _70_R;
    float w = 0.0f;
    for (int k = 0; k < 3; k++)
    {
        float param_1 = ((_70_P[2] + (float(k) * 45.0f)) * 3.1415927410125732421875f) / 180.0f;
        float2 q = mul(p, rot(param_1));
        float f = abs(frac(q.y / _70_P[0]) - 0.5f) * _70_P[0];
        float th = (_70_P[0] * _70_P[1]) / 200.0f;
        if (l < (1.0f - (float(k + 1) * 0.25f)))
        {
            w = max(w, clamp((th - f) + 0.5f, 0.0f, 1.0f));
        }
    }
    o = float4((1.0f - w).xxx * c.w, c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_grid", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _38_R : packoffset(c0);
    float _38_t : packoffset(c0.z);
    float _38_B : packoffset(c0.w);
    float _38_Bi : packoffset(c1);
    float _38_ri : packoffset(c1.y);
    float _38_KC : packoffset(c1.z);
    float _38_P[8] : packoffset(c2);
    float4 _38_C0 : packoffset(c10);
    float4 _38_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 g = uv * float2(_38_P[0], _38_P[1]);
    float2 f = (abs(frac(g + 0.5f.xx) - 0.5f.xx) / float2(_38_P[0], _38_P[1])) * _38_R;
    float l = clamp(((_38_P[2] * 0.5f) - min(f.x, f.y)) + 0.5f, 0.0f, 1.0f);
    float4 _93 = c;
    float3 _95 = _93.xyz * (1.0f - (_38_P[3] / 100.0f));
    c.x = _95.x;
    c.y = _95.y;
    c.z = _95.z;
    o = lerp(c, 1.0f.xxxx, l.xxxx);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_crt", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _84_R : packoffset(c0);
    float _84_t : packoffset(c0.z);
    float _84_B : packoffset(c0.w);
    float _84_Bi : packoffset(c1);
    float _84_ri : packoffset(c1.y);
    float _84_KC : packoffset(c1.z);
    float _84_P[8] : packoffset(c2);
    float4 _84_C0 : packoffset(c10);
    float4 _84_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float2 p = (uv * 2.0f) - 1.0f.xx;
    p *= (1.0f + ((dot(p, p) * _84_P[0]) / 400.0f));
    float2 q = (p * 0.5f) + 0.5f.xx;
    float sh = (_84_P[3] / 100.0f) * 0.0040000001899898052215576171875f;
    float2 param = q + float2(sh, 0.0f);
    float2 param_1 = q;
    float2 param_2 = q - float2(sh, 0.0f);
    float2 param_3 = q;
    float4 c = float4(txc(param).x, txc(param_1).y, txc(param_2).z, txc(param_3).w);
    float s = 1.0f - (((_84_P[1] / 100.0f) * 0.5f) * (1.0f - cos(((q.y * _84_R.y) * 3.1415927410125732421875f) * 0.5f)));
    float2 v = q * (1.0f.xx - q);
    float vg = lerp(1.0f, pow(clamp((v.x * v.y) * 16.0f, 0.0f, 1.0f), 0.4000000059604644775390625f), _84_P[2] / 100.0f);
    bool _180 = q.x < 0.0f;
    bool _187;
    if (!_180)
    {
        _187 = q.y < 0.0f;
    }
    else
    {
        _187 = _180;
    }
    bool _194;
    if (!_187)
    {
        _194 = q.x > 1.0f;
    }
    else
    {
        _194 = _187;
    }
    bool _201;
    if (!_194)
    {
        _201 = q.y > 1.0f;
    }
    else
    {
        _201 = _194;
    }
    float m = _201 ? 0.0f : 1.0f;
    o = ((c * s) * vg) * m;
    o.w = c.w * m;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_snowy", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _77_R : packoffset(c0);
    float _77_t : packoffset(c0.z);
    float _77_B : packoffset(c0.w);
    float _77_Bi : packoffset(c1);
    float _77_ri : packoffset(c1.y);
    float _77_KC : packoffset(c1.z);
    float _77_P[8] : packoffset(c2);
    float4 _77_C0 : packoffset(c10);
    float4 _77_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float hash(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float s = 0.0f;
    for (int k = 0; k < 4; k++)
    {
        float fk = float(k);
        float sc = 8.0f + (fk * 6.0f);
        float2 p = (uv * float2(_77_R.x / _77_R.y, 1.0f)) * sc;
        p.y += (((_77_t * _77_P[1]) / 100.0f) * (1.0f + (fk * 0.300000011920928955078125f)));
        p.x += ((((_77_t * _77_P[3]) / 100.0f) * 0.5f) + (sin((p.y * 0.699999988079071044921875f) + fk) * 0.20000000298023223876953125f));
        float2 i = floor(p);
        float2 f = frac(p);
        float2 param_1 = i + (fk * 17.0f).xx;
        float h = hash(param_1);
        if (h < (_77_P[0] / 100.0f))
        {
            float2 param_2 = i + 3.099999904632568359375f.xx;
            float2 param_3 = i + 7.69999980926513671875f.xx;
            float2 cpos = (float2(hash(param_2), hash(param_3)) * 0.60000002384185791015625f) + 0.20000000298023223876953125f.xx;
            float r = ((_77_P[2] / 100.0f) * 0.1500000059604644775390625f) * (1.0f - (fk * 0.1500000059604644775390625f));
            s += smoothstep(r, r * 0.300000011920928955078125f, length(f - cpos));
        }
    }
    s = clamp(s, 0.0f, 1.0f);
    o = float4(lerp(c.xyz, 1.0f.xxx, s.xxx), max(c.w, s));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_sparkles", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _53_R : packoffset(c0);
    float _53_t : packoffset(c0.z);
    float _53_B : packoffset(c0.w);
    float _53_Bi : packoffset(c1);
    float _53_ri : packoffset(c1.y);
    float _53_KC : packoffset(c1.z);
    float _53_P[8] : packoffset(c2);
    float4 _53_C0 : packoffset(c10);
    float4 _53_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float hash(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 p = (uv * _53_R) / 24.0f.xx;
    float2 i = floor(p);
    float2 f = frac(p) - 0.5f.xx;
    float2 param_1 = i;
    float h = hash(param_1);
    float ph = frac((h * 13.0f) + (((_53_t * _53_P[2]) / 100.0f) * 0.699999988079071044921875f));
    float2 param_2 = ((i + 0.5f.xx) * 24.0f) / _53_R;
    float on = step(1.0f - (_53_P[0] / 100.0f), h) * step(_53_P[3] / 100.0f, dot(tx(param_2).xyz, 0.333000004291534423828125f.xxx));
    float b = sin(ph * 3.1415927410125732421875f);
    float r = (_53_P[1] / 100.0f) * 0.5f;
    float st = max(((r * 0.07999999821186065673828125f) / max(abs(f.x), 0.001000000047497451305389404296875f)) * step(abs(f.y), 0.02999999932944774627685546875f), ((r * 0.07999999821186065673828125f) / max(abs(f.y), 0.001000000047497451305389404296875f)) * step(abs(f.x), 0.02999999932944774627685546875f));
    float g = (clamp(st + smoothstep(r * 0.300000011920928955078125f, 0.0f, length(f)), 0.0f, 1.0f) * on) * b;
    o = float4(c.xyz + g.xxx, max(c.w, g));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_radar", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _38_R : packoffset(c0);
    float _38_t : packoffset(c0.z);
    float _38_B : packoffset(c0.w);
    float _38_Bi : packoffset(c1);
    float _38_ri : packoffset(c1.y);
    float _38_KC : packoffset(c1.z);
    float _38_P[8] : packoffset(c2);
    float4 _38_C0 : packoffset(c10);
    float4 _38_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 d = (uv - (float2(_38_P[2], _38_P[3]) / 100.0f.xx)) * float2(_38_R.x / _38_R.y, 1.0f);
    float a = atan2(d.y, d.x);
    float sw = mod((((_38_t * _38_P[0]) / 100.0f) * 2.0f) * 3.1415927410125732421875f, 6.283185482025146484375f);
    float df = mod((sw - a) + 12.56637096405029296875f, 6.283185482025146484375f);
    float m = clamp(1.0f - (df / (((_38_P[1] / 100.0f) * 2.0f) * 3.1415927410125732421875f)), 0.0f, 1.0f);
    o = c * m;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_searchlight", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _39_R : packoffset(c0);
    float _39_t : packoffset(c0.z);
    float _39_B : packoffset(c0.w);
    float _39_Bi : packoffset(c1);
    float _39_ri : packoffset(c1.y);
    float _39_KC : packoffset(c1.z);
    float _39_P[8] : packoffset(c2);
    float4 _39_C0 : packoffset(c10);
    float4 _39_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 cen = 0.5f.xx + ((float2(sin(((_39_t * _39_P[2]) / 100.0f) * 1.2999999523162841796875f), cos(((_39_t * _39_P[2]) / 100.0f) * 0.89999997615814208984375f)) * _39_P[3]) / 200.0f.xx);
    float d = length((uv - cen) * float2(_39_R.x / _39_R.y, 1.0f));
    float r = _39_P[0] / 200.0f;
    float m = 1.0f - smoothstep(r * (1.0f - (_39_P[1] / 100.0f)), r, d);
    o = c * m;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_warpspeed", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _74_R : packoffset(c0);
    float _74_t : packoffset(c0.z);
    float _74_B : packoffset(c0.w);
    float _74_Bi : packoffset(c1);
    float _74_ri : packoffset(c1.y);
    float _74_KC : packoffset(c1.z);
    float _74_P[8] : packoffset(c2);
    float4 _74_C0 : packoffset(c10);
    float4 _74_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float2 cen = float2(_74_P[1], _74_P[2]) / 100.0f.xx;
    float2 d = uv - cen;
    float4 a = 0.0f.xxxx;
    float n = 24.0f;
    for (int k = 0; k < 24; k++)
    {
        float s = 1.0f - ((((float(k) / n) * _74_P[0]) / 100.0f) * 0.60000002384185791015625f);
        float2 param = cen + (d * s);
        a += txc(param);
    }
    o = a / n.xxxx;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_triangulate", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _33_R : packoffset(c0);
    float _33_t : packoffset(c0.z);
    float _33_B : packoffset(c0.w);
    float _33_Bi : packoffset(c1);
    float _33_ri : packoffset(c1.y);
    float _33_KC : packoffset(c1.z);
    float _33_P[8] : packoffset(c2);
    float4 _33_C0 : packoffset(c10);
    float4 _33_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 p = (uv * _33_R) / _33_P[0].xx;
    p.x *= 1.1547000408172607421875f;
    float2 i = floor(p);
    float2 f = frac(p);
    float up = step(f.x, f.y);
    bool2 _77 = (up > 0.5f).xx;
    float2 cc = i + float2(_77.x ? float2(0.3333333432674407958984375f, 0.666666686534881591796875f).x : float2(0.666666686534881591796875f, 0.3333333432674407958984375f).x, _77.y ? float2(0.3333333432674407958984375f, 0.666666686534881591796875f).y : float2(0.666666686534881591796875f, 0.3333333432674407958984375f).y);
    cc.x /= 1.1547000408172607421875f;
    float2 param = (cc * _33_P[0]) / _33_R;
    float4 c = tx(param);
    float e = min(min(f.x, f.y), abs(f.x - f.y));
    o = lerp(c, float4(0.0f, 0.0f, 0.0f, c.w), ((_33_P[1] / 100.0f) * step(e, 0.039999999105930328369140625f)).xxxx);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_raster", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _69_R : packoffset(c0);
    float _69_t : packoffset(c0.z);
    float _69_B : packoffset(c0.w);
    float _69_Bi : packoffset(c1);
    float _69_ri : packoffset(c1.y);
    float _69_KC : packoffset(c1.z);
    float _69_P[8] : packoffset(c2);
    float4 _69_C0 : packoffset(c10);
    float4 _69_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float l = dot(c.xyz, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
    float param_1 = (_69_P[1] * 3.1415927410125732421875f) / 180.0f;
    float2 q = mul(uv * _69_R, rot(param_1));
    float f = abs(frac(q.y / _69_P[0]) - 0.5f) * 2.0f;
    float w = smoothstep((l - (_69_P[2] / 200.0f)) - 0.00999999977648258209228515625f, (l + (_69_P[2] / 200.0f)) + 0.00999999977648258209228515625f, f);
    o = float4(c.xyz * (1.0f - w), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_reveal", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _37_R : packoffset(c0);
    float _37_t : packoffset(c0.z);
    float _37_B : packoffset(c0.w);
    float _37_Bi : packoffset(c1);
    float _37_ri : packoffset(c1.y);
    float _37_KC : packoffset(c1.z);
    float _37_P[8] : packoffset(c2);
    float4 _37_C0 : packoffset(c10);
    float4 _37_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 dir = float2(cos((_37_P[1] * 3.1415927410125732421875f) / 180.0f), sin((_37_P[1] * 3.1415927410125732421875f) / 180.0f));
    float x = ((dot(uv - 0.5f.xx, dir) / ((abs(dir.x) * 0.5f) + (abs(dir.y) * 0.5f))) * 0.5f) + 0.5f;
    float s = max(_37_P[2] / 100.0f, 0.001000000047497451305389404296875f);
    float m = 1.0f - smoothstep(((_37_P[0] / 100.0f) * (1.0f + s)) - s, (_37_P[0] / 100.0f) * (1.0f + s), x);
    o = c * m;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_twitch", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _89_R : packoffset(c0);
    float _89_t : packoffset(c0.z);
    float _89_B : packoffset(c0.w);
    float _89_Bi : packoffset(c1);
    float _89_ri : packoffset(c1.y);
    float _89_KC : packoffset(c1.z);
    float _89_P[8] : packoffset(c2);
    float4 _89_C0 : packoffset(c10);
    float4 _89_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float4 o;
static float2 uv;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float hash(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _37 = p.x < 0.0f;
    bool _45;
    if (!_37)
    {
        _45 = p.y < 0.0f;
    }
    else
    {
        _45 = _37;
    }
    bool _53;
    if (!_45)
    {
        _53 = p.x > 1.0f;
    }
    else
    {
        _53 = _45;
    }
    bool _60;
    if (!_53)
    {
        _60 = p.y > 1.0f;
    }
    else
    {
        _60 = _53;
    }
    float4 _62;
    if (_60)
    {
        _62 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _62 = tx(param);
    }
    return _62;
}

void frag_main()
{
    float tk = floor(_89_t * (2.0f + (_89_P[1] / 5.0f)));
    float2 param = float2(tk, 1.0f);
    float on = step(0.60000002384185791015625f, hash(param));
    float2 param_1 = float2(tk, 2.0f);
    float2 param_2 = float2(tk, 3.0f);
    float2 off = ((((float2(hash(param_1), hash(param_2)) - 0.5f.xx) * _89_P[0]) / 100.0f.xx) * 0.20000000298023223876953125f) * on;
    float2 param_3 = float2(tk, 4.0f);
    float z = 1.0f + (((((hash(param_3) - 0.5f) * _89_P[2]) / 100.0f) * 0.4000000059604644775390625f) * on);
    float2 param_4 = (((uv - 0.5f.xx) / z.xx) + 0.5f.xx) + off;
    o = txc(param_4);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_noisy", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _53_R : packoffset(c0);
    float _53_t : packoffset(c0.z);
    float _53_B : packoffset(c0.w);
    float _53_Bi : packoffset(c1);
    float _53_ri : packoffset(c1.y);
    float _53_KC : packoffset(c1.z);
    float _53_P[8] : packoffset(c2);
    float4 _53_C0 : packoffset(c10);
    float4 _53_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float hash(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 param = uv;
    float4 c = tx(param);
    float2 p = floor((uv * _53_R) / _53_P[1].xx);
    float tt = floor(_53_t * 30.0f);
    float3 _84;
    if (_53_P[2] > 0.5f)
    {
        float2 param_1 = p + tt.xx;
        float2 param_2 = (p + tt.xx) + 5.30000019073486328125f.xx;
        float2 param_3 = (p + tt.xx) + 9.1000003814697265625f.xx;
        _84 = float3(hash(param_1), hash(param_2), hash(param_3));
    }
    else
    {
        float2 param_4 = p + tt.xx;
        _84 = hash(param_4).xxx;
    }
    float3 n = _84;
    o = float4(clamp(c.xyz + ((((n - 0.5f.xxx) * _53_P[0]) / 100.0f.xxx) * c.w), 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_linclone", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _77_R : packoffset(c0);
    float _77_t : packoffset(c0.z);
    float _77_B : packoffset(c0.w);
    float _77_Bi : packoffset(c1);
    float _77_ri : packoffset(c1.y);
    float _77_KC : packoffset(c1.z);
    float _77_P[8] : packoffset(c2);
    float4 _77_C0 : packoffset(c10);
    float4 _77_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float4 a = 0.0f.xxxx;
    int N = int(_77_P[0]);
    float2 st = float2(_77_P[1], _77_P[2]) / 100.0f.xx;
    float2 base = ((-st) * float(N - 1)) * 0.5f;
    for (int k = 0; k < 16; k++)
    {
        if (k >= N)
        {
            break;
        }
        float2 cen = (0.5f.xx + base) + (st * float(k));
        float2 param = ((uv - cen) / (_77_P[3] / 100.0f).xx) + 0.5f.xx;
        float4 c = txc(param);
        a = c + (a * (1.0f - c.w));
    }
    o = a;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"x4_gridclone", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _74_R : packoffset(c0);
    float _74_t : packoffset(c0.z);
    float _74_B : packoffset(c0.w);
    float _74_Bi : packoffset(c1);
    float _74_ri : packoffset(c1.y);
    float _74_KC : packoffset(c1.z);
    float _74_P[8] : packoffset(c2);
    float4 _74_C0 : packoffset(c10);
    float4 _74_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 txc(float2 p)
{
    bool _33 = p.x < 0.0f;
    bool _41;
    if (!_33)
    {
        _41 = p.y < 0.0f;
    }
    else
    {
        _41 = _33;
    }
    bool _49;
    if (!_41)
    {
        _49 = p.x > 1.0f;
    }
    else
    {
        _49 = _41;
    }
    bool _56;
    if (!_49)
    {
        _56 = p.y > 1.0f;
    }
    else
    {
        _56 = _49;
    }
    float4 _58;
    if (_56)
    {
        _58 = 0.0f.xxxx;
    }
    else
    {
        float2 param = p;
        _58 = tx(param);
    }
    return _58;
}

void frag_main()
{
    float2 n = float2(_74_P[0], _74_P[1]);
    float2 f = frac(uv * n);
    float g = _74_P[2] / 200.0f;
    float2 q = (f - g.xx) / (1.0f - (2.0f * g)).xx;
    float2 param = q;
    o = txc(param);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"_mx", "post", R"FX(cbuffer UB : register(b0) { float2 R; float t; float B; float Bi; float ri; float KC; float pad0; float4 P[8]; float4 C0; float4 C1; };
Texture2D<float4> T : register(t0); SamplerState sT : register(s0);
Texture2D<float4> H : register(t1); SamplerState sH : register(s1);
float4 main(float2 uv : TEXCOORD0) : SV_Target0 { return lerp(H.SampleLevel(sH, uv, 0.0f), T.SampleLevel(sT, uv, 0.0f), saturate(P[0].x)); }  // сила эффекта: до эффекта → эффект
)FX"},
  {"_cb", "post", R"FX(cbuffer UB : register(b0)
{
    float2 _168_R : packoffset(c0);
    float _168_t : packoffset(c0.z);
    float _168_B : packoffset(c0.w);
    float _168_Bi : packoffset(c1);
    float _168_ri : packoffset(c1.y);
    float _168_KC : packoffset(c1.z);
    float _168_P[8] : packoffset(c2);
    float4 _168_C0 : packoffset(c10);
    float4 _168_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

uint2 spvTextureSize(Texture2D<float4> Tex, uint Level, out uint Param)
{
    uint2 ret;
    Tex.GetDimensions(Level, ret.x, ret.y, Param);
    return ret;
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float3 tent(Texture2D<float4> S, SamplerState _S_sampler, float2 p)
{
    uint _41_dummy_parameter;
    float2 e = 1.0f.xx / float2(int2(spvTextureSize(S, uint(0), _41_dummy_parameter)));
    float3 _142 = ((((S.SampleLevel(_S_sampler, p + float2(-e.x, -e.y), 0.0f).xyz + S.SampleLevel(_S_sampler, p + float2(e.x, -e.y), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(-e.x, e.y), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(e.x, e.y), 0.0f).xyz) + ((((S.SampleLevel(_S_sampler, p + float2(0.0f, -e.y), 0.0f).xyz + S.SampleLevel(_S_sampler, p + float2(0.0f, e.y), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(-e.x, 0.0f), 0.0f).xyz) + S.SampleLevel(_S_sampler, p + float2(e.x, 0.0f), 0.0f).xyz) * 2.0f)) + (S.SampleLevel(_S_sampler, p, 0.0f).xyz * 4.0f);
    return _142 / 16.0f.xxx;
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _168_R;
    float asp = _168_R.x / _168_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float3 b = tent(H, _H_sampler, param_1) * _168_P[0];
    float3 x = max(c.xyz, 0.0f.xxx) + b;
    float mx = max(x.x, max(x.y, x.z));
    x += (max(mx - 1.0f, 0.0f) * 0.60000002384185791015625f).xxx;
    float3 kn = 0.7200000286102294921875f.xxx;
    x = lerp(x, kn + ((1.0f.xxx - kn) * (1.0f.xxx - exp((-(x - kn)) / (1.0f.xxx - kn)))), step(kn, x));
    float lb = max(b.x, max(b.y, b.z));
    float2 param_2 = (u * _168_R) + (frac(_168_t * 7.30000019073486328125f) * 97.0f).xx;
    x += (((h1(param_2) - 0.5f) * 0.02199999988079071044921875f) * min(lb, 1.0f)).xxx;
    o = float4(x, clamp(max(c.w, lb * 1.2000000476837158203125f), 0.0f, 1.0f));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"flip", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 q = u;
    if (_35_P[0] != 1.0f)
    {
        q.x = 1.0f - q.x;
    }
    if (_35_P[0] != 0.0f)
    {
        q.y = 1.0f - q.y;
    }
    float2 param_1 = q;
    o = tx(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"posterize", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float n = max(1.0f, _35_P[0] - 1.0f);
    o = float4(floor((c.xyz * n) + 0.5f.xxx) / n.xxx, c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"threshold", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 param_1 = c.xyz;
    float3 _97;
    if (lum(param_1) > (_49_P[0] / 100.0f))
    {
        _97 = _49_C0.xyz;
    }
    else
    {
        _97 = _49_C1.xyz;
    }
    o = float4(_97, c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"exposure", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = float4(c.xyz * pow(2.0f, _35_P[0]), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"levels", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 x = clamp((c.xyz - (_35_P[0] / 100.0f).xxx) / max(0.001000000047497451305389404296875f, (_35_P[1] - _35_P[0]) / 100.0f).xxx, 0.0f.xxx, 1.0f.xxx);
    x = pow(x, (1.0f / _35_P[2]).xxx);
    o = float4(lerp((_35_P[3] / 100.0f).xxx, (_35_P[4] / 100.0f).xxx, x), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"colpass", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _148_R : packoffset(c0);
    float _148_t : packoffset(c0.z);
    float _148_B : packoffset(c0.w);
    float _148_Bi : packoffset(c1);
    float _148_ri : packoffset(c1.y);
    float _148_KC : packoffset(c1.z);
    float _148_P[8] : packoffset(c2);
    float4 _148_C0 : packoffset(c10);
    float4 _148_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float3 hsv(float3 c)
{
    float4 K = float4(0.0f, -0.3333333432674407958984375f, 0.666666686534881591796875f, -1.0f);
    float4 p = lerp(float4(c.zy, K.wz), float4(c.yz, K.xy), step(c.z, c.y).xxxx);
    float4 q = lerp(float4(p.xyw, c.x), float4(c.x, p.yzx), step(p.x, c.x).xxxx);
    float d = q.x - min(q.w, q.y);
    return float3(abs(q.z + ((q.w - q.y) / ((6.0f * d) + 1.0000000133514319600180897396058e-10f))), d / (q.x + 1.0000000133514319600180897396058e-10f), q.x);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _148_R;
    float asp = _148_R.x / _148_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 param_1 = c.xyz;
    float3 s = hsv(param_1);
    float dh = abs(frac((s.x - (_148_P[0] / 360.0f)) + 0.5f) - 0.5f) * 360.0f;
    float k = 1.0f - smoothstep(_148_P[1], (_148_P[1] + _148_P[2]) + 0.001000000047497451305389404296875f, dh);
    float3 param_2 = c.xyz;
    o = float4(lerp(lum(param_2).xxx, c.xyz, k.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"heat", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 param_1 = c.xyz;
    float l = lum(param_1);
    float3 _96;
    if (l < 0.25f)
    {
        _96 = lerp(0.0f.xxx, float3(0.0f, 0.0f, 1.0f), (l * 4.0f).xxx);
    }
    else
    {
        float3 _109;
        if (l < 0.5f)
        {
            _109 = lerp(float3(0.0f, 0.0f, 1.0f), float3(1.0f, 0.0f, 1.0f), ((l - 0.25f) * 4.0f).xxx);
        }
        else
        {
            float3 _122;
            if (l < 0.75f)
            {
                _122 = lerp(float3(1.0f, 0.0f, 1.0f), float3(1.0f, 0.0f, 0.0f), ((l - 0.5f) * 4.0f).xxx);
            }
            else
            {
                _122 = lerp(float3(1.0f, 0.0f, 0.0f), float3(1.0f, 1.0f, 0.0f), ((l - 0.75f) * 4.0f).xxx);
            }
            _109 = _122;
        }
        _96 = _109;
    }
    float3 h = _96;
    if (l > 0.949999988079071044921875f)
    {
        h = lerp(h, 1.0f.xxx, ((l - 0.949999988079071044921875f) * 20.0f).xxx);
    }
    o = float4(lerp(c.xyz, h, (_49_P[0] / 100.0f).xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"recolour", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 param_1 = c.xyz;
    float l = lum(param_1);
    int pi = int(_49_P[0] + 0.5f);
    float3 a;
    float3 b;
    float3 e;
    if (pi == 0)
    {
        a = 0.0f.xxx;
        b = float3(1.0f, 0.25f, 0.0f);
        e = float3(1.0f, 1.0f, 0.60000002384185791015625f);
    }
    else
    {
        if (pi == 1)
        {
            a = float3(0.0f, 0.0199999995529651641845703125f, 0.100000001490116119384765625f);
            b = float3(0.0f, 0.5f, 1.0f);
            e = float3(0.85000002384185791015625f, 1.0f, 1.0f);
        }
        else
        {
            if (pi == 2)
            {
                a = float3(0.100000001490116119384765625f, 0.0f, 0.300000011920928955078125f);
                b = float3(1.0f, 0.0f, 0.800000011920928955078125f);
                e = float3(0.0f, 1.0f, 1.0f);
            }
            else
            {
                if (pi == 3)
                {
                    a = float3(0.1500000059604644775390625f, 0.0f, 0.25f);
                    b = float3(1.0f, 0.300000011920928955078125f, 0.20000000298023223876953125f);
                    e = float3(1.0f, 0.85000002384185791015625f, 0.300000011920928955078125f);
                }
                else
                {
                    a = 0.0f.xxx;
                    b = _49_C0.xyz;
                    e = _49_C1.xyz;
                }
            }
        }
    }
    float3 _158;
    if (l < 0.5f)
    {
        _158 = lerp(a, b, (l * 2.0f).xxx);
    }
    else
    {
        _158 = lerp(b, e, ((l * 2.0f) - 1.0f).xxx);
    }
    float3 m = _158;
    o = float4(lerp(c.xyz, m, (_49_P[1] / 100.0f).xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"vibrance", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float mx = max(c.x, max(c.y, c.z));
    float mn = min(c.x, min(c.y, c.z));
    float s = mx - mn;
    float k = (_49_P[0] / 100.0f) * (1.0f - s);
    float3 param_1 = c.xyz;
    o = float4(clamp(lerp(lum(param_1).xxx, c.xyz, (1.0f + k).xxx), 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"invrgb", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = float4(lerp(c.xyz, 1.0f.xxx - c.xyz, float3(_35_P[0], _35_P[1], _35_P[2]) / 100.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"automask", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 param_1 = c.xyz;
    float a = smoothstep((_49_P[0] / 100.0f) - (_49_P[1] / 200.0f), ((_49_P[0] / 100.0f) + (_49_P[1] / 200.0f)) + 0.001000000047497451305389404296875f, lum(param_1));
    if (_49_P[2] > 0.5f)
    {
        a = 1.0f - a;
    }
    o = float4(c.xyz, c.w * a);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"chromakey", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 cc = float2((((-0.1689999997615814208984375f) * c.x) - (0.3310000002384185791015625f * c.y)) + (0.5f * c.z), ((0.5f * c.x) - (0.4189999997615814208984375f * c.y)) - (0.0810000002384185791015625f * c.z));
    float2 kc = float2((((-0.1689999997615814208984375f) * _35_C0.x) - (0.3310000002384185791015625f * _35_C0.y)) + (0.5f * _35_C0.z), ((0.5f * _35_C0.x) - (0.4189999997615814208984375f * _35_C0.y)) - (0.0810000002384185791015625f * _35_C0.z));
    float dd = distance(cc, kc);
    float a = smoothstep(_35_P[0] / 200.0f, ((_35_P[0] / 200.0f) + (_35_P[1] / 200.0f)) + 0.001000000047497451305389404296875f, dd);
    float3 q = c.xyz;
    bool _158 = _35_C0.y > _35_C0.x;
    bool _166;
    if (_158)
    {
        _166 = _35_C0.y > _35_C0.z;
    }
    else
    {
        _166 = _158;
    }
    if (_166)
    {
        q.y = lerp(q.y, min(q.y, max(q.x, q.z)), _35_P[2] / 100.0f);
    }
    else
    {
        if (_35_C0.z > _35_C0.x)
        {
            q.z = lerp(q.z, min(q.z, max(q.x, q.y)), _35_P[2] / 100.0f);
        }
    }
    o = float4(q, c.w * a);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"dropshadow", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _82_R : packoffset(c0);
    float _82_t : packoffset(c0.z);
    float _82_B : packoffset(c0.w);
    float _82_Bi : packoffset(c1);
    float _82_ri : packoffset(c1.y);
    float _82_KC : packoffset(c1.z);
    float _82_P[8] : packoffset(c2);
    float4 _82_C0 : packoffset(c10);
    float4 _82_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _82_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _82_R;
    float asp = _82_R.x / _82_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 sh = u - (float2(_82_P[0], _82_P[1]) * px);
    float2 param_1 = sh;
    float param_2 = _82_P[2];
    float a = (blur(param_1, param_2).w * _82_P[3]) / 100.0f;
    o = float4(lerp(_82_C0.xyz, c.xyz, c.w.xxx), c.w + (a * (1.0f - c.w)));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"keystone", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

// Returns the inverse of a matrix, by using the algorithm of calculating the classical
// adjoint and dividing by the determinant. The contents of the matrix are changed.
float2x2 spvInverse(float2x2 m)
{
    float2x2 adj;	// The adjoint matrix (inverse after dividing by determinant)

    // Create the transpose of the cofactors, as the classical adjoint of the matrix.
    adj[0][0] =  m[1][1];
    adj[0][1] = -m[0][1];

    adj[1][0] = -m[1][0];
    adj[1][1] =  m[0][0];

    // Calculate the determinant as a combination of the cofactors of the first row.
    float det = (adj[0][0] * m[0][0]) + (adj[0][1] * m[1][0]);

    // Divide the classical adjoint matrix by the determinant.
    // If determinant is zero, matrix is not invertable, so leave it unchanged.
    return (det != 0.0f) ? (adj * (1.0f / det)) : m;
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 A = float2(0.0f, 1.0f) + (float2(_35_P[0], _35_P[1]) / 100.0f.xx);
    float2 Bq = 1.0f.xx + (float2(_35_P[2], _35_P[3]) / 100.0f.xx);
    float2 Cq = float2(1.0f, 0.0f) + (float2(_35_P[4], _35_P[5]) / 100.0f.xx);
    float2 D = 0.0f.xx + (float2(_35_P[6], _35_P[7]) / 100.0f.xx);
    float2 st = u;
    for (int i = 0; i < 10; i++)
    {
        float2 Q = lerp(lerp(D, Cq, st.x.xx), lerp(A, Bq, st.x.xx), st.y.xx);
        float2 dS = lerp(Cq - D, Bq - A, st.y.xx);
        float2 dT = lerp(A, Bq, st.x.xx) - lerp(D, Cq, st.x.xx);
        st -= mul(Q - u, spvInverse(float2x2(float2(dS), float2(dT))));
    }
    bool _199 = all(bool2(st.x >= 0.0f.xx.x, st.y >= 0.0f.xx.y));
    bool _205;
    if (_199)
    {
        _205 = all(bool2(st.x <= 1.0f.xx.x, st.y <= 1.0f.xx.y));
    }
    else
    {
        _205 = _199;
    }
    bool ins = _205;
    float4 _207;
    if (ins)
    {
        float2 param_1 = st;
        _207 = tx(param_1);
    }
    else
    {
        _207 = 0.0f.xxxx;
    }
    o = _207;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"kscrop", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

// Returns the inverse of a matrix, by using the algorithm of calculating the classical
// adjoint and dividing by the determinant. The contents of the matrix are changed.
float2x2 spvInverse(float2x2 m)
{
    float2x2 adj;	// The adjoint matrix (inverse after dividing by determinant)

    // Create the transpose of the cofactors, as the classical adjoint of the matrix.
    adj[0][0] =  m[1][1];
    adj[0][1] = -m[0][1];

    adj[1][0] = -m[1][0];
    adj[1][1] =  m[0][0];

    // Calculate the determinant as a combination of the cofactors of the first row.
    float det = (adj[0][0] * m[0][0]) + (adj[0][1] * m[1][0]);

    // Divide the classical adjoint matrix by the determinant.
    // If determinant is zero, matrix is not invertable, so leave it unchanged.
    return (det != 0.0f) ? (adj * (1.0f / det)) : m;
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 A = float2(0.0f, 1.0f) + (float2(_35_P[0], _35_P[1]) / 100.0f.xx);
    float2 Bq = 1.0f.xx + (float2(_35_P[2], _35_P[3]) / 100.0f.xx);
    float2 Cq = float2(1.0f, 0.0f) + (float2(_35_P[4], _35_P[5]) / 100.0f.xx);
    float2 D = 0.0f.xx + (float2(_35_P[6], _35_P[7]) / 100.0f.xx);
    float2 st = u;
    for (int i = 0; i < 10; i++)
    {
        float2 Q = lerp(lerp(D, Cq, st.x.xx), lerp(A, Bq, st.x.xx), st.y.xx);
        float2 dS = lerp(Cq - D, Bq - A, st.y.xx);
        float2 dT = lerp(A, Bq, st.x.xx) - lerp(D, Cq, st.x.xx);
        st -= mul(Q - u, spvInverse(float2x2(float2(dS), float2(dT))));
    }
    bool _199 = all(bool2(st.x >= 0.0f.xx.x, st.y >= 0.0f.xx.y));
    bool _205;
    if (_199)
    {
        _205 = all(bool2(st.x <= 1.0f.xx.x, st.y <= 1.0f.xx.y));
    }
    else
    {
        _205 = _199;
    }
    bool ins = _205;
    bool4 _210 = ins.xxxx;
    o = float4(_210.x ? c.x : 0.0f.xxxx.x, _210.y ? c.y : 0.0f.xxxx.y, _210.z ? c.z : 0.0f.xxxx.z, _210.w ? c.w : 0.0f.xxxx.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"ksmask", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

// Returns the inverse of a matrix, by using the algorithm of calculating the classical
// adjoint and dividing by the determinant. The contents of the matrix are changed.
float2x2 spvInverse(float2x2 m)
{
    float2x2 adj;	// The adjoint matrix (inverse after dividing by determinant)

    // Create the transpose of the cofactors, as the classical adjoint of the matrix.
    adj[0][0] =  m[1][1];
    adj[0][1] = -m[0][1];

    adj[1][0] = -m[1][0];
    adj[1][1] =  m[0][0];

    // Calculate the determinant as a combination of the cofactors of the first row.
    float det = (adj[0][0] * m[0][0]) + (adj[0][1] * m[1][0]);

    // Divide the classical adjoint matrix by the determinant.
    // If determinant is zero, matrix is not invertable, so leave it unchanged.
    return (det != 0.0f) ? (adj * (1.0f / det)) : m;
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 A = float2(0.0f, 1.0f) + (float2(_35_P[0], _35_P[1]) / 100.0f.xx);
    float2 Bq = 1.0f.xx + (float2(_35_P[2], _35_P[3]) / 100.0f.xx);
    float2 Cq = float2(1.0f, 0.0f) + (float2(_35_P[4], _35_P[5]) / 100.0f.xx);
    float2 D = 0.0f.xx + (float2(_35_P[6], _35_P[7]) / 100.0f.xx);
    float2 st = u;
    for (int i = 0; i < 10; i++)
    {
        float2 Q = lerp(lerp(D, Cq, st.x.xx), lerp(A, Bq, st.x.xx), st.y.xx);
        float2 dS = lerp(Cq - D, Bq - A, st.y.xx);
        float2 dT = lerp(A, Bq, st.x.xx) - lerp(D, Cq, st.x.xx);
        st -= mul(Q - u, spvInverse(float2x2(float2(dS), float2(dT))));
    }
    bool _199 = all(bool2(st.x >= 0.0f.xx.x, st.y >= 0.0f.xx.y));
    bool _205;
    if (_199)
    {
        _205 = all(bool2(st.x <= 1.0f.xx.x, st.y <= 1.0f.xx.y));
    }
    else
    {
        _205 = _199;
    }
    bool ins = _205;
    bool4 _210 = ins.xxxx;
    o = float4(_210.x ? 0.0f.xxxx.x : c.x, _210.y ? 0.0f.xxxx.y : c.y, _210.z ? 0.0f.xxxx.z : c.z, _210.w ? 0.0f.xxxx.w : c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"slide", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = frac((u + (float2(_35_P[0], _35_P[1]) / 100.0f.xx)) + ((float2(_35_P[2], _35_P[3]) * _35_t) / 100.0f.xx));
    o = tx(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"videowall", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 n = float2(_50_P[0], _50_P[1]);
    float2 id = floor(u * n);
    float2 f = (frac(u * n) * _50_R) / n;
    float bz = _50_P[2] * 0.5f;
    bool _119 = f.x < bz;
    bool _127;
    if (!_119)
    {
        _127 = f.y < bz;
    }
    else
    {
        _127 = _119;
    }
    bool _141;
    if (!_127)
    {
        _141 = f.x > ((_50_R.x / n.x) - bz);
    }
    else
    {
        _141 = _127;
    }
    bool _155;
    if (!_141)
    {
        _155 = f.y > ((_50_R.y / n.y) - bz);
    }
    else
    {
        _155 = _141;
    }
    if (_155)
    {
        o = float4(0.0f, 0.0f, 0.0f, 1.0f);
    }
    else
    {
        float2 param_1 = id;
        o = float4(c.xyz * (1.0f - ((_50_P[3] / 100.0f) * h1(param_1))), c.w);
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"radialblur", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 ce = float2(_35_P[1], _35_P[2]) / 100.0f.xx;
    float4 s = 0.0f.xxxx;
    for (int i = 0; i < 24; i++)
    {
        float2 param_1 = ce + ((u - ce) * (1.0f - (((_35_P[0] / 100.0f) * float(i)) / 24.0f)));
        s += tx(param_1);
    }
    o = s / 24.0f.xxxx;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"tiltshift", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _82_R : packoffset(c0);
    float _82_t : packoffset(c0.z);
    float _82_B : packoffset(c0.w);
    float _82_Bi : packoffset(c1);
    float _82_ri : packoffset(c1.y);
    float _82_KC : packoffset(c1.z);
    float _82_P[8] : packoffset(c2);
    float4 _82_C0 : packoffset(c10);
    float4 _82_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _82_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _82_R;
    float asp = _82_R.x / _82_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float dd = max(0.0f, abs(u.y - (_82_P[0] / 100.0f)) - (_82_P[1] / 200.0f)) * 4.0f;
    float2 param_1 = u;
    float param_2 = _82_P[2] * clamp(dd, 0.0f, 1.0f);
    o = blur(param_1, param_2);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"pixblur", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _82_R : packoffset(c0);
    float _82_t : packoffset(c0.z);
    float _82_B : packoffset(c0.w);
    float _82_Bi : packoffset(c1);
    float _82_ri : packoffset(c1.y);
    float _82_KC : packoffset(c1.z);
    float _82_P[8] : packoffset(c2);
    float4 _82_C0 : packoffset(c10);
    float4 _82_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _82_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _82_R;
    float asp = _82_R.x / _82_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float param_2 = _82_P[0];
    o = blur(param_1, param_2);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"sharpen", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _82_R : packoffset(c0);
    float _82_t : packoffset(c0.z);
    float _82_B : packoffset(c0.w);
    float _82_Bi : packoffset(c1);
    float _82_ri : packoffset(c1.y);
    float _82_KC : packoffset(c1.z);
    float _82_P[8] : packoffset(c2);
    float4 _82_C0 : packoffset(c10);
    float4 _82_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _82_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _82_R;
    float asp = _82_R.x / _82_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float param_2 = _82_P[1] * 3.0f;
    float4 b = blur(param_1, param_2);
    o = float4(clamp(c.xyz + (((c.xyz - b.xyz) * _82_P[0]) / 100.0f.xxx), 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"dilate", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float4 m = c;
    float4 _117;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 param_1 = u + (((float2(float(i), float(j)) * _35_P[0]) / 3.0f.xx) * px);
            float4 s = tx(param_1);
            if (_35_P[1] < 0.5f)
            {
                _117 = max(m, s);
            }
            else
            {
                _117 = min(m, s);
            }
            m = _117;
        }
    }
    o = m;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"kuwahara", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _260_R : packoffset(c0);
    float _260_t : packoffset(c0.z);
    float _260_B : packoffset(c0.w);
    float _260_Bi : packoffset(c1);
    float _260_ri : packoffset(c1.y);
    float _260_KC : packoffset(c1.z);
    float _260_P[8] : packoffset(c2);
    float4 _260_C0 : packoffset(c10);
    float4 _260_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 kuw(float2 u, float r, float2 px)
{
    float3 m0 = 0.0f.xxx;
    float3 m1 = m0;
    float3 m2 = m0;
    float3 m3 = m0;
    float3 s0 = m0;
    float3 s1 = m0;
    float3 s2 = m0;
    float3 s3 = m0;
    for (int i = 0; i <= 4; i++)
    {
        for (int j = 0; j <= 4; j++)
        {
            float2 q = ((float2(float(i), float(j)) * r) * 0.25f) * px;
            float3 a = T.SampleLevel(_T_sampler, u - q, 0.0f).xyz;
            float3 b = T.SampleLevel(_T_sampler, u + float2(q.x, -q.y), 0.0f).xyz;
            float3 e = T.SampleLevel(_T_sampler, u + q, 0.0f).xyz;
            float3 f = T.SampleLevel(_T_sampler, u + float2(-q.x, q.y), 0.0f).xyz;
            m0 += a;
            s0 += (a * a);
            m1 += b;
            s1 += (b * b);
            m2 += e;
            s2 += (e * e);
            m3 += f;
            s3 += (f * f);
        }
    }
    m0 /= 25.0f.xxx;
    m1 /= 25.0f.xxx;
    m2 /= 25.0f.xxx;
    m3 /= 25.0f.xxx;
    float v0 = dot(abs((s0 / 25.0f.xxx) - (m0 * m0)), 1.0f.xxx);
    float v1 = dot(abs((s1 / 25.0f.xxx) - (m1 * m1)), 1.0f.xxx);
    float v2 = dot(abs((s2 / 25.0f.xxx) - (m2 * m2)), 1.0f.xxx);
    float v3 = dot(abs((s3 / 25.0f.xxx) - (m3 * m3)), 1.0f.xxx);
    float3 rr = m0;
    float mv = v0;
    if (v1 < mv)
    {
        mv = v1;
        rr = m1;
    }
    if (v2 < mv)
    {
        mv = v2;
        rr = m2;
    }
    if (v3 < mv)
    {
        rr = m3;
    }
    return float4(rr, T.SampleLevel(_T_sampler, u, 0.0f).w);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _260_R;
    float asp = _260_R.x / _260_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float param_2 = _260_P[0];
    float2 param_3 = px;
    o = kuw(param_1, param_2, param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"acuarela", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _335_R : packoffset(c0);
    float _335_t : packoffset(c0.z);
    float _335_B : packoffset(c0.w);
    float _335_Bi : packoffset(c1);
    float _335_ri : packoffset(c1.y);
    float _335_KC : packoffset(c1.z);
    float _335_P[8] : packoffset(c2);
    float4 _335_C0 : packoffset(c10);
    float4 _335_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 kuw(float2 u, float r, float2 px)
{
    float3 m0 = 0.0f.xxx;
    float3 m1 = m0;
    float3 m2 = m0;
    float3 m3 = m0;
    float3 s0 = m0;
    float3 s1 = m0;
    float3 s2 = m0;
    float3 s3 = m0;
    for (int i = 0; i <= 4; i++)
    {
        for (int j = 0; j <= 4; j++)
        {
            float2 q = ((float2(float(i), float(j)) * r) * 0.25f) * px;
            float3 a = T.SampleLevel(_T_sampler, u - q, 0.0f).xyz;
            float3 b = T.SampleLevel(_T_sampler, u + float2(q.x, -q.y), 0.0f).xyz;
            float3 e = T.SampleLevel(_T_sampler, u + q, 0.0f).xyz;
            float3 f = T.SampleLevel(_T_sampler, u + float2(-q.x, q.y), 0.0f).xyz;
            m0 += a;
            s0 += (a * a);
            m1 += b;
            s1 += (b * b);
            m2 += e;
            s2 += (e * e);
            m3 += f;
            s3 += (f * f);
        }
    }
    m0 /= 25.0f.xxx;
    m1 /= 25.0f.xxx;
    m2 /= 25.0f.xxx;
    m3 /= 25.0f.xxx;
    float v0 = dot(abs((s0 / 25.0f.xxx) - (m0 * m0)), 1.0f.xxx);
    float v1 = dot(abs((s1 / 25.0f.xxx) - (m1 * m1)), 1.0f.xxx);
    float v2 = dot(abs((s2 / 25.0f.xxx) - (m2 * m2)), 1.0f.xxx);
    float v3 = dot(abs((s3 / 25.0f.xxx) - (m3 * m3)), 1.0f.xxx);
    float3 rr = m0;
    float mv = v0;
    if (v1 < mv)
    {
        mv = v1;
        rr = m1;
    }
    if (v2 < mv)
    {
        mv = v2;
        rr = m2;
    }
    if (v3 < mv)
    {
        rr = m3;
    }
    return float4(rr, T.SampleLevel(_T_sampler, u, 0.0f).w);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _335_R;
    float asp = _335_R.x / _335_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float param_2 = _335_P[0];
    float2 param_3 = px;
    float4 k = kuw(param_1, param_2, param_3);
    float2 param_4 = u + float2(px.x, 0.0f);
    float3 param_5 = tx(param_4).xyz;
    float2 param_6 = u - float2(px.x, 0.0f);
    float3 param_7 = tx(param_6).xyz;
    float2 param_8 = u + float2(0.0f, px.y);
    float3 param_9 = tx(param_8).xyz;
    float2 param_10 = u - float2(0.0f, px.y);
    float3 param_11 = tx(param_10).xyz;
    float e = length(float2(lum(param_5) - lum(param_7), lum(param_9) - lum(param_11)));
    float2 param_12 = (u * _335_R) / 6.0f.xx;
    float2 param_13 = (u * _335_R) / 30.0f.xx;
    float pa = (nz(param_12) * 0.60000002384185791015625f) + (nz(param_13) * 0.4000000059604644775390625f);
    o = float4((k.xyz * (1.0f - clamp((e * _335_P[1]) / 25.0f, 0.0f, 0.800000011920928955078125f))) * ((1.0f - (_335_P[2] / 400.0f)) + ((pa * _335_P[2]) / 400.0f)), k.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"edge", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 e = px * _49_P[1];
    float2 param_1 = u + float2(-e.x, e.y);
    float3 param_2 = tx(param_1).xyz;
    float a1 = lum(param_2);
    float2 param_3 = u + float2(0.0f, e.y);
    float3 param_4 = tx(param_3).xyz;
    float a2 = lum(param_4);
    float2 param_5 = u + e;
    float3 param_6 = tx(param_5).xyz;
    float a3 = lum(param_6);
    float2 param_7 = u - float2(e.x, 0.0f);
    float3 param_8 = tx(param_7).xyz;
    float a4 = lum(param_8);
    float2 param_9 = u + float2(e.x, 0.0f);
    float3 param_10 = tx(param_9).xyz;
    float a6 = lum(param_10);
    float2 param_11 = u - e;
    float3 param_12 = tx(param_11).xyz;
    float a7 = lum(param_12);
    float2 param_13 = u - float2(0.0f, e.y);
    float3 param_14 = tx(param_13).xyz;
    float a8 = lum(param_14);
    float2 param_15 = u + float2(e.x, -e.y);
    float3 param_16 = tx(param_15).xyz;
    float a9 = lum(param_16);
    float gx = (((((-a1) - (2.0f * a4)) - a7) + a3) + (2.0f * a6)) + a9;
    float gy = ((((a1 + (2.0f * a2)) + a3) - a7) - (2.0f * a8)) - a9;
    float g = clamp((length(float2(gx, gy)) * _49_P[2]) / 100.0f, 0.0f, 1.0f);
    int m = int(_49_P[0] + 0.5f);
    float4 _234;
    if (m == 0)
    {
        _234 = float4(g.xxx, c.w);
    }
    else
    {
        float4 _249;
        if (m == 1)
        {
            _249 = float4((c.xyz * g) * 1.5f, c.w);
        }
        else
        {
            _249 = float4(max(c.xyz, g.xxx), c.w);
        }
        _234 = _249;
    }
    o = _234;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"pixelhp", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _82_R : packoffset(c0);
    float _82_t : packoffset(c0.z);
    float _82_B : packoffset(c0.w);
    float _82_Bi : packoffset(c1);
    float _82_ri : packoffset(c1.y);
    float _82_KC : packoffset(c1.z);
    float _82_P[8] : packoffset(c2);
    float4 _82_C0 : packoffset(c10);
    float4 _82_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _82_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _82_R;
    float asp = _82_R.x / _82_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float param_2 = _82_P[0];
    float4 b = blur(param_1, param_2);
    o = float4(clamp(0.5f.xxx + (((c.xyz - b.xyz) * _82_P[1]) / 100.0f.xxx), 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"fisheye", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float k = _35_P[0] / 100.0f;
    float2 q = (d * (1.0f + (((k * r) * r) * 2.0f))) / (1.0f + (k * 0.5f)).xx;
    float2 qu = 0.5f.xx + (q / float2(asp, 1.0f));
    bool _106 = any(bool2(qu.x < 0.0f.xx.x, qu.y < 0.0f.xx.y));
    bool _114;
    if (!_106)
    {
        _114 = any(bool2(qu.x > 1.0f.xx.x, qu.y > 1.0f.xx.y));
    }
    else
    {
        _114 = _106;
    }
    float4 _115;
    if (_114)
    {
        _115 = 0.0f.xxxx;
    }
    else
    {
        float2 param_1 = qu;
        _115 = tx(param_1);
    }
    o = _115;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"twisted", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _57_R : packoffset(c0);
    float _57_t : packoffset(c0.z);
    float _57_B : packoffset(c0.w);
    float _57_Bi : packoffset(c1);
    float _57_ri : packoffset(c1.y);
    float _57_KC : packoffset(c1.z);
    float _57_P[8] : packoffset(c2);
    float4 _57_C0 : packoffset(c10);
    float4 _57_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _57_R;
    float asp = _57_R.x / _57_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float k = max(0.0f, 1.0f - (r / (_57_P[1] / 100.0f)));
    float param_1 = (((_57_P[0] * 3.1415927410125732421875f) / 180.0f) * k) * k;
    float2 q = mul(d, rot(param_1));
    float2 param_2 = 0.5f.xx + (q / float2(asp, 1.0f));
    o = tx(param_2);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"suckr", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _83;
    if (_35_P[1] > 0.0f)
    {
        _83 = 0.5f + (0.5f * sin(((_35_t * _35_P[1]) * 2.0f) * 3.1415927410125732421875f));
    }
    else
    {
        _83 = 1.0f;
    }
    float k = (_35_P[0] / 100.0f) * _83;
    float2 q = (normalize(d + 9.9999999747524270787835121154785e-07f.xx) * pow(max(r * 2.0f, 9.9999997473787516355514526367188e-05f), 1.0f - k)) * 0.5f;
    float2 param_1 = 0.5f.xx + (q / float2(asp, 1.0f));
    o = tx(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"tunnel", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float a = (atan2(d.y, d.x) / 6.283185482025146484375f) + 0.5f;
    float z = (((_35_P[2] / 100.0f) * 0.300000011920928955078125f) / max(r, 0.001000000047497451305389404296875f)) + ((_35_t * _35_P[0]) / 100.0f);
    float2 param_1 = frac(float2(a + ((_35_t * _35_P[1]) / 100.0f), z));
    float4 s = tx(param_1);
    o = float4(s.xyz * clamp(r * 3.0f, 0.0f, 1.0f), s.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"wavewarp", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u + (float2(sin(((u.y * _35_P[2]) * 3.1415927410125732421875f) + (_35_t * _35_P[3])) * _35_P[0], cos(((u.x * _35_P[2]) * 3.1415927410125732421875f) + (_35_t * _35_P[3])) * _35_P[1]) / 100.0f.xx);
    o = tx(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"ripples", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 dd = (u - (float2(_35_P[3], _35_P[4]) / 100.0f.xx)) * float2(asp, 1.0f);
    float rr = length(dd);
    float2 param_1 = u + ((((normalize(dd + 9.9999999747524270787835121154785e-07f.xx) / float2(asp, 1.0f)) * sin((rr * _35_P[1]) - (_35_t * _35_P[2]))) * _35_P[0]) / 100.0f.xx);
    o = tx(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"goo", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _101_R : packoffset(c0);
    float _101_t : packoffset(c0.z);
    float _101_B : packoffset(c0.w);
    float _101_Bi : packoffset(c1);
    float _101_ri : packoffset(c1.y);
    float _101_KC : packoffset(c1.z);
    float _101_P[8] : packoffset(c2);
    float4 _101_C0 : packoffset(c10);
    float4 _101_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _101_R;
    float asp = _101_R.x / _101_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = (u * _101_P[1]) + (_101_t * _101_P[2]).xx;
    float2 param_2 = ((u * _101_P[1]) + float2(5.30000019073486328125f, 1.7000000476837158203125f)) - (_101_t * _101_P[2]).xx;
    float2 param_3 = u + (((float2(nz(param_1), nz(param_2)) - 0.5f.xx) * _101_P[0]) / 50.0f.xx);
    o = tx(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"displace", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 dr = float2(cos((_49_P[1] * 3.1415927410125732421875f) / 180.0f), sin((_49_P[1] * 3.1415927410125732421875f) / 180.0f));
    float3 param_1 = c.xyz;
    float2 param_2 = u + (((dr * (lum(param_1) - 0.5f)) * _49_P[0]) / 100.0f.xx);
    o = tx(param_2);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"shiftglitch", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float row = floor((u.y * _50_R.y) / _50_P[1]);
    float k = floor(_50_t * _50_P[3]);
    float2 q = u;
    float2 param_1 = float2(row, k);
    if (h1(param_1) < (_50_P[0] / 100.0f))
    {
        float2 param_2 = float2(row + 0.5f, k);
        q.x = frac(q.x + (((h1(param_2) - 0.5f) * _50_P[2]) / 50.0f));
    }
    float2 param_3 = q;
    o = tx(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"static", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 g = floor(u * _50_R);
    float2 param_1 = g + (float2(91.0f, 37.0f) * frac(_50_t * 7.0f));
    float n = h1(param_1);
    float2 param_2 = (g + 13.0f.xx) + _50_t.xx;
    float2 param_3 = (g + 27.0f.xx) - _50_t.xx;
    float3 nc = lerp(n.xxx, float3(n, h1(param_2), h1(param_3)), (_50_P[1] / 100.0f).xxx);
    o = float4(lerp(c.xyz, nc, (_50_P[0] / 100.0f).xxx), max(c.w, _50_P[0] / 100.0f));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"distortion", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _101_R : packoffset(c0);
    float _101_t : packoffset(c0.z);
    float _101_B : packoffset(c0.w);
    float _101_Bi : packoffset(c1);
    float _101_ri : packoffset(c1.y);
    float _101_KC : packoffset(c1.z);
    float _101_P[8] : packoffset(c2);
    float4 _101_C0 : packoffset(c10);
    float4 _101_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _101_R;
    float asp = _101_R.x / _101_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float a = _101_P[0] / 100.0f;
    float2 q = u;
    q.y = frac(q.y + ((_101_t * _101_P[1]) / 200.0f));
    float2 param_1 = float2(q.y * 40.0f, _101_t * 5.0f);
    float2 param_2 = float2(floor((q.y * _101_R.y) / 3.0f), floor(_101_t * 20.0f));
    float _191;
    if (h1(param_2) < (a * 0.07999999821186065673828125f))
    {
        float2 param_3 = float2(q.y, _101_t);
        _191 = (h1(param_3) - 0.5f) * 0.20000000298023223876953125f;
    }
    else
    {
        _191 = 0.0f;
    }
    q.x += ((((nz(param_1) - 0.5f) * a) * 0.07999999821186065673828125f) + _191);
    float2 param_4 = q + float2(a * 0.006000000052154064178466796875f, 0.0f);
    float2 param_5 = q;
    float2 param_6 = q - float2(a * 0.006000000052154064178466796875f, 0.0f);
    float2 param_7 = q;
    float4 s = float4(tx(param_4).x, tx(param_5).y, tx(param_6).z, tx(param_7).w);
    float2 param_8 = floor(u * _101_R) + (frac(_101_t) * 100.0f).xx;
    float n = h1(param_8);
    o = float4(lerp(s.xyz, n.xxx, (_101_P[2] / 200.0f).xxx) * (0.85000002384185791015625f + (0.1500000059604644775390625f * sin((u.y * _101_R.y) * 1.5f))), s.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"stripper", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 q = u;
    bool vv = _50_P[4] > 0.5f;
    float _99;
    if (vv)
    {
        _99 = u.x;
    }
    else
    {
        _99 = u.y;
    }
    float cc = _99;
    float id = floor(cc * _50_P[0]);
    float f = frac(cc * _50_P[0]);
    int m = int(_50_P[1] + 0.5f);
    float a = _50_P[2] / 100.0f;
    float ph = _50_t * _50_P[3];
    if (m == 0)
    {
        float2 param_1 = float2(id, 1.0f);
        float s = (((h1(param_1) - 0.5f) * 2.0f) * a) * sin(ph + id);
        if (vv)
        {
            q.y = frac(q.y + s);
        }
        else
        {
            q.x = frac(q.x + s);
        }
        float2 param_2 = q;
        o = tx(param_2);
    }
    else
    {
        if (m == 1)
        {
            float _187;
            if (mod(id, 2.0f) < 1.0f)
            {
                _187 = ph * a;
            }
            else
            {
                _187 = (-ph) * a;
            }
            float s_1 = _187;
            if (vv)
            {
                q.y = frac(q.y + s_1);
            }
            else
            {
                q.x = frac(q.x + s_1);
            }
            float2 param_3 = q;
            o = tx(param_3);
        }
        else
        {
            float op2 = 0.5f + (0.5f * sin(ph * 2.0f));
            float4 _230;
            if (f < lerp(1.0f, op2, a))
            {
                _230 = c;
            }
            else
            {
                _230 = float4(0.0f, 0.0f, 0.0f, c.w);
            }
            o = _230;
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"snow", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float cs = _50_P[1] * 3.0f;
    float2 g = u * _50_R;
    g.y += ((_50_t * _50_P[2]) * 3.0f);
    float2 id = floor(g / cs.xx);
    float4 acc = float4((c.xyz * _50_P[3]) / 100.0f.xxx, c.w);
    for (int i = -1; i <= 1; i++)
    {
        for (int j = -1; j <= 1; j++)
        {
            float2 cid = id + float2(float(i), float(j));
            float2 param_1 = cid;
            if (h1(param_1) > (_50_P[0] / 100.0f))
            {
                continue;
            }
            float2 param_2 = cid + 3.099999904632568359375f.xx;
            float2 param_3 = cid + 7.69999980926513671875f.xx;
            float2 ctr = (cid + float2(h1(param_2), h1(param_3))) * cs;
            ctr.x += ((sin(_50_t + cid.y) * cs) * 0.300000011920928955078125f);
            if (length(g - ctr) < (_50_P[1] * 0.5f))
            {
                float2 param_4 = frac((ctr - float2(0.0f, (_50_t * _50_P[2]) * 3.0f)) / _50_R);
                float4 sc = tx(param_4);
                acc = float4(sc.xyz, 1.0f);
            }
        }
    }
    o = acc;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"circlesfx", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 ce = float2(_35_P[2], _35_P[3]) / 100.0f.xx;
    float2 dd = (u - ce) * float2(asp, 1.0f);
    float rr = length(dd);
    float k = rr * _35_P[0];
    float2 param_1 = ce + (((normalize(dd + 9.9999999747524270787835121154785e-07f.xx) * (floor(k) + 0.5f)) / _35_P[0].xx) / float2(asp, 1.0f));
    float4 s = tx(param_1);
    float4 _129;
    if (frac(k) < (1.0f - (_35_P[1] / 100.0f)))
    {
        _129 = s;
    }
    else
    {
        _129 = float4(0.0f, 0.0f, 0.0f, s.w);
    }
    o = _129;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"blow", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 _93;
    if (_49_P[2] < 0.5f)
    {
        _93 = float2(1.0f, 0.0f);
    }
    else
    {
        float2 _102;
        if (_49_P[2] < 1.5f)
        {
            _102 = float2(-1.0f, 0.0f);
        }
        else
        {
            bool2 _115 = (_49_P[2] < 2.5f).xx;
            _102 = float2(_115.x ? float2(0.0f, 1.0f).x : float2(0.0f, -1.0f).x, _115.y ? float2(0.0f, 1.0f).y : float2(0.0f, -1.0f).y);
        }
        _93 = _102;
    }
    float2 dr = _93;
    float4 acc = c;
    for (int i = 1; i <= 24; i++)
    {
        float k = float(i) / 24.0f;
        float2 q = u - (((dr * k) * _49_P[0]) * px);
        float2 param_1 = q;
        float4 a = tx(param_1);
        float2 param_2 = q - ((dr * px) * 2.0f);
        float4 b = tx(param_2);
        float3 param_3 = a.xyz;
        float3 param_4 = b.xyz;
        if (abs(lum(param_3) - lum(param_4)) > (_49_P[1] / 100.0f))
        {
            acc = float4(lerp(a.xyz, acc.xyz, (k * 0.60000002384185791015625f).xxx), 1.0f);
            break;
        }
    }
    o = acc;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"trails", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float4 h = H.SampleLevel(_H_sampler, u, 0.0f);
    o = float4(max(c.xyz, (h.xyz * _35_P[0]) / 100.0f.xxx), max(c.w, (h.w * _35_P[0]) / 100.0f));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"feedback", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _200_R : packoffset(c0);
    float _200_t : packoffset(c0.z);
    float _200_B : packoffset(c0.w);
    float _200_Bi : packoffset(c1);
    float _200_ri : packoffset(c1.y);
    float _200_KC : packoffset(c1.z);
    float _200_P[8] : packoffset(c2);
    float4 _200_C0 : packoffset(c10);
    float4 _200_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float3 hsv(float3 c)
{
    float4 K = float4(0.0f, -0.3333333432674407958984375f, 0.666666686534881591796875f, -1.0f);
    float4 p = lerp(float4(c.zy, K.wz), float4(c.yz, K.xy), step(c.z, c.y).xxxx);
    float4 q = lerp(float4(p.xyw, c.x), float4(c.x, p.yzx), step(p.x, c.x).xxxx);
    float d = q.x - min(q.w, q.y);
    return float3(abs(q.z + ((q.w - q.y) / ((6.0f * d) + 1.0000000133514319600180897396058e-10f))), d / (q.x + 1.0000000133514319600180897396058e-10f), q.x);
}

float3 rgb(float3 c)
{
    float3 p = abs((frac(c.xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx);
    return lerp(1.0f.xxx, clamp(p - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), c.y.xxx) * c.z;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _200_R;
    float asp = _200_R.x / _200_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float param_1 = (_200_P[2] * 3.1415927410125732421875f) / 180.0f;
    float2 q = 0.5f.xx + (mul(d / (_200_P[1] / 100.0f).xx, rot(param_1)) / float2(asp, 1.0f));
    float4 h = H.SampleLevel(_H_sampler, q, 0.0f);
    float3 param_2 = h.xyz;
    float3 hs = hsv(param_2);
    hs.x = frac(hs.x + (_200_P[3] / 360.0f));
    float3 param_3 = hs;
    float3 hc = (rgb(param_3) * _200_P[0]) / 100.0f.xxx;
    float3 param_4 = c.xyz;
    float k = step(_200_P[4] / 100.0f, lum(param_4)) * c.w;
    o = float4(lerp(hc, c.xyz, k.xxx), max(c.w, (h.w * _200_P[0]) / 100.0f));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"freeze", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float4 _77;
    if (_35_P[0] > 0.5f)
    {
        _77 = H.SampleLevel(_H_sampler, u, 0.0f);
    }
    else
    {
        _77 = c;
    }
    o = _77;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"stopmotion", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = H.SampleLevel(_H_sampler, u, 0.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"delayrgb", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float K = 16.0f;
    o = float4(HA.SampleLevel(_HA_sampler, float3(u, mod((_35_ri - _35_P[0]) + K, K)), 0.0f).x, HA.SampleLevel(_HA_sampler, float3(u, mod((_35_ri - _35_P[1]) + K, K)), 0.0f).y, HA.SampleLevel(_HA_sampler, float3(u, mod((_35_ri - _35_P[2]) + K, K)), 0.0f).z, c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"slitscan", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float K = 16.0f;
    float _80;
    if (_35_P[0] < 0.5f)
    {
        _80 = u.y;
    }
    else
    {
        _80 = u.x;
    }
    float cc = _80;
    o = HA.SampleLevel(_HA_sampler, float3(u, mod((_35_ri - floor((cc * _35_P[1]) + 0.5f)) + K, K)), 0.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"smoothtr", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _57_R : packoffset(c0);
    float _57_t : packoffset(c0.z);
    float _57_B : packoffset(c0.w);
    float _57_Bi : packoffset(c1);
    float _57_ri : packoffset(c1.y);
    float _57_KC : packoffset(c1.z);
    float _57_P[8] : packoffset(c2);
    float4 _57_C0 : packoffset(c10);
    float4 _57_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _57_R;
    float asp = _57_R.x / _57_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 q = ((u * _57_R) - (_57_R * 0.5f)) - float2(_57_P[0], _57_P[1]);
    float param_1 = ((-_57_P[3]) * 3.1415927410125732421875f) / 180.0f;
    q = mul(q, rot(param_1)) / (_57_P[2] / 100.0f).xx;
    q = (q + (_57_R * 0.5f)) / _57_R;
    bool _142 = any(bool2(q.x < 0.0f.xx.x, q.y < 0.0f.xx.y));
    bool _150;
    if (!_142)
    {
        _150 = any(bool2(q.x > 1.0f.xx.x, q.y > 1.0f.xx.y));
    }
    else
    {
        _150 = _142;
    }
    float4 _151;
    if (_150)
    {
        _151 = 0.0f.xxxx;
    }
    else
    {
        float2 param_2 = q;
        _151 = tx(param_2);
    }
    o = _151;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"shake", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float k = exp((-_50_B) * _50_P[1]) * _50_P[0];
    float2 param_1 = float2(_50_Bi, 1.0f);
    float2 param_2 = float2(_50_Bi, 2.0f);
    float2 off = ((float2(h1(param_1), h1(param_2)) - 0.5f.xx) * 2.0f) * k;
    float2 param_3 = u - (off * px);
    o = tx(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"shifty", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _122_R : packoffset(c0);
    float _122_t : packoffset(c0.z);
    float _122_B : packoffset(c0.w);
    float _122_Bi : packoffset(c1);
    float _122_ri : packoffset(c1.y);
    float _122_KC : packoffset(c1.z);
    float _122_P[8] : packoffset(c2);
    float4 _122_C0 : packoffset(c10);
    float4 _122_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _122_R;
    float asp = _122_R.x / _122_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float param_1 = (_122_P[4] * 3.1415927410125732421875f) / 180.0f;
    float2 dd = mul(u - 0.5f.xx, rot(param_1));
    float _176;
    if (_122_P[0] < 0.5f)
    {
        _176 = dd.y;
    }
    else
    {
        _176 = dd.x;
    }
    float cc = _176;
    float2 param_2 = float2(cc * _122_P[2], _122_t * _122_P[3]);
    float s = ((nz(param_2) - 0.5f) * _122_P[1]) / 50.0f;
    float2 _211;
    if (_122_P[0] < 0.5f)
    {
        _211 = float2(s, 0.0f);
    }
    else
    {
        _211 = float2(0.0f, s);
    }
    float2 param_3 = u + _211;
    o = tx(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"spacewarp", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _57_R : packoffset(c0);
    float _57_t : packoffset(c0.z);
    float _57_B : packoffset(c0.w);
    float _57_Bi : packoffset(c1);
    float _57_ri : packoffset(c1.y);
    float _57_KC : packoffset(c1.z);
    float _57_P[8] : packoffset(c2);
    float4 _57_C0 : packoffset(c10);
    float4 _57_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _57_R;
    float asp = _57_R.x / _57_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float w = ((sin(((r * _57_P[1]) * 3.1415927410125732421875f) - (_57_t * _57_P[2])) * _57_P[0]) / 100.0f) * 0.1500000059604644775390625f;
    float param_1 = w * 3.0f;
    float2 q = mul(d, rot(param_1)) * (1.0f + w);
    float2 param_2 = 0.5f.xx + (q / float2(asp, 1.0f));
    o = tx(param_2);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"reducto", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _79;
    if (_35_P[2] > 0.0f)
    {
        _79 = 0.5f - (0.5f * cos(((_35_t * 2.0f) * 3.1415927410125732421875f) / _35_P[2]));
    }
    else
    {
        _79 = 1.0f;
    }
    float k = _79;
    float2 g = max(1.0f, _35_P[0] * k).xx / _35_R;
    float2 param_1 = (floor(u / g) + 0.5f.xx) * g;
    float4 s = tx(param_1);
    float n = max(1.0f, _35_P[1] - 1.0f);
    o = float4(floor((s.xyz * n) + 0.5f.xxx) / n.xxx, s.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"lorez", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _79;
    if (_35_P[2] > 0.0f)
    {
        _79 = 0.5f - (0.5f * cos(((_35_t * 2.0f) * 3.1415927410125732421875f) / _35_P[2]));
    }
    else
    {
        _79 = 1.0f;
    }
    float k = _79;
    float2 g = max(1.0f, _35_P[0] * k).xx / _35_R;
    float2 param_1 = (floor(u / g) + 0.5f.xx) * g;
    float4 s = tx(param_1);
    float n = max(1.0f, _35_P[1] - 1.0f);
    o = float4(floor((s.xyz * n) + 0.5f.xxx) / n.xxx, s.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"vhs", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _115_R : packoffset(c0);
    float _115_t : packoffset(c0.z);
    float _115_B : packoffset(c0.w);
    float _115_Bi : packoffset(c1);
    float _115_ri : packoffset(c1.y);
    float _115_KC : packoffset(c1.z);
    float _115_P[8] : packoffset(c2);
    float4 _115_C0 : packoffset(c10);
    float4 _115_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _115_R;
    float asp = _115_R.x / _115_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float a = _115_P[0] / 100.0f;
    float2 q = u;
    float2 param_1 = float2(u.y * 8.0f, _115_t * 3.0f);
    float2 param_2 = float2(floor(u.y * 60.0f), floor(_115_t * 10.0f));
    q.x += ((((nz(param_1) - 0.5f) * 0.00999999977648258209228515625f) * a) + ((h1(param_2) < (0.02999999932944774627685546875f * a)) ? 0.0199999995529651641845703125f : 0.0f));
    float ab = _115_P[2] * px.x;
    float2 param_3 = q + float2(ab, 0.0f);
    float2 param_4 = q;
    float2 param_5 = q - float2(ab, 0.0f);
    float3 s = float3(tx(param_3).x, tx(param_4).y, tx(param_5).z);
    float3 param_6 = s;
    s = lerp(s, lum(param_6).xxx * float3(1.0f, 0.949999988079071044921875f, 0.85000002384185791015625f), (0.25f * a).xxx);
    s *= (1.0f - (((_115_P[1] / 100.0f) * 0.3499999940395355224609375f) * (0.5f + (0.5f * sin((u.y * _115_R.y) * 3.1415927410125732421875f)))));
    float2 param_7 = (u * _115_R) + _115_t.xx;
    s += (((h1(param_7) - 0.5f) * 0.07999999821186065673828125f) * a).xxx;
    float2 param_8 = q;
    o = float4(s, tx(param_8).w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"tva", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float a = _50_P[0] / 100.0f;
    float k = floor(_50_t * 12.0f);
    float2 q = u;
    float2 blk = floor(u * float2(16.0f, 9.0f));
    float2 param_1 = blk + k.xx;
    if (h1(param_1) < (a * 0.3499999940395355224609375f))
    {
        float2 param_2 = (blk + k.xx) + 1.0f.xx;
        float2 param_3 = (blk + k.xx) + 2.0f.xx;
        q += (((float2(h1(param_2), h1(param_3)) - 0.5f.xx) * 0.20000000298023223876953125f) * a);
    }
    float2 param_4 = float2(k, 3.0f);
    float ab = (a * 0.0199999995529651641845703125f) * (h1(param_4) - 0.300000011920928955078125f);
    float2 param_5 = q + float2(ab, 0.0f);
    float2 param_6 = q;
    float2 param_7 = q - float2(ab, 0.0f);
    float3 s = float3(tx(param_5).x, tx(param_6).y, tx(param_7).z);
    float2 param_8 = float2(k, 9.0f);
    if (h1(param_8) < (a * 0.1500000059604644775390625f))
    {
        s = 1.0f.xxx - s;
    }
    float2 param_9 = float2(floor((u.y * _50_R.y) / 2.0f), k);
    if (h1(param_9) < (a * 0.0500000007450580596923828125f))
    {
        float2 param_10 = u + k.xx;
        s = h1(param_10).xxx;
    }
    float2 param_11 = q;
    o = float4(s, tx(param_11).w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"cube", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float ax = ((_35_t * _35_P[0]) * 3.1415927410125732421875f) / 180.0f;
    float ay = ((_35_t * _35_P[1]) * 3.1415927410125732421875f) / 180.0f;
    float3x3 Rx = float3x3(float3(1.0f, 0.0f, 0.0f), float3(0.0f, cos(ax), -sin(ax)), float3(0.0f, sin(ax), cos(ax)));
    float3x3 Ry = float3x3(float3(cos(ay), 0.0f, sin(ay)), float3(0.0f, 1.0f, 0.0f), float3(-sin(ay), 0.0f, cos(ay)));
    float3x3 M = mul(Rx, Ry);
    float3 ro = mul(float3(0.0f, 0.0f, -3.0f), M);
    float3 rd = mul(normalize(float3(d, 1.60000002384185791015625f)), M);
    float s = (_35_P[2] / 100.0f) * 0.60000002384185791015625f;
    float3 iv = 1.0f.xxx / rd;
    float3 t0 = ((-s).xxx - ro) * iv;
    float3 t1 = (s.xxx - ro) * iv;
    float3 tmn = min(t0, t1);
    float3 tmx = max(t0, t1);
    float tn = max(max(tmn.x, tmn.y), tmn.z);
    float tf = min(min(tmx.x, tmx.y), tmx.z);
    o = float4((c.xyz * _35_P[3]) / 100.0f.xxx, (c.w * _35_P[3]) / 100.0f);
    if ((tn < tf) && (tn > 0.0f))
    {
        float3 p = ro + (rd * tn);
        float3 ap = abs(p);
        bool _237 = ap.x >= ap.y;
        bool _245;
        if (_237)
        {
            _245 = ap.x >= ap.z;
        }
        else
        {
            _245 = _237;
        }
        float2 fu;
        float3 nr;
        if (_245)
        {
            fu = p.zy;
            nr = float3(sign(p.x), 0.0f, 0.0f);
        }
        else
        {
            if (ap.y >= ap.z)
            {
                fu = p.xz;
                nr = float3(0.0f, sign(p.y), 0.0f);
            }
            else
            {
                fu = p.xy;
                nr = float3(0.0f, 0.0f, sign(p.z));
            }
        }
        float2 param_1 = ((fu / s.xx) * 0.5f) + 0.5f.xx;
        float4 s2 = tx(param_1);
        float sh = 0.449999988079071044921875f + (0.550000011920928955078125f * abs(dot(nr, normalize(mul(float3(0.300000011920928955078125f, 0.5f, -1.0f), M)))));
        o = float4(s2.xyz * sh, 1.0f);
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"sphere", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float s = (_35_P[1] / 100.0f) * 0.5f;
    o = float4((c.xyz * _35_P[2]) / 100.0f.xxx, (c.w * _35_P[2]) / 100.0f);
    if (r < s)
    {
        float z = sqrt((s * s) - (r * r));
        float3 n = float3(d, -z) / s.xxx;
        float lon = atan2(n.x, -n.z) + (((_35_t * _35_P[0]) * 3.1415927410125732421875f) / 180.0f);
        float lat = asin(clamp(n.y, -1.0f, 1.0f));
        float2 param_1 = float2(frac(lon / 6.283185482025146484375f), (lat / 3.1415927410125732421875f) + 0.5f);
        float4 s2 = tx(param_1);
        float sh = 0.3499999940395355224609375f + (0.64999997615814208984375f * max(0.0f, dot(n, float3(-0.33686077594757080078125f, 0.4210759699344635009765625f, -0.842151939868927001953125f))));
        o = float4(s2.xyz * sh, 1.0f);
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"fragment", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _57_R : packoffset(c0);
    float _57_t : packoffset(c0.z);
    float _57_B : packoffset(c0.w);
    float _57_Bi : packoffset(c1);
    float _57_ri : packoffset(c1.y);
    float _57_KC : packoffset(c1.z);
    float _57_P[8] : packoffset(c2);
    float4 _57_C0 : packoffset(c10);
    float4 _57_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _57_R;
    float asp = _57_R.x / _57_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = 0.0f.xxxx;
    int N = int(_57_P[0] + 0.5f);
    for (int i = 0; i < 16; i++)
    {
        if (i >= N)
        {
            break;
        }
        float a = (((float(i) / _57_P[0]) * 2.0f) * 3.1415927410125732421875f) + (((_57_t * _57_P[3]) * 3.1415927410125732421875f) / 180.0f);
        float2 ce = ((float2(cos(a), sin(a)) * _57_P[1]) / 100.0f.xx) * 0.5f;
        float param_1 = a;
        float2 q = mul(d - ce, rot(param_1)) / (_57_P[2] / 100.0f).xx;
        float2 qu = 0.5f.xx + (q / float2(asp, 1.0f));
        bool _176 = all(bool2(qu.x >= 0.0f.xx.x, qu.y >= 0.0f.xx.y));
        bool _183;
        if (_176)
        {
            _183 = all(bool2(qu.x <= 1.0f.xx.x, qu.y <= 1.0f.xx.y));
        }
        else
        {
            _183 = _176;
        }
        if (_183)
        {
            float2 param_2 = qu;
            float4 s2 = tx(param_2);
            o = lerp(o, s2, s2.w.xxxx);
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"iterate", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _57_R : packoffset(c0);
    float _57_t : packoffset(c0.z);
    float _57_B : packoffset(c0.w);
    float _57_Bi : packoffset(c1);
    float _57_ri : packoffset(c1.y);
    float _57_KC : packoffset(c1.z);
    float _57_P[8] : packoffset(c2);
    float4 _57_C0 : packoffset(c10);
    float4 _57_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _57_R;
    float asp = _57_R.x / _57_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = 0.0f.xxxx;
    int N = int(_57_P[0] + 0.5f);
    for (int i = 0; i < 16; i++)
    {
        if (i >= N)
        {
            break;
        }
        float k = float(i);
        float param_1 = (((k * _57_P[2]) * 3.1415927410125732421875f) / 180.0f) + (((_57_t * _57_P[3]) * 3.1415927410125732421875f) / 180.0f);
        float2 q = mul(d, rot(param_1)) / pow(_57_P[1] / 100.0f, k).xx;
        float2 qu = 0.5f.xx + (q / float2(asp, 1.0f));
        bool _163 = all(bool2(qu.x >= 0.0f.xx.x, qu.y >= 0.0f.xx.y));
        bool _170;
        if (_163)
        {
            _170 = all(bool2(qu.x <= 1.0f.xx.x, qu.y <= 1.0f.xx.y));
        }
        else
        {
            _170 = _163;
        }
        if (_170)
        {
            float2 param_2 = qu;
            float4 s2 = tx(param_2);
            o = lerp(o, s2, s2.w.xxxx);
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"lumawaves", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = float4(0.0f, 0.0f, 0.0f, 1.0f);
    for (int i = 0; i < 120; i++)
    {
        if (float(i) >= _49_P[0])
        {
            break;
        }
        float y0 = (float(i) + 0.5f) / _49_P[0];
        float2 param_1 = float2(u.x, y0);
        float4 s2 = tx(param_1);
        float3 param_2 = s2.xyz;
        float yy = y0 + ((lum(param_2) * _49_P[1]) / 100.0f);
        if ((abs(u.y - yy) * _49_R.y) < _49_P[2])
        {
            o = float4(lerp(1.0f.xxx, s2.xyz, (_49_P[3] / 100.0f).xxx), 1.0f);
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"particles", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = float4(0.0f, 0.0f, 0.0f, 1.0f);
    float cs = _50_R.y / _50_P[0];
    float2 p = u * _50_R;
    float2 id0 = floor(p / cs.xx);
    for (int i = -1; i <= 1; i++)
    {
        for (int j = -2; j <= 1; j++)
        {
            float2 id = id0 + float2(float(i), float(j));
            float2 param_1 = id;
            float ph = h1(param_1);
            float2 param_2 = id + 1.2999999523162841796875f.xx;
            float2 param_3 = id + 2.7000000476837158203125f.xx;
            float2 org = (id + float2(h1(param_2), h1(param_3))) * cs;
            float life = frac(((_50_t * _50_P[2]) / 100.0f) + ph);
            float2 pos = org + float2((sin(_50_t + (ph * 6.0f)) * _50_P[3]) * 0.100000001490116119384765625f, ((life * cs) * _50_P[3]) / 40.0f);
            if (length(p - pos) < _50_P[1])
            {
                float2 param_4 = org / _50_R;
                float4 s2 = tx(param_4);
                o = float4(s2.xyz * (1.0f - (life * 0.800000011920928955078125f)), 1.0f);
            }
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"pixspace", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float cs = _49_P[0];
    float2 p = u * _49_R;
    o = float4(0.0f, 0.0f, 0.0f, 1.0f);
    for (int k = 0; k < 16; k++)
    {
        float2 pp = p - float2(0.0f, (float(k) * cs) * 0.5f);
        float2 id = floor(pp / cs.xx);
        float2 param_1 = ((id + 0.5f.xx) * cs) / _49_R;
        float4 s2 = tx(param_1);
        float3 param_2 = s2.xyz;
        float hh = ((lum(param_2) * _49_P[1]) / 100.0f) * 8.0f;
        if (float(k) <= hh)
        {
            float2 f = frac(pp / cs.xx);
            float sh = (float(k) >= floor(hh)) ? 1.0f : 0.550000011920928955078125f;
            bool _169 = f.x > 0.0599999986588954925537109375f;
            bool _175;
            if (_169)
            {
                _175 = f.y > 0.0599999986588954925537109375f;
            }
            else
            {
                _175 = _169;
            }
            if (_175)
            {
                o = float4(s2.xyz * sh, 1.0f);
            }
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"pointgrid", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float tl = (_49_P[2] * 3.1415927410125732421875f) / 180.0f;
    float2 q = d;
    float zf = 1.0f + ((q.y * sin(tl)) * 1.5f);
    q = float2(q.x, q.y * cos(tl)) / zf.xx;
    float2 qu = 0.5f.xx + (q / float2(asp, 1.0f));
    float2 p = qu * _49_R;
    float2 id = floor(p / _49_P[0].xx);
    float2 f = frac(p / _49_P[0].xx) - 0.5f.xx;
    float2 param_1 = ((id + 0.5f.xx) * _49_P[0]) / _49_R;
    float4 s2 = tx(param_1);
    float3 param_2 = s2.xyz;
    float rad = ((0.5f * _49_P[1]) / 100.0f) * lerp(1.0f, lum(param_2), _49_P[3] / 100.0f);
    float4 _179;
    if (length(f) < rad)
    {
        _179 = float4(s2.xyz, 1.0f);
    }
    else
    {
        _179 = float4(0.0f, 0.0f, 0.0f, 1.0f);
    }
    o = _179;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"bendo", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float seg = 6.283185482025146484375f / _35_P[0];
    float a = atan2(d.y, d.x) + (_35_t * _35_P[2]);
    a = mod(a, seg);
    a = abs(a - (seg * 0.5f));
    float rr = r + (((sin(((a * _35_P[0]) * 2.0f) + _35_t) * _35_P[1]) / 100.0f) * 0.100000001490116119384765625f);
    float2 param_1 = 0.5f.xx + ((float2(cos(a), sin(a)) * rr) / float2(asp, 1.0f));
    o = tx(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_particles", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _173_R : packoffset(c0);
    float _173_t : packoffset(c0.z);
    float _173_B : packoffset(c0.w);
    float _173_Bi : packoffset(c1);
    float _173_ri : packoffset(c1.y);
    float _173_KC : packoffset(c1.z);
    float _173_P[8] : packoffset(c2);
    float4 _173_C0 : packoffset(c10);
    float4 _173_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float2 curl(float2 p)
{
    float2 param = p + float2(0.0f, 0.070000000298023223876953125f);
    float a = nz(param);
    float2 param_1 = p - float2(0.0f, 0.070000000298023223876953125f);
    float b = nz(param_1);
    float2 param_2 = p + float2(0.070000000298023223876953125f, 0.0f);
    float c2 = nz(param_2);
    float2 param_3 = p - float2(0.070000000298023223876953125f, 0.0f);
    float d2 = nz(param_3);
    return float2(a - b, d2 - c2) / 0.14000000059604644775390625f.xx;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _134 = p.x < 0.0f;
    bool _141;
    if (!_134)
    {
        _141 = p.y < 0.0f;
    }
    else
    {
        _141 = _134;
    }
    bool _148;
    if (!_141)
    {
        _148 = p.x > 1.0f;
    }
    else
    {
        _148 = _141;
    }
    bool _155;
    if (!_148)
    {
        _155 = p.y > 1.0f;
    }
    else
    {
        _155 = _148;
    }
    if (_155)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _173_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _248;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _248 = lum(param_5) * s.w;
        }
        else
        {
            _248 = s.w;
        }
        v = _248;
    }
    float k = max(_173_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _173_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _173_R;
    float asp = _173_R.x / _173_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_173_R.x / _173_R.y, 1.0f);
    float3 acc = 0.0f.xxx;
    float al = 0.0f;
    float spd = _173_P[2] / 100.0f;
    for (int L = 0; L < 4; L++)
    {
        float fl = float(L);
        float dep = 1.0f - (fl * 0.20000000298023223876953125f);
        float sc = _173_P[0] * (0.699999988079071044921875f + (fl * 0.5f));
        float2 param_1 = (u * 2.400000095367431640625f) + float2(fl * 3.099999904632568359375f, ((-_173_t) * 0.070000000298023223876953125f) * (0.300000011920928955078125f + spd));
        float2 wu = u + (((curl(param_1) * _173_P[3]) / 100.0f.xx) * 0.02999999932944774627685546875f);
        float2 q = (wu * AS) * sc;
        float rise = (((_173_t * spd) * 0.0500000007450580596923828125f) * sc) * dep;
        q.y -= rise;
        float2 id = floor(q);
        for (int j = -1; j <= 1; j++)
        {
            for (int i = -1; i <= 1; i++)
            {
                float2 cid = id + float2(float(i), float(j));
                float2 param_2 = cid + (fl * 17.299999237060546875f).xx;
                float h = h1(param_2);
                float2 param_3 = ((cid * 1.71000003814697265625f) + 3.099999904632568359375f.xx) + fl.xx;
                float h2 = h1(param_3);
                float2 param_4 = (cid + 9.3999996185302734375f.xx) - fl.xx;
                float h3 = h1(param_4);
                float rate = (0.180000007152557373046875f * (0.60000002384185791015625f + h)) * (0.25f + spd);
                float life = frac(h3 + (_173_t * rate));
                float2 pp = ((cid + 0.1500000059604644775390625f.xx) + (float2(h, h2) * 0.699999988079071044921875f)) + (((float2(sin((_173_t * (0.699999988079071044921875f + h2)) + (h * 6.280000209808349609375f)), cos((_173_t * (0.89999997615814208984375f + h)) + (h2 * 6.0f))) * 0.1599999964237213134765625f) * _173_P[3]) / 100.0f.xx);
                float2 pu = ((pp + float2(0.0f, rise)) / sc.xx) / AS;
                float2 eu = pu - float2(0.0f, (((life / rate) * spd) * 0.0500000007450580596923828125f) * dep);
                float2 param_5 = eu;
                float param_6 = _173_P[4];
                float param_7 = _173_P[5] / 100.0f;
                float param_8 = (_173_R.y / sc) * 0.5f;
                float em = MKD(param_5, param_6, param_7, param_8);
                if (em < 0.00999999977648258209228515625f)
                {
                    continue;
                }
                float2 param_9 = eu;
                float3 ic = tx(param_9).xyz;
                float2 vd = normalize(float2((((cos((_173_t * (0.699999988079071044921875f + h2)) + (h * 6.280000209808349609375f)) * 0.1599999964237213134765625f) * _173_P[3]) / 100.0f) * (0.699999988079071044921875f + h2), ((((spd * 0.0500000007450580596923828125f) * sc) * dep) * (1.0f / rate)) + 0.0199999995529651641845703125f));
                float2 dv = q - pp;
                float stch = 1.0f + ((spd * 1.60000002384185791015625f) * dep);
                float dq = (length(float2(dot(dv, float2(-vd.y, vd.x)), dot(dv, vd) / stch)) / sc) * _173_R.y;
                float s = (_173_P[1] * (0.449999988079071044921875f + (h2 * 0.89999997615814208984375f))) * dep;
                float env = sin(3.1415927410125732421875f * life);
                env *= env;
                float tw = 0.60000002384185791015625f + (0.4000000059604644775390625f * sin((_173_t * (3.0f + (h * 6.0f))) + (h2 * 20.0f)));
                float k = (((((exp(((-dq) * dq) / ((s * s) * 0.550000011920928955078125f)) * 2.599999904632568359375f) + (exp((-dq) / (s * 2.2000000476837158203125f)) * 0.300000011920928955078125f)) * em) * env) * tw) * dep;
                if ((L == 0) && (h > 0.7200000286102294921875f))
                {
                    float bs = min(s * 3.0f, (_173_R.y / sc) * 0.4199999868869781494140625f);
                    float bk = smoothstep(bs, bs * 0.86000001430511474609375f, dq);
                    bk *= (0.550000011920928955078125f + (0.449999988079071044921875f * smoothstep(bs * 0.60000002384185791015625f, bs * 0.949999988079071044921875f, dq)));
                    k = ((bk * em) * env) * 0.37999999523162841796875f;
                }
                acc += (lerp(_173_C0.xyz, (ic * 1.2000000476837158203125f) + (_173_C0.xyz * 0.3499999940395355224609375f), 0.5f.xxx) * k);
                al += k;
            }
        }
    }
    float4 param_10 = c;
    float3 param_11 = acc;
    float param_12 = min(1.0f, al);
    float param_13 = _173_P[6];
    float4 _916 = nmix(param_10, param_11, param_12, param_13);
    o = _916;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_fire", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _161_R : packoffset(c0);
    float _161_t : packoffset(c0.z);
    float _161_B : packoffset(c0.w);
    float _161_Bi : packoffset(c1);
    float _161_ri : packoffset(c1.y);
    float _161_KC : packoffset(c1.z);
    float _161_P[8] : packoffset(c2);
    float4 _161_C0 : packoffset(c10);
    float4 _161_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _161_R;
    float asp = _161_R.x / _161_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_161_R.x / _161_R.y, 1.0f);
    float4 F = H.SampleLevel(_H_sampler, u, 0.0f);
    float2 param_1 = ((u * AS) * float2(18.0f, 10.0f)) + float2(0.0f, (-_161_t) * 5.0f);
    float hn = nz(param_1);
    float T_1 = F.x * (0.800000011920928955078125f + (0.449999988079071044921875f * hn));
    float3 col;
    if (_161_P[7] < 0.5f)
    {
        float k = clamp(T_1 * 1.25f, 0.0f, 1.5f);
        col = (float3(1.0f, pow(k, 1.2999999523162841796875f) * 0.800000011920928955078125f, pow(k, 3.2000000476837158203125f) * 0.5f) * pow(k, 1.10000002384185791015625f)) * 4.19999980926513671875f;
        col *= smoothstep(0.02999999932944774627685546875f, 0.180000007152557373046875f, T_1);
    }
    else
    {
        col = lerp(0.0f.xxx, _161_C1.xyz * 0.550000011920928955078125f, smoothstep(0.039999999105930328369140625f, 0.2199999988079071044921875f, T_1).xxx);
        col = lerp(col, _161_C1.xyz * 1.39999997615814208984375f, smoothstep(0.180000007152557373046875f, 0.449999988079071044921875f, T_1).xxx);
        col = lerp(col, _161_C0.xyz * 2.0f, smoothstep(0.4199999868869781494140625f, 0.75f, T_1).xxx);
        col = lerp(col, float3(2.7999999523162841796875f, 2.599999904632568359375f, 2.2000000476837158203125f), smoothstep(0.75f, 1.10000002384185791015625f, T_1).xxx);
    }
    float2 g = ((u * AS) * float2(38.0f, 20.0f)) + float2(0.0f, (-_161_t) * (1.60000002384185791015625f + ((_161_P[1] / 100.0f) * 2.0f)));
    float2 id = floor(g);
    float2 f = frac(g) - 0.5f.xx;
    float2 param_2 = id;
    float r0 = h1(param_2);
    float2 param_3 = id + 7.30000019073486328125f.xx;
    float r1 = h1(param_3);
    float2 eo = (float2(r0 - 0.5f, r1 - 0.5f) * 0.60000002384185791015625f) + float2(sin((_161_t * 3.0f) + (r0 * 20.0f)) * 0.119999997317790985107421875f, 0.0f);
    float d_1 = length((f - eo) * float2(1.0f, 0.550000011920928955078125f));
    float src = H.SampleLevel(_H_sampler, u - float2(0.0f, 0.0599999986588954925537109375f), 0.0f).x;
    float on = (step(0.930000007152557373046875f, r0) * smoothstep(0.1500000059604644775390625f, 0.5f, src)) * (1.0f - smoothstep(0.60000002384185791015625f, 1.0f, T_1));
    col += ((((float3(1.0f, 0.449999988079071044921875f, 0.07999999821186065673828125f) * exp(((-d_1) * d_1) * 90.0f)) * on) * 3.0f) * (0.5f + (0.5f * sin((_161_t * 9.0f) + (r1 * 30.0f)))));
    col *= (_161_P[3] / 100.0f);
    float al = smoothstep(0.039999999105930328369140625f, 0.3499999940395355224609375f, T_1);
    float3 _437;
    if (_161_P[6] < 0.5f)
    {
        _437 = col;
    }
    else
    {
        _437 = col / max(al, 0.00999999977648258209228515625f).xxx;
    }
    float4 param_4 = c;
    float3 param_5 = _437;
    float param_6 = al;
    float param_7 = _161_P[6];
    float4 _457 = nmix(param_4, param_5, param_6, param_7);
    o = _457;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_fire#sim", "sim", R"FX(cbuffer UB : register(b0)
{
    float2 _159_R : packoffset(c0);
    float _159_t : packoffset(c0.z);
    float _159_B : packoffset(c0.w);
    float _159_Bi : packoffset(c1);
    float _159_ri : packoffset(c1.y);
    float _159_KC : packoffset(c1.z);
    float _159_P[8] : packoffset(c2);
    float4 _159_C0 : packoffset(c10);
    float4 _159_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float2 curl(float2 p)
{
    float2 param = p + float2(0.0f, 0.070000000298023223876953125f);
    float a = nz(param);
    float2 param_1 = p - float2(0.0f, 0.070000000298023223876953125f);
    float b = nz(param_1);
    float2 param_2 = p + float2(0.070000000298023223876953125f, 0.0f);
    float c2 = nz(param_2);
    float2 param_3 = p - float2(0.070000000298023223876953125f, 0.0f);
    float d2 = nz(param_3);
    return float2(a - b, d2 - c2) / 0.14000000059604644775390625f.xx;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _119 = p.x < 0.0f;
    bool _126;
    if (!_119)
    {
        _126 = p.y < 0.0f;
    }
    else
    {
        _126 = _119;
    }
    bool _133;
    if (!_126)
    {
        _133 = p.x > 1.0f;
    }
    else
    {
        _133 = _126;
    }
    bool _140;
    if (!_133)
    {
        _140 = p.y > 1.0f;
    }
    else
    {
        _140 = _133;
    }
    if (_140)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _159_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _234;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _234 = lum(param_5) * s.w;
        }
        else
        {
            _234 = s.w;
        }
        v = _234;
    }
    float k = max(_159_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _159_R;
    float asp = _159_R.x / _159_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_159_R.x / _159_R.y, 1.0f);
    float spd = _159_P[1] / 100.0f;
    float tur = _159_P[2] / 100.0f;
    float2 param_1 = ((u * AS) * 3.5f) + float2(0.0f, ((-_159_t) * 0.699999988079071044921875f) * (0.300000011920928955078125f + spd));
    float2 param_2 = ((u * AS) * 10.0f) + float2(_159_t * 0.5f, (-_159_t) * 1.5f);
    float2 vel = (float2(0.0f, 0.0041999998502433300018310546875f * (0.300000011920928955078125f + spd)) + (((curl(param_1) * 0.0010999999940395355224609375f) * tur) * (0.300000011920928955078125f + spd))) + ((curl(param_2) * 0.000600000028498470783233642578125f) * tur);
    float2 param_3 = float2(frac(_159_t * 7.13000011444091796875f) * 91.0f, 3.7000000476837158203125f);
    float2 param_4 = float2(frac(_159_t * 5.309999942779541015625f) * 77.0f, 9.1000003814697265625f);
    float2 jt = float2(h1(param_3), h1(param_4)) - 0.5f.xx;
    float2 bu = (u - ((vel * float2(1.0f / AS.x, 1.0f)) * (1.0f + (jt.x * 0.89999997615814208984375f)))) + ((float2(jt.y, jt.x) * px) * 1.5f);
    float4 pv = (H.SampleLevel(_H_sampler, bu, 0.0f) * 0.60000002384185791015625f) + ((((H.SampleLevel(_H_sampler, bu + float2(px.x, 0.0f), 0.0f) + H.SampleLevel(_H_sampler, bu - float2(px.x, 0.0f), 0.0f)) + H.SampleLevel(_H_sampler, bu + float2(0.0f, px.y), 0.0f)) + H.SampleLevel(_H_sampler, bu - float2(0.0f, px.y), 0.0f)) * 0.100000001490116119384765625f);
    float2 param_5 = ((u * AS) * 14.0f) + float2(0.0f, (-_159_t) * 3.0f);
    float cool = lerp(0.07500000298023223876953125f, 0.0089999996125698089599609375f, _159_P[0] / 100.0f) * (0.60000002384185791015625f + (0.89999997615814208984375f * nz(param_5)));
    float heat = max((pv.x * (1.0f - cool)) - (cool * 0.1500000059604644775390625f), 0.0f);
    float2 param_6 = u;
    float param_7 = _159_P[4];
    float param_8 = _159_P[5] / 100.0f;
    float2 param_9 = ((u * AS) * 35.0f) + float2(_159_t * 2.0f, (-_159_t) * 9.0f);
    float em = MK(param_6, param_7, param_8) * (0.300000011920928955078125f + (0.550000011920928955078125f * nz(param_9)));
    heat = max(heat, em);
    o = float4(min(heat, 1.5f), 0.0f, 0.0f, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_fur", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 st = 1.0f.xx / _114_R;
    float th = _114_P[5] / 100.0f;
    float2 g = 0.0f.xx;
    for (int k = 1; k <= 3; k++)
    {
        float rk = (_114_P[0] * float(k)) / 3.0f;
        float2 param_1 = u + float2(st.x * rk, 0.0f);
        float param_2 = _114_P[4];
        float param_3 = th;
        float2 param_4 = u - float2(st.x * rk, 0.0f);
        float param_5 = _114_P[4];
        float param_6 = th;
        float2 param_7 = u + float2(0.0f, st.y * rk);
        float param_8 = _114_P[4];
        float param_9 = th;
        float2 param_10 = u - float2(0.0f, st.y * rk);
        float param_11 = _114_P[4];
        float param_12 = th;
        g += (float2(MK(param_1, param_2, param_3) - MK(param_4, param_5, param_6), MK(param_7, param_8, param_9) - MK(param_10, param_11, param_12)) / float(k).xx);
    }
    float g0 = g.x;
    float g1 = g.y;
    float2 nrm = -float2(g0, g1);
    float2 _420;
    if (length(nrm) > 0.00999999977648258209228515625f)
    {
        _420 = normalize(nrm);
    }
    else
    {
        _420 = float2(0.0f, 1.0f);
    }
    nrm = _420;
    float2 dir = normalize(lerp(nrm, float2(0.0f, -1.0f), (_114_P[3] / 100.0f).xx) + float2(((sin((_114_t * 1.7000000476837158203125f) + (u.y * 8.0f)) * 0.25f) * _114_P[2]) / 100.0f, 0.0f));
    float hair = 0.0f;
    float3 hc = 0.0f.xxx;
    for (int k_1 = 0; k_1 < 16; k_1++)
    {
        float fk = float(k_1) / 16.0f;
        float2 s = u - (((dir * fk) * _114_P[0]) * st);
        float2 param_13 = s;
        float param_14 = _114_P[4];
        float param_15 = th;
        float base = MK(param_13, param_14, param_15);
        if (base < 0.5f)
        {
            continue;
        }
        float2 param_16 = floor((s * _114_R) / (1.7999999523162841796875f / (_114_P[1] / 100.0f)).xx);
        float n = h1(param_16);
        if (n > ((fk * 1.019999980926513671875f) + 0.100000001490116119384765625f))
        {
            hair = max(hair, 1.0f - (fk * 0.85000002384185791015625f));
            float2 param_17 = s;
            hc = lerp(tx(param_17).xyz * (0.550000011920928955078125f + (0.449999988079071044921875f * (1.0f - fk))), _114_C0.xyz, (fk * 0.699999988079071044921875f).xxx);
        }
    }
    float2 param_18 = u;
    float param_19 = _114_P[4];
    float param_20 = th;
    float inside = MK(param_18, param_19, param_20);
    float3 _563;
    if (hair > 0.0f)
    {
        _563 = hc;
    }
    else
    {
        float2 param_21 = u;
        _563 = tx(param_21).xyz * 0.0f;
    }
    float3 col = _563;
    float4 param_22 = c;
    float3 param_23 = col * hair;
    float param_24 = max(hair, 0.0f);
    float param_25 = _114_P[6];
    float4 _586 = nmix(param_22, param_23, param_24, param_25);
    o = _586;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_plexus", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _121_R : packoffset(c0);
    float _121_t : packoffset(c0.z);
    float _121_B : packoffset(c0.w);
    float _121_Bi : packoffset(c1);
    float _121_ri : packoffset(c1.y);
    float _121_KC : packoffset(c1.z);
    float _121_P[8] : packoffset(c2);
    float4 _121_C0 : packoffset(c10);
    float4 _121_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _80 = p.x < 0.0f;
    bool _88;
    if (!_80)
    {
        _88 = p.y < 0.0f;
    }
    else
    {
        _88 = _80;
    }
    bool _96;
    if (!_88)
    {
        _96 = p.x > 1.0f;
    }
    else
    {
        _96 = _88;
    }
    bool _103;
    if (!_96)
    {
        _103 = p.y > 1.0f;
    }
    else
    {
        _103 = _96;
    }
    if (_103)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _121_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _196;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _196 = lum(param_5) * s.w;
        }
        else
        {
            _196 = s.w;
        }
        v = _196;
    }
    float k = max(_121_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _121_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _121_R;
    float asp = _121_R.x / _121_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_121_R.x / _121_R.y, 1.0f);
    float sc = _121_P[0];
    float2 q = (u * AS) * sc;
    float2 id = floor(q);
    float3 acc = 0.0f.xxx;
    float spd = _121_P[2] / 100.0f;
    float px2 = _121_R.y / sc;
    int n = 0;
    float2 pts[9];
    float on[9];
    for (int y = -1; y <= 1; y++)
    {
        for (int x = -1; x <= 1; x++)
        {
            float2 ci = id + float2(float(x), float(y));
            float2 param_1 = ci + 9.0f.xx;
            float2 param_2 = ci + 2.0f.xx;
            float2 ph = float2(h1(param_1), h1(param_2)) * 6.280000209808349609375f;
            float2 param_3 = ci;
            float2 param_4 = ci + 4.0f.xx;
            float2 fr = (0.60000002384185791015625f.xx + float2(h1(param_3), h1(param_4))) * spd;
            float2 pp = (ci + 0.5f.xx) + (sin(((fr * _121_t) * 1.39999997615814208984375f) + ph) * 0.37999999523162841796875f);
            pts[n] = pp;
            float2 param_5 = (pp / sc.xx) / AS;
            float param_6 = _121_P[5];
            float param_7 = _121_P[6] / 100.0f;
            float param_8 = px2 * 0.3499999940395355224609375f;
            on[n] = MKD(param_5, param_6, param_7, param_8);
            n++;
        }
    }
    float lim = (_121_P[1] / 100.0f) * 1.60000002384185791015625f;
    for (int i = 0; i < 9; i++)
    {
        float m1 = on[i];
        if (m1 < 0.0500000007450580596923828125f)
        {
            continue;
        }
        float dpt = length(q - pts[i]) * px2;
        float2 param_9 = id;
        float tw = 0.75f + (0.25f * sin(((_121_t * 3.0f) + float(i)) + (h1(param_9) * 9.0f)));
        acc += ((((_121_C0.xyz * m1) * tw) * ((exp(((-dpt) * dpt) / (_121_P[3] * _121_P[3])) * 2.599999904632568359375f) + (exp((-dpt) / (_121_P[3] * 3.0f)) * 0.25f))) + (((1.0f.xxx * m1) * exp(((-dpt) * dpt) / ((_121_P[3] * _121_P[3]) * 0.1500000059604644775390625f))) * 1.2000000476837158203125f));
        int _616 = i + 1;
        for (int j = _616; j < 9; j++)
        {
            float m2 = on[j];
            if (m2 < 0.0500000007450580596923828125f)
            {
                continue;
            }
            float2 a = pts[i];
            float2 b = pts[j];
            float L = length(b - a);
            if (L > lim)
            {
                continue;
            }
            float2 pa = q - a;
            float2 ba = b - a;
            float hh = clamp(dot(pa, ba) / dot(ba, ba), 0.0f, 1.0f);
            float dl = length(pa - (ba * hh)) * px2;
            float fade = smoothstep(lim, lim * 0.3499999940395355224609375f, L);
            acc += ((((_121_C0.xyz * m1) * m2) * fade) * ((exp(((-dl) * dl) / (_121_P[4] * _121_P[4])) * 1.2999999523162841796875f) + (exp((-dl) / (_121_P[4] * 4.0f)) * 0.119999997317790985107421875f)));
        }
    }
    float3 param_10 = acc;
    float4 param_11 = c;
    float3 param_12 = acc;
    float param_13 = min(1.0f, lum(param_10));
    float param_14 = _121_P[7];
    float4 _735 = nmix(param_11, param_12, param_13, param_14);
    o = _735;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_smoke", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _242_R : packoffset(c0);
    float _242_t : packoffset(c0.z);
    float _242_B : packoffset(c0.w);
    float _242_Bi : packoffset(c1);
    float _242_ri : packoffset(c1.y);
    float _242_KC : packoffset(c1.z);
    float _242_P[8] : packoffset(c2);
    float4 _242_C0 : packoffset(c10);
    float4 _242_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _242_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _242_R;
    float asp = _242_R.x / _242_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float D0 = H.SampleLevel(_H_sampler, u, 0.0f).x;
    float2 SA = float2(_242_R.x / _242_R.y, 1.0f);
    float2 wq = ((u * SA) * 5.0f) + float2(0.0f, (-_242_t) * 0.449999988079071044921875f);
    float2 param_1 = wq + float2(_242_t * 0.070000000298023223876953125f, 0.0f);
    float _334 = fbm(param_1);
    float2 param_2 = (wq + float2(5.19999980926513671875f, 1.2999999523162841796875f)) - (_242_t * 0.0500000007450580596923828125f).xx;
    float _347 = fbm(param_2);
    float2 wr = float2(_334, _347);
    float2 param_3 = ((wq * 1.89999997615814208984375f) + (wr * 2.2000000476837158203125f)) + (D0 * 1.39999997615814208984375f).xx;
    float _363 = fbm(param_3);
    float det = _363;
    float2 param_4 = (((u * SA) * 22.0f) + (wr * 3.0f)) - float2(0.0f, _242_t * 0.89999997615814208984375f);
    float _389 = fbm(param_4);
    float D = (D0 * (0.25f + (1.35000002384185791015625f * det))) * (0.85000002384185791015625f + (0.300000011920928955078125f * _389));
    float2 ld = (float2(-0.481918752193450927734375f, 0.87621593475341796875f) * px) * 6.0f;
    float sh = 0.0f;
    for (int i = 1; i <= 8; i++)
    {
        sh += (H.SampleLevel(_H_sampler, u + (ld * float(i)), 0.0f).x * (1.0f - (float(i) / 10.0f)));
    }
    float Tl = exp((-sh) * 0.5f);
    float powder = 1.0f - exp((-D) * 2.400000095367431640625f);
    float al = 1.0f - exp((-D) * 1.7000000476837158203125f);
    float3 col = (_242_C0.xyz * 0.20000000298023223876953125f) + (((float3(1.0f, 0.9700000286102294921875f, 0.930000007152557373046875f) * _242_C0.xyz) * Tl) * (0.550000011920928955078125f + (0.60000002384185791015625f * powder)));
    float2 param_5 = u - float2(0.0f, 0.0350000001490116119384765625f);
    float param_6 = 5.0f;
    float3 src = blur(param_5, param_6).xyz;
    col += (((src * 0.449999988079071044921875f) * exp((-D) * 0.699999988079071044921875f)) * (0.4000000059604644775390625f + (0.60000002384185791015625f * Tl)));
    float2 param_7 = (u * _242_R) / 34.0f.xx;
    col *= (0.89999997615814208984375f + (0.20000000298023223876953125f * nz(param_7)));
    float3 _513;
    if (_242_P[6] < 0.5f)
    {
        _513 = col * al;
    }
    else
    {
        _513 = col;
    }
    float4 param_8 = c;
    float3 param_9 = _513;
    float param_10 = al;
    float param_11 = _242_P[6];
    float4 _530 = nmix(param_8, param_9, param_10, param_11);
    o = _530;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_smoke#sim", "sim", R"FX(cbuffer UB : register(b0)
{
    float2 _159_R : packoffset(c0);
    float _159_t : packoffset(c0.z);
    float _159_B : packoffset(c0.w);
    float _159_Bi : packoffset(c1);
    float _159_ri : packoffset(c1.y);
    float _159_KC : packoffset(c1.z);
    float _159_P[8] : packoffset(c2);
    float4 _159_C0 : packoffset(c10);
    float4 _159_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float2 curl(float2 p)
{
    float2 param = p + float2(0.0f, 0.070000000298023223876953125f);
    float a = nz(param);
    float2 param_1 = p - float2(0.0f, 0.070000000298023223876953125f);
    float b = nz(param_1);
    float2 param_2 = p + float2(0.070000000298023223876953125f, 0.0f);
    float c2 = nz(param_2);
    float2 param_3 = p - float2(0.070000000298023223876953125f, 0.0f);
    float d2 = nz(param_3);
    return float2(a - b, d2 - c2) / 0.14000000059604644775390625f.xx;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _119 = p.x < 0.0f;
    bool _126;
    if (!_119)
    {
        _126 = p.y < 0.0f;
    }
    else
    {
        _126 = _119;
    }
    bool _133;
    if (!_126)
    {
        _133 = p.x > 1.0f;
    }
    else
    {
        _133 = _126;
    }
    bool _140;
    if (!_133)
    {
        _140 = p.y > 1.0f;
    }
    else
    {
        _140 = _133;
    }
    if (_140)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _159_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _234;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _234 = lum(param_5) * s.w;
        }
        else
        {
            _234 = s.w;
        }
        v = _234;
    }
    float k = max(_159_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _159_R;
    float asp = _159_R.x / _159_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_159_R.x / _159_R.y, 1.0f);
    float spd = _159_P[1] / 100.0f;
    float wp = _159_P[3] / 100.0f;
    float2 param_1 = ((u * AS) * 1.7999999523162841796875f) + float2(_159_t * 0.0500000007450580596923828125f, ((-_159_t) * 0.25f) * (0.300000011920928955078125f + spd));
    float2 param_2 = ((u * AS) * 5.0f) + float2((-_159_t) * 0.20000000298023223876953125f, (-_159_t) * 0.5f);
    float2 param_3 = ((u * AS) * 12.0f) + float2(_159_t * 0.4000000059604644775390625f, (-_159_t) * 1.39999997615814208984375f);
    float2 vel = ((float2(0.0f, 0.00319999991916120052337646484375f * (0.300000011920928955078125f + spd)) + (((curl(param_1) * 0.0030000000260770320892333984375f) * wp) * (0.300000011920928955078125f + spd))) + ((curl(param_2) * 0.001599999959580600261688232421875f) * wp)) + ((curl(param_3) * 0.0010999999940395355224609375f) * wp);
    float2 param_4 = float2(frac(_159_t * 7.13000011444091796875f) * 91.0f, 3.7000000476837158203125f);
    float2 param_5 = float2(frac(_159_t * 5.309999942779541015625f) * 77.0f, 9.1000003814697265625f);
    float2 jt = float2(h1(param_4), h1(param_5)) - 0.5f.xx;
    float2 bu = (u - ((vel * float2(1.0f / AS.x, 1.0f)) * (1.0f + (jt.x * 0.89999997615814208984375f)))) + ((float2(jt.y, jt.x) * px) * 1.5f);
    float4 pv = (H.SampleLevel(_H_sampler, bu, 0.0f) * 0.519999980926513671875f) + ((((H.SampleLevel(_H_sampler, bu + float2(px.x, 0.0f), 0.0f) + H.SampleLevel(_H_sampler, bu - float2(px.x, 0.0f), 0.0f)) + H.SampleLevel(_H_sampler, bu + float2(0.0f, px.y), 0.0f)) + H.SampleLevel(_H_sampler, bu - float2(0.0f, px.y), 0.0f)) * 0.119999997317790985107421875f);
    float dec = lerp(0.02500000037252902984619140625f, 0.0030000000260770320892333984375f, _159_P[0] / 100.0f);
    float den = max((pv.x * (1.0f - dec)) - 0.0007999999797903001308441162109375f, 0.0f);
    float2 param_6 = u;
    float param_7 = _159_P[4];
    float param_8 = _159_P[5] / 100.0f;
    float2 param_9 = float2((u.x * AS.x) * 5.0f, (_159_t * 1.2999999523162841796875f) * (0.300000011920928955078125f + spd));
    float2 param_10 = ((u * AS) * 14.0f) + float2(0.0f, (-_159_t) * 3.0f);
    float em = ((((MK(param_6, param_7, param_8) * smoothstep(0.5f, 0.85000002384185791015625f, nz(param_9))) * smoothstep(0.300000011920928955078125f, 0.75f, nz(param_10))) * 0.3499999940395355224609375f) * _159_P[2]) / 100.0f;
    o = float4(min(den + em, 2.0f), 0.0f, 0.0f, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_warp", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 ce = float2(_99_P[3], _99_P[4]) / 100.0f.xx;
    float ln = (_99_P[0] / 100.0f) * (1.0f + (((_99_P[2] / 100.0f) * 0.4000000059604644775390625f) * sin(_99_t * 3.0f)));
    float3 acc = 0.0f.xxx;
    float al = 0.0f;
    for (int k = 1; k <= 24; k++)
    {
        float fk = float(k) / 24.0f;
        float2 s = lerp(u, ce, (fk * ln).xx);
        float2 param_1 = s;
        float param_2 = _99_P[5];
        float param_3 = _99_P[6] / 100.0f;
        float m0 = MK(param_1, param_2, param_3);
        float wv = (1.0f - fk) * m0;
        float2 param_4 = s;
        acc += ((tx(param_4).xyz + (_99_C0.xyz * 0.300000011920928955078125f)) * wv);
        al += wv;
    }
    acc = (((acc / 24.0f.xxx) * _99_P[1]) / 100.0f.xxx) * 2.5f;
    al = clamp((((al / 24.0f) * _99_P[1]) / 100.0f) * 3.0f, 0.0f, 1.0f);
    float4 param_5 = c;
    float3 param_6 = acc;
    float param_7 = al;
    float param_8 = _99_P[7];
    float4 _411 = nmix(param_5, param_6, param_7, param_8);
    o = _411;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_lightning", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _209_R : packoffset(c0);
    float _209_t : packoffset(c0.z);
    float _209_B : packoffset(c0.w);
    float _209_Bi : packoffset(c1);
    float _209_ri : packoffset(c1.y);
    float _209_KC : packoffset(c1.z);
    float _209_P[8] : packoffset(c2);
    float4 _209_C0 : packoffset(c10);
    float4 _209_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _170 = p.x < 0.0f;
    bool _177;
    if (!_170)
    {
        _177 = p.y < 0.0f;
    }
    else
    {
        _177 = _170;
    }
    bool _184;
    if (!_177)
    {
        _184 = p.x > 1.0f;
    }
    else
    {
        _184 = _177;
    }
    bool _191;
    if (!_184)
    {
        _191 = p.y > 1.0f;
    }
    else
    {
        _191 = _184;
    }
    if (_191)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _209_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _281;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _281 = lum(param_5) * s.w;
        }
        else
        {
            _281 = s.w;
        }
        v = _281;
    }
    float k = max(_209_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float SDF(float2 p, float m, float th, float rp)
{
    float2 q = 1.0f.xx / _209_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float ins = step(0.5f, MK(param, param_1, param_2));
    float best = rp;
    for (int i = 0; i < 20; i++)
    {
        float a = float(i) * 0.31415998935699462890625f;
        float2 dir = float2(cos(a), sin(a)) * q;
        float lo = 0.0f;
        float hi = -1.0f;
        for (int k = 1; k <= 7; k++)
        {
            float rr = (rp * float(k)) / 7.0f;
            if (rr >= best)
            {
                break;
            }
            float2 param_3 = p + (dir * rr);
            float param_4 = m;
            float param_5 = th;
            if (step(0.5f, MK(param_3, param_4, param_5)) != ins)
            {
                hi = rr;
                break;
            }
            lo = rr;
        }
        if (hi > 0.0f)
        {
            for (int b = 0; b < 4; b++)
            {
                float mi = (lo + hi) * 0.5f;
                float2 param_6 = p + (dir * mi);
                float param_7 = m;
                float param_8 = th;
                if (step(0.5f, MK(param_6, param_7, param_8)) != ins)
                {
                    hi = mi;
                }
                else
                {
                    lo = mi;
                }
            }
            best = min(best, hi);
        }
    }
    float _494;
    if (ins > 0.5f)
    {
        _494 = best;
    }
    else
    {
        _494 = -best;
    }
    return _494;
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _209_R;
    float asp = _209_R.x / _209_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float rd = _209_P[3];
    float2 param_1 = u;
    float param_2 = _209_P[4];
    float param_3 = _209_P[5] / 100.0f;
    float param_4 = rd * 1.0499999523162841796875f;
    float sd = SDF(param_1, param_2, param_3, param_4);
    float band = smoothstep(rd, rd * 0.25f, -sd) * smoothstep((-rd) * 0.3499999940395355224609375f, rd * 0.0500000007450580596923828125f, -sd);
    float2 AS = float2(_209_R.x / _209_R.y, 1.0f);
    float3 acc = 0.0f.xxx;
    float rate = _209_P[1] / 100.0f;
    for (int i = 0; i < 3; i++)
    {
        float fi = float(i);
        float st = floor(((_209_t * rate) * (9.0f + (fi * 4.0f))) + (fi * 7.0f));
        float2 param_5 = float2(st, fi + 0.5f);
        float fl = step(0.300000011920928955078125f, h1(param_5));
        float2 param_6 = float2(st, 1.0f + fi);
        float2 param_7 = float2(fi + 2.0f, st);
        float2 p2 = ((u * AS) * (3.5f + (fi * 2.2000000476837158203125f))) + (float2(h1(param_6), h1(param_7)) * 20.0f);
        float2 param_8 = p2;
        float _652 = fbm(param_8);
        float2 param_9 = (p2 * 3.099999904632568359375f) + 9.0f.xx;
        float _659 = fbm(param_9);
        float v = _652 + ((((_659 - 0.5f) * _209_P[0]) / 100.0f) * 0.449999988079071044921875f);
        float dp = abs(v - 0.5f) / max(length(float2(ddx(v), ddy(v))), 9.9999997473787516355514526367188e-06f);
        float w = _209_P[2] * (1.0f - (fi * 0.25f));
        float2 param_10 = (p2 * 0.449999988079071044921875f) + (st * 1.7000000476837158203125f).xx;
        float gate = smoothstep(0.3499999940395355224609375f, 0.60000002384185791015625f, nz(param_10));
        acc += (((((float3(1.5f, 1.5f, 1.7000000476837158203125f) * exp(((-dp) * dp) / ((w * w) * 0.5f))) * 2.2000000476837158203125f) + ((_209_C0.xyz * exp((-dp) / (w * 5.0f))) * 0.89999997615814208984375f)) * fl) * gate);
        float2 param_11 = ((p2 * 2.2999999523162841796875f) + 13.0f.xx) + fi.xx;
        float _745 = fbm(param_11);
        float2 param_12 = (p2 * 6.099999904632568359375f) + 3.0f.xx;
        float _752 = fbm(param_12);
        float vb = _745 + ((((_752 - 0.5f) * _209_P[0]) / 100.0f) * 0.4000000059604644775390625f);
        float db = abs(vb - 0.5f) / max(length(float2(ddx(vb), ddy(vb))), 9.9999997473787516355514526367188e-06f);
        float2 param_13 = ((p2 * 0.89999997615814208984375f) + (st * 2.2999999523162841796875f).xx) + 4.0f.xx;
        float2 param_14 = float2(floor((_209_t * rate) * 30.0f), fi + 9.0f);
        float gb = (smoothstep(0.5f, 0.7200000286102294921875f, nz(param_13)) * gate) * step(0.449999988079071044921875f, h1(param_14));
        acc += (((((float3(1.2999999523162841796875f, 1.35000002384185791015625f, 1.60000002384185791015625f) * exp(((-db) * db) / ((w * w) * 0.180000007152557373046875f))) * 1.39999997615814208984375f) + ((_209_C0.xyz * exp((-db) / (w * 3.0f))) * 0.5f)) * fl) * gb);
    }
    acc *= band;
    float fsh = 0.0f;
    for (int i_1 = 0; i_1 < 3; i_1++)
    {
        float fi_1 = float(i_1);
        float st_1 = floor(((_209_t * rate) * (9.0f + (fi_1 * 4.0f))) + (fi_1 * 7.0f));
        float2 param_15 = float2(st_1, fi_1 + 0.5f);
        float2 param_16 = float2(st_1, fi_1 + 3.0f);
        fsh += (step(0.300000011920928955078125f, h1(param_15)) * (0.5f + (0.5f * h1(param_16))));
    }
    fsh = (fsh / 3.0f) * smoothstep(rd * 2.0f, 0.0f, -sd);
    float3 fl3 = ((c.xyz * 0.550000011920928955078125f) + (_209_C0.xyz * 0.119999997317790985107421875f)) * fsh;
    float3 param_17 = acc;
    float3 param_18 = fl3;
    float4 param_19 = c;
    float3 param_20 = acc + fl3;
    float param_21 = min(1.0f, lum(param_17) + lum(param_18));
    float param_22 = _209_P[6];
    float4 _926 = nmix(param_19, param_20, param_21, param_22);
    o = _926;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_galaxy", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _162_R : packoffset(c0);
    float _162_t : packoffset(c0.z);
    float _162_B : packoffset(c0.w);
    float _162_Bi : packoffset(c1);
    float _162_ri : packoffset(c1.y);
    float _162_KC : packoffset(c1.z);
    float _162_P[8] : packoffset(c2);
    float4 _162_C0 : packoffset(c10);
    float4 _162_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _123 = p.x < 0.0f;
    bool _130;
    if (!_123)
    {
        _130 = p.y < 0.0f;
    }
    else
    {
        _130 = _123;
    }
    bool _137;
    if (!_130)
    {
        _137 = p.x > 1.0f;
    }
    else
    {
        _137 = _130;
    }
    bool _144;
    if (!_137)
    {
        _144 = p.y > 1.0f;
    }
    else
    {
        _144 = _137;
    }
    if (_144)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _162_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _237;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _237 = lum(param_5) * s.w;
        }
        else
        {
            _237 = s.w;
        }
        v = _237;
    }
    float k = max(_162_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _162_R;
    float asp = _162_R.x / _162_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_162_R.x / _162_R.y, 1.0f);
    float2 dv = (u - 0.5f.xx) * AS;
    float rr = length(dv);
    float k = clamp(1.0f - (rr / ((_162_P[2] / 100.0f) * 0.800000011920928955078125f)), 0.0f, 1.0f);
    float ang = ((((k * k) * _162_P[0]) / 100.0f) * 6.0f) + (((_162_t * _162_P[1]) / 100.0f) * k);
    float2 dv2 = mul(dv, float2x2(float2(cos(ang), -sin(ang)), float2(sin(ang), cos(ang))));
    float2 s = (dv2 / AS) + 0.5f.xx;
    float2 param_1 = s;
    float3 img = tx(param_1).xyz;
    float2 param_2 = s;
    float param_3 = _162_P[4];
    float param_4 = _162_P[5] / 100.0f;
    float m0 = MK(param_2, param_3, param_4);
    float2 param_5 = ((s * _162_R) / 3.0f.xx) + (_162_t * 0.20000000298023223876953125f).xx;
    float stars = (((pow(nz(param_5), 24.0f) * m0) * _162_P[3]) / 100.0f) * 4.0f;
    float3 col = ((img * (0.4000000059604644775390625f + (0.60000002384185791015625f * k))) + stars.xxx) + ((_162_C0.xyz * exp((-rr) * 12.0f)) * 0.800000011920928955078125f);
    float4 param_6 = c;
    float3 param_7 = col;
    float param_8 = 1.0f;
    float param_9 = _162_P[6];
    float4 _498 = nmix(param_6, param_7, param_8, param_9);
    o = _498;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_metaballs", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _111_R : packoffset(c0);
    float _111_t : packoffset(c0.z);
    float _111_B : packoffset(c0.w);
    float _111_Bi : packoffset(c1);
    float _111_ri : packoffset(c1.y);
    float _111_KC : packoffset(c1.z);
    float _111_P[8] : packoffset(c2);
    float4 _111_C0 : packoffset(c10);
    float4 _111_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _111_R;
    float asp = _111_R.x / _111_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_111_R.x / _111_R.y, 1.0f);
    float2 q = (u - 0.5f.xx) * AS;
    float f = 0.0f;
    float2 gr = 0.0f.xx;
    for (int i = 0; i < 12; i++)
    {
        if (float(i) >= _111_P[0])
        {
            break;
        }
        float fi = float(i);
        float2 param_1 = fi.xx;
        float2 param_2 = float2(fi, 2.0f);
        float2 cp = (float2(sin((((_111_t * _111_P[2]) / 100.0f) * (0.5f + (h1(param_1) * 0.800000011920928955078125f))) + (fi * 2.099999904632568359375f)), cos((((_111_t * _111_P[2]) / 100.0f) * (0.4000000059604644775390625f + (h1(param_2) * 0.89999997615814208984375f))) + (fi * 1.2999999523162841796875f))) * 0.4199999868869781494140625f) * float2(AS.x * 0.89999997615814208984375f, 0.89999997615814208984375f);
        float2 param_3 = float2(fi, 5.0f);
        float rad = ((0.07999999821186065673828125f * _111_P[1]) / 100.0f) * (0.699999988079071044921875f + (h1(param_3) * 0.60000002384185791015625f));
        float2 dq = q - cp;
        float kk = (rad * rad) / dot(dq, dq);
        f += kk;
        gr += ((dq * kk) * kk);
    }
    float inside = smoothstep(0.949999988079071044921875f, 1.0499999523162841796875f, f);
    float edge = ((smoothstep(0.60000002384185791015625f, 1.0f, f) * (1.0f - inside)) * _111_P[4]) / 100.0f;
    float2 s = u - (((gr * _111_P[3]) / 100.0f.xx) * 0.0199999995529651641845703125f);
    float2 param_4 = s;
    float3 col = ((tx(param_4).xyz * inside) * 1.10000002384185791015625f) + ((_111_C0.xyz * edge) * 1.39999997615814208984375f);
    float4 param_5 = c;
    float3 param_6 = col;
    float param_7 = clamp(inside + edge, 0.0f, 1.0f);
    float param_8 = _111_P[5];
    float4 _335 = nmix(param_5, param_6, param_7, param_8);
    o = _335;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_synth", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _96_R : packoffset(c0);
    float _96_t : packoffset(c0.z);
    float _96_B : packoffset(c0.w);
    float _96_Bi : packoffset(c1);
    float _96_ri : packoffset(c1.y);
    float _96_KC : packoffset(c1.z);
    float _96_P[8] : packoffset(c2);
    float4 _96_C0 : packoffset(c10);
    float4 _96_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _96_R;
    float asp = _96_R.x / _96_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float hz = _96_P[1] / 100.0f;
    float al = 1.0f;
    float2 AS = float2(_96_R.x / _96_R.y, 1.0f);
    float3 col;
    if (u.y < hz)
    {
        float yy = hz - u.y;
        float z = 0.25f / max(yy, 0.001000000047497451305389404296875f);
        float x = ((u.x - 0.5f) * AS.x) * z;
        float sc2 = frac((z * 0.1500000059604644775390625f) - (((_96_t * _96_P[0]) / 100.0f) * 0.20000000298023223876953125f));
        float2 s = float2(frac((x * 0.25f) + 0.5f), sc2);
        float2 param_1 = s;
        float3 img = tx(param_1).xyz;
        float gz = frac(((z * _96_P[2]) * 0.100000001490116119384765625f) - ((_96_t * _96_P[0]) / 100.0f));
        float gx = frac((x * _96_P[2]) * 0.100000001490116119384765625f);
        float lw = fwidth((z * _96_P[2]) * 0.100000001490116119384765625f) * 1.2000000476837158203125f;
        float lx = fwidth((x * _96_P[2]) * 0.100000001490116119384765625f) * 1.2000000476837158203125f;
        float g = max(smoothstep(lw, 0.0f, min(gz, 1.0f - gz)), smoothstep(lx, 0.0f, min(gx, 1.0f - gx)));
        float fade = smoothstep(0.0f, 0.25f, yy);
        col = ((img * fade) * 0.75f) + ((((_96_C0.xyz * g) * fade) * _96_P[3]) / 100.0f.xxx);
    }
    else
    {
        float2 s_1 = float2(u.x, (u.y - hz) / (1.0f - hz));
        float2 param_2 = s_1;
        col = tx(param_2).xyz + ((_96_C0.xyz * 0.25f) * exp((-abs(u.y - hz)) * 30.0f));
    }
    float4 param_3 = c;
    float3 param_4 = col;
    float param_5 = al;
    float param_6 = _96_P[4];
    float4 _317 = nmix(param_3, param_4, param_5, param_6);
    o = _317;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_caustics", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _108_R : packoffset(c0);
    float _108_t : packoffset(c0.z);
    float _108_B : packoffset(c0.w);
    float _108_Bi : packoffset(c1);
    float _108_ri : packoffset(c1.y);
    float _108_KC : packoffset(c1.z);
    float _108_P[8] : packoffset(c2);
    float4 _108_C0 : packoffset(c10);
    float4 _108_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _108_R;
    float asp = _108_R.x / _108_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 pz = mod(((((u * float2(_108_R.x / _108_R.y, 1.0f)) * 6.283199787139892578125f) * 3.0f) * _108_P[0]) / 100.0f.xx, 6.283199787139892578125f.xx) - 250.0f.xx;
    float2 i2 = pz;
    float cc = 1.0f;
    float tt = (((_108_t * _108_P[1]) / 100.0f) * 0.5f) + 23.0f;
    for (int n = 0; n < 5; n++)
    {
        float fn = float(n + 1);
        i2 = pz + ((float2(cos(tt - i2.x) + sin(tt + i2.y), sin(tt - i2.y) + cos(tt + i2.x)) / fn.xx) * 0.60000002384185791015625f);
        cc += (1.0f / length(float2(pz.x / (sin(i2.x + tt) / 0.004999999888241291046142578125f), pz.y / (cos(i2.y + tt) / 0.004999999888241291046142578125f))));
    }
    cc /= 5.0f;
    cc = 1.16999995708465576171875f - pow(cc, 1.39999997615814208984375f);
    float kk = pow(abs(cc), 8.0f);
    float2 off = ((float2(cos(i2.x), sin(i2.y)) * _108_P[2]) / 100.0f.xx) * 0.00999999977648258209228515625f;
    float2 param_1 = u + off;
    float3 img = tx(param_1).xyz;
    float3 param_2 = img + 0.1500000059604644775390625f.xxx;
    float3 col = img + ((((_108_C0.xyz * kk) * _108_P[3]) / 100.0f.xxx) * lum(param_2));
    float4 param_3 = c;
    float3 param_4 = col;
    float param_5 = 1.0f;
    float param_6 = _108_P[4];
    float4 _319 = nmix(param_3, param_4, param_5, param_6);
    o = _319;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_dna", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _96_R : packoffset(c0);
    float _96_t : packoffset(c0.z);
    float _96_B : packoffset(c0.w);
    float _96_Bi : packoffset(c1);
    float _96_ri : packoffset(c1.y);
    float _96_KC : packoffset(c1.z);
    float _96_P[8] : packoffset(c2);
    float4 _96_C0 : packoffset(c10);
    float4 _96_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _96_R;
    float asp = _96_R.x / _96_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float ph = (((u.y * _96_P[1]) * 2.0f) * 3.1415927410125732421875f) + (((_96_t * _96_P[0]) / 100.0f) * 2.0f);
    float am = (_96_P[3] / 100.0f) * 0.5f;
    float x1 = 0.5f + ((((am * sin(ph)) * _96_R.y) / _96_R.x) * 1.7999999523162841796875f);
    float x2 = 0.5f + ((((am * sin(ph + 3.1415927410125732421875f)) * _96_R.y) / _96_R.x) * 1.7999999523162841796875f);
    float z1 = cos(ph);
    float z2 = -z1;
    float d1 = abs(u.x - x1) * _96_R.x;
    float d2 = abs(u.x - x2) * _96_R.x;
    float s1 = smoothstep(_96_P[2] * (0.699999988079071044921875f + (0.300000011920928955078125f * z1)), 0.0f, d1) * (0.550000011920928955078125f + (0.449999988079071044921875f * z1));
    float s2 = smoothstep(_96_P[2] * (0.699999988079071044921875f + (0.300000011920928955078125f * z2)), 0.0f, d2) * (0.550000011920928955078125f + (0.449999988079071044921875f * z2));
    float rung = ((((smoothstep(0.0599999986588954925537109375f, 0.0f, abs(frac((u.y * _96_P[1]) * 5.0f) - 0.5f)) * step(min(x1, x2), u.x)) * step(u.x, max(x1, x2))) * _96_P[4]) / 100.0f) * 0.60000002384185791015625f;
    float2 param_1 = float2(x1, u.y);
    float3 i1 = tx(param_1).xyz;
    float2 param_2 = float2(x2, u.y);
    float3 i2 = tx(param_2).xyz;
    float2 param_3 = u;
    float3 col = ((((i1 * 1.2999999523162841796875f) + (_96_C0.xyz * 0.300000011920928955078125f)) * s1) + (((i2 * 1.2999999523162841796875f) + (_96_C0.xyz * 0.300000011920928955078125f)) * s2)) + (tx(param_3).xyz * rung);
    float4 param_4 = c;
    float3 param_5 = col;
    float param_6 = clamp((s1 + s2) + rung, 0.0f, 1.0f);
    float param_7 = _96_P[5];
    float4 _335 = nmix(param_4, param_5, param_6, param_7);
    o = _335;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_dots", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_99_R.x / _99_R.y, 1.0f);
    float2 q = (u * AS) * _99_P[0];
    float2 id = floor(q) + 0.5f.xx;
    float2 cu = (id / _99_P[0].xx) / AS;
    float2 param_1 = cu;
    float3 img = tx(param_1).xyz;
    float2 param_2 = cu;
    float param_3 = _99_P[4];
    float param_4 = _99_P[5] / 100.0f;
    float3 param_5 = img + 0.0500000007450580596923828125f.xxx;
    float lm = MK(param_2, param_3, param_4) * lum(param_5);
    float dc = length(cu - 0.5f.xx);
    float wv = 0.5f + (0.5f * sin(((dc * 20.0f) / (_99_P[2] / 100.0f)) - (((_99_t * _99_P[1]) / 100.0f) * 3.0f)));
    float rad = 0.5f * clamp((lm * (1.0f - (_99_P[3] / 100.0f))) + ((((wv * _99_P[3]) / 100.0f) * lm) * 1.5f), 0.0f, 1.0f);
    float dq = length(q - id);
    float s = smoothstep(rad, rad - 0.07999999821186065673828125f, dq);
    float3 col = lerp(_99_C0.xyz, img * 1.2000000476837158203125f, s.xxx);
    float4 param_6 = c;
    float3 param_7 = col;
    float param_8 = max(s, 0.0f);
    float param_9 = _99_P[6];
    float4 _423 = nmix(param_6, param_7, param_8, param_9);
    o = _423;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_ribbons", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _111_R : packoffset(c0);
    float _111_t : packoffset(c0.z);
    float _111_B : packoffset(c0.w);
    float _111_Bi : packoffset(c1);
    float _111_ri : packoffset(c1.y);
    float _111_KC : packoffset(c1.z);
    float _111_P[8] : packoffset(c2);
    float4 _111_C0 : packoffset(c10);
    float4 _111_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _111_R;
    float asp = _111_R.x / _111_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 acc = 0.0f.xxx;
    float al = 0.0f;
    for (int i = 0; i < 8; i++)
    {
        if (float(i) >= _111_P[0])
        {
            break;
        }
        float fi = float(i);
        float2 param_1 = float2(fi, 1.0f);
        float h = h1(param_1);
        float yb = (fi + 0.5f) / _111_P[0];
        float y = yb + (((_111_P[2] / 100.0f) * 0.300000011920928955078125f) * ((sin(((u.x * (3.0f + (h * 4.0f))) + (((_111_t * _111_P[1]) / 100.0f) * (1.0f + h))) + (fi * 1.7000000476837158203125f)) * 0.60000002384185791015625f) + (sin(((u.x * (7.0f + (h * 3.0f))) - (((_111_t * _111_P[1]) / 100.0f) * 0.699999988079071044921875f)) + fi) * 0.4000000059604644775390625f)));
        float dpx = abs(u.y - y) * _111_R.y;
        float s = smoothstep(_111_P[3], 0.0f, dpx) + ((((_111_P[4] / 100.0f) * 0.20000000298023223876953125f) * _111_P[3]) / (dpx + (_111_P[3] * 0.5f)));
        float2 param_2 = float2(u.x, yb);
        float3 ic = tx(param_2).xyz;
        acc += (((ic * 1.2000000476837158203125f) + (_111_C0.xyz * 0.25f)) * s);
        al = max(al, min(1.0f, s));
    }
    float4 param_3 = c;
    float3 param_4 = acc;
    float param_5 = al;
    float param_6 = _111_P[5];
    float4 _310 = nmix(param_3, param_4, param_5, param_6);
    o = _310;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_bokeh", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _119_R : packoffset(c0);
    float _119_t : packoffset(c0.z);
    float _119_B : packoffset(c0.w);
    float _119_Bi : packoffset(c1);
    float _119_ri : packoffset(c1.y);
    float _119_KC : packoffset(c1.z);
    float _119_P[8] : packoffset(c2);
    float4 _119_C0 : packoffset(c10);
    float4 _119_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _78 = p.x < 0.0f;
    bool _86;
    if (!_78)
    {
        _86 = p.y < 0.0f;
    }
    else
    {
        _86 = _78;
    }
    bool _94;
    if (!_86)
    {
        _94 = p.x > 1.0f;
    }
    else
    {
        _94 = _86;
    }
    bool _101;
    if (!_94)
    {
        _101 = p.y > 1.0f;
    }
    else
    {
        _101 = _94;
    }
    if (_101)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _119_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _194;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _194 = lum(param_5) * s.w;
        }
        else
        {
            _194 = s.w;
        }
        v = _194;
    }
    float k = max(_119_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _119_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _119_R;
    float asp = _119_R.x / _119_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_119_R.x / _119_R.y, 1.0f);
    float3 acc = 0.0f.xxx;
    float al = 0.0f;
    for (int L = 0; L < 2; L++)
    {
        float sc = ((_119_P[0] * (1.0f + (float(L) * 0.699999988079071044921875f))) / 10.0f) * 2.0f;
        float2 dr = ((float2(sin((_119_t * 0.12999999523162841796875f) + float(L)), cos(_119_t * 0.10999999940395355224609375f)) * _119_P[2]) / 100.0f.xx) * 0.300000011920928955078125f;
        float2 q = ((u * AS) * sc) + dr;
        float2 id = floor(q);
        for (int j = -1; j <= 1; j++)
        {
            for (int i = -1; i <= 1; i++)
            {
                float2 cid = id + float2(float(i), float(j));
                float2 param_1 = (cid + 1.2999999523162841796875f.xx) + float(L).xx;
                float2 param_2 = cid + 7.099999904632568359375f.xx;
                float2 pp = cid + float2(h1(param_1), h1(param_2));
                float2 pu = ((pp - dr) / sc.xx) / AS;
                float2 param_3 = pu;
                float param_4 = _119_P[4];
                float param_5 = _119_P[5] / 100.0f;
                float m0 = MK(param_3, param_4, param_5);
                if (m0 < 0.0500000007450580596923828125f)
                {
                    continue;
                }
                float2 param_6 = pu;
                float3 ic = tx(param_6).xyz;
                float3 param_7 = ic;
                float rad = ((_119_P[1] * (0.5f + lum(param_7))) / _119_R.y) * sc;
                float dq = length(q - pp);
                float2 param_8 = cid;
                float s = ((smoothstep(rad, rad * ((1.0f - ((_119_P[3] / 100.0f) * 0.89999997615814208984375f)) - 0.0199999995529651641845703125f), dq) * m0) * 0.449999988079071044921875f) * (0.75f + (0.25f * sin(_119_t + (h1(param_8) * 20.0f))));
                acc += ((ic * 1.2999999523162841796875f) * s);
                al += s;
            }
        }
    }
    float2 param_9 = u;
    float2 param_10 = u;
    float param_11 = (_119_P[6] / 100.0f) * 30.0f;
    float3 base = lerp(tx(param_9).xyz, blur(param_10, param_11).xyz, (_119_P[6] / 100.0f).xxx);
    float4 param_12 = float4(base, c.w);
    float3 param_13 = acc;
    float param_14 = min(1.0f, al);
    float param_15 = _119_P[7];
    float4 _621 = nmix(param_12, param_13, param_14, param_15);
    o = _621;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_disint", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _111_R : packoffset(c0);
    float _111_t : packoffset(c0.z);
    float _111_B : packoffset(c0.w);
    float _111_Bi : packoffset(c1);
    float _111_ri : packoffset(c1.y);
    float _111_KC : packoffset(c1.z);
    float _111_P[8] : packoffset(c2);
    float4 _111_C0 : packoffset(c10);
    float4 _111_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _111_R;
    float asp = _111_R.x / _111_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _151;
    if (_111_P[2] > 0.0f)
    {
        _151 = frac(_111_t / _111_P[2]);
    }
    else
    {
        _151 = _111_P[1] / 100.0f;
    }
    float prog = _151;
    float2 _172;
    if (_111_P[3] < 0.5f)
    {
        _172 = float2(1.0f, 0.0f);
    }
    else
    {
        bool2 _184 = (_111_P[3] < 1.5f).xx;
        _172 = float2(_184.x ? float2(0.0f, 1.0f).x : float2(0.0f, -1.0f).x, _184.y ? float2(0.0f, 1.0f).y : float2(0.0f, -1.0f).y);
    }
    float2 dv = _172;
    float2 bs = _111_P[0].xx / _111_R;
    float mx = (0.60000002384185791015625f * _111_P[4]) / 100.0f;
    float3 col = 0.0f.xxx;
    float al = 0.0f;
    for (int k = 0; k < 48; k++)
    {
        float x = (float(k) / 47.0f) * mx;
        float2 s = u - (dv * x);
        float2 cell = floor(s / bs);
        float2 param_1 = cell;
        float h = h1(param_1);
        float pos = dot((cell + 0.5f.xx) * bs, abs(dv));
        if (dv.y < 0.0f)
        {
            pos = 1.0f - pos;
        }
        float dsp = (max(0.0f, ((prog * 1.60000002384185791015625f) - pos) - (((h * _111_P[5]) / 100.0f) * 0.5f)) * mx) / max(0.00999999977648258209228515625f, 1.0f - (prog * 0.300000011920928955078125f));
        bool _286 = abs(dsp - x) < (max(bs.x, bs.y) * 0.60000002384185791015625f);
        bool _295;
        if (!_286)
        {
            _295 = (k == 0) && (dsp <= 0.0f);
        }
        else
        {
            _295 = _286;
        }
        if (_295)
        {
            float2 param_2 = s;
            float4 sc = tx(param_2);
            float f = 1.0f - ((clamp(dsp / mx, 0.0f, 1.0f) * _111_P[6]) / 100.0f);
            col = sc.xyz * f;
            al = sc.w * f;
            break;
        }
    }
    float4 param_3 = c;
    float3 param_4 = col;
    float param_5 = al;
    float param_6 = _111_P[7];
    float4 _333 = nmix(param_3, param_4, param_5, param_6);
    o = _333;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_burn", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _195_R : packoffset(c0);
    float _195_t : packoffset(c0.z);
    float _195_B : packoffset(c0.w);
    float _195_Bi : packoffset(c1);
    float _195_ri : packoffset(c1.y);
    float _195_KC : packoffset(c1.z);
    float _195_P[8] : packoffset(c2);
    float4 _195_C0 : packoffset(c10);
    float4 _195_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _155 = p.x < 0.0f;
    bool _162;
    if (!_155)
    {
        _162 = p.y < 0.0f;
    }
    else
    {
        _162 = _155;
    }
    bool _169;
    if (!_162)
    {
        _169 = p.x > 1.0f;
    }
    else
    {
        _169 = _162;
    }
    bool _176;
    if (!_169)
    {
        _176 = p.y > 1.0f;
    }
    else
    {
        _176 = _169;
    }
    if (_176)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _195_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _267;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _267 = lum(param_5) * s.w;
        }
        else
        {
            _267 = s.w;
        }
        v = _267;
    }
    float k = max(_195_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _195_R;
    float asp = _195_R.x / _195_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _341;
    if (_195_P[1] > 0.0f)
    {
        _341 = frac(_195_t / _195_P[1]);
    }
    else
    {
        _341 = _195_P[0] / 100.0f;
    }
    float prog = _341;
    float2 AS = float2(_195_R.x / _195_R.y, 1.0f);
    float2 q = ((u * AS) * _195_P[2]) / 10.0f.xx;
    float2 param_1 = q;
    float _377 = fbm(param_1);
    float2 param_2 = (q * 3.2999999523162841796875f) + 5.0f.xx;
    float _387 = fbm(param_2);
    float v = (_377 * 0.75f) + (_387 * 0.25f);
    float thr = (prog * 1.2000000476837158203125f) - 0.100000001490116119384765625f;
    float fw = max(length(float2(ddx(v), ddy(v))), 9.9999997473787516355514526367188e-06f);
    float dp = (v - thr) / fw;
    float2 param_3 = u;
    float param_4 = _195_P[4];
    float param_5 = _195_P[5] / 100.0f;
    float obj = MK(param_3, param_4, param_5);
    float ew = max(_195_P[3], 1.0f);
    float3 img = lerp(c.xyz, c.xyz * float3(0.2199999988079071044921875f, 0.100000001490116119384765625f, 0.0500000007450580596923828125f), smoothstep(ew * 3.0f, 0.0f, dp).xxx);
    float keep = step(0.0f, dp) * obj;
    float hot = (((exp(((-max(dp, 0.0f)) / ew) * 1.60000002384185791015625f) * step(0.0f, dp)) + exp(-pow(max(-dp, 0.0f) / (ew * 0.4000000059604644775390625f), 2.0f))) * obj) * step(0.001000000047497451305389404296875f, prog);
    float2 param_6 = (q * 9.0f) + (_195_t * 5.0f).xx;
    float fl = 0.699999988079071044921875f + (0.60000002384185791015625f * nz(param_6));
    float3 hc = (((lerp(_195_C1.xyz, _195_C0.xyz, smoothstep(0.25f, 1.0f, hot).xxx) * hot) * 2.599999904632568359375f) * fl) + ((float3(1.0f, 0.89999997615814208984375f, 0.699999988079071044921875f) * pow(hot, 5.0f)) * 1.60000002384185791015625f);
    float2 eq = ((u * AS) * 55.0f) + float2(0.0f, (-_195_t) * 7.0f);
    float2 ei = floor(eq);
    float2 param_7 = ei;
    float2 param_8 = ei + 3.0f.xx;
    float2 ep = (frac(eq) - 0.5f.xx) - ((float2(h1(param_7), h1(param_8)) - 0.5f.xx) * 0.60000002384185791015625f);
    float2 param_9 = ei + 7.0f.xx;
    float2 param_10 = u - float2(0.0f, 0.02999999932944774627685546875f);
    float param_11 = _195_P[4];
    float param_12 = _195_P[5] / 100.0f;
    float2 param_13 = ei;
    float emb = ((((step(0.89999997615814208984375f, h1(param_9)) * exp((-dot(ep, ep)) * 70.0f)) * smoothstep((-ew) * 25.0f, (-ew) * 2.0f, dp)) * step(dp, 0.0f)) * MK(param_10, param_11, param_12)) * (0.60000002384185791015625f + (0.4000000059604644775390625f * sin((_195_t * 9.0f) + (h1(param_13) * 20.0f))));
    float3 res = ((img * keep) + hc) + ((_195_C0.xyz * emb) * 3.0f);
    float al = max(keep * c.w, clamp(max(hc.x, max(hc.y, hc.z)) + emb, 0.0f, 1.0f));
    float3 _643;
    if (_195_P[6] < 1.5f)
    {
        _643 = c.xyz * (1.0f - obj);
    }
    else
    {
        _643 = 0.0f.xxx;
    }
    float3 base = _643;
    float _658;
    if (_195_P[6] < 1.5f)
    {
        _658 = c.w * (1.0f - obj);
    }
    else
    {
        _658 = 0.0f;
    }
    float ba = _658;
    o = float4(base + res, max(ba, al));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_shatter", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _132_R : packoffset(c0);
    float _132_t : packoffset(c0.z);
    float _132_B : packoffset(c0.w);
    float _132_Bi : packoffset(c1);
    float _132_ri : packoffset(c1.y);
    float _132_KC : packoffset(c1.z);
    float _132_P[8] : packoffset(c2);
    float4 _132_C0 : packoffset(c10);
    float4 _132_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _132_R;
    float asp = _132_R.x / _132_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _172;
    if (_132_P[2] > 0.0f)
    {
        _172 = frac(_132_t / _132_P[2]);
    }
    else
    {
        _172 = _132_P[1] / 100.0f;
    }
    float prog = _172;
    float2 AS = float2(_132_R.x / _132_R.y, 1.0f);
    float2 q = (u * AS) * _132_P[0];
    float2 id = floor(q);
    float md = 9.0f;
    float md2 = 9.0f;
    float2 bc = 0.0f.xx;
    float2 bid = 0.0f.xx;
    for (int j = -1; j <= 1; j++)
    {
        for (int i = -1; i <= 1; i++)
        {
            float2 cid = id + float2(float(i), float(j));
            float2 param_1 = cid;
            float2 param_2 = cid + 5.30000019073486328125f.xx;
            float2 cp = cid + float2(h1(param_1), h1(param_2));
            float dd = length(q - cp);
            if (dd < md)
            {
                md2 = md;
                md = dd;
                bc = cp;
                bid = cid;
            }
            else
            {
                if (dd < md2)
                {
                    md2 = dd;
                }
            }
        }
    }
    float2 cc = (bc / _132_P[0].xx) / AS;
    float2 fromC = cc - 0.5f.xx;
    float2 param_3 = bid + 2.2000000476837158203125f.xx;
    float hh = h1(param_3);
    float2 disp = ((((normalize(fromC + 0.001000000047497451305389404296875f.xx) * prog) * prog) * _132_P[3]) / 100.0f.xx) * (0.5f + hh);
    float ang = ((((hh - 0.5f) * prog) * _132_P[4]) / 100.0f) * 6.0f;
    float2 s = u - disp;
    float param_4 = -ang;
    s = (mul((s - cc) * AS, rot(param_4)) / AS) + cc;
    float2 param_5 = s;
    float4 sc = tx(param_5);
    float crack = smoothstep(((((_132_P[5] / _132_P[0]) / _132_R.y) * AS.y) * _132_P[0]) * 1.0f, 0.0f, md2 - md) * step(0.001000000047497451305389404296875f, prog + 0.001000000047497451305389404296875f);
    float3 col = lerp(sc.xyz, _132_C0.xyz, ((crack * 0.89999997615814208984375f) * (1.0f - prog)).xxx);
    float4 param_6 = c;
    float3 param_7 = col;
    float param_8 = sc.w;
    float param_9 = _132_P[6];
    float4 _398 = nmix(param_6, param_7, param_8, param_9);
    o = _398;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_explode", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _135_R : packoffset(c0);
    float _135_t : packoffset(c0.z);
    float _135_B : packoffset(c0.w);
    float _135_Bi : packoffset(c1);
    float _135_ri : packoffset(c1.y);
    float _135_KC : packoffset(c1.z);
    float _135_P[8] : packoffset(c2);
    float4 _135_C0 : packoffset(c10);
    float4 _135_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _95 = p.x < 0.0f;
    bool _103;
    if (!_95)
    {
        _103 = p.y < 0.0f;
    }
    else
    {
        _103 = _95;
    }
    bool _110;
    if (!_103)
    {
        _110 = p.x > 1.0f;
    }
    else
    {
        _110 = _103;
    }
    bool _117;
    if (!_110)
    {
        _117 = p.y > 1.0f;
    }
    else
    {
        _117 = _110;
    }
    if (_117)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _135_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _210;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _210 = lum(param_5) * s.w;
        }
        else
        {
            _210 = s.w;
        }
        v = _210;
    }
    float k = max(_135_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _135_R;
    float asp = _135_R.x / _135_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _332;
    if (_135_P[2] > 0.0f)
    {
        _332 = frac(_135_t / _135_P[2]);
    }
    else
    {
        _332 = _135_P[1] / 100.0f;
    }
    float prog = _332;
    float2 bs = _135_P[0].xx / _135_R;
    float2 ce = 0.5f.xx;
    float th = _135_P[6] / 100.0f;
    float3 col = 0.0f.xxx;
    float al = 0.0f;
    float2 uu = u + float2(0.0f, (((_135_P[4] / 100.0f) * 0.60000002384185791015625f) * prog) * prog);
    for (int k = 0; k < 64; k++)
    {
        float f = float(k) / 63.0f;
        float2 cand = ce + ((uu - ce) * (1.0f - f));
        float2 cell = floor(cand / bs);
        float2 cc = (cell + 0.5f.xx) * bs;
        float2 param_1 = cc;
        float param_2 = _135_P[5];
        float param_3 = th;
        if (MK(param_1, param_2, param_3) < 0.5f)
        {
            continue;
        }
        float2 param_4 = cell;
        float hh = h1(param_4);
        float2 pos = (cc + (((((normalize((cc - ce) + 9.9999997473787516355514526367188e-05f.xx) * (0.4000000059604644775390625f + hh)) * _135_P[3]) / 100.0f.xx) * 0.60000002384185791015625f) * prog)) - float2(0.0f, (((_135_P[4] / 100.0f) * 0.60000002384185791015625f) * prog) * prog);
        float2 rel = ((u - pos) * _135_R) / _135_R.y.xx;
        float ang = ((((hh - 0.5f) * prog) * _135_P[3]) / 100.0f) * 6.0f;
        float param_5 = -ang;
        rel = mul(rel, rot(param_5));
        float2 hb = ((bs * _135_R) / _135_R.y.xx) * 0.5f;
        bool _504 = abs(rel.x) < hb.x;
        bool _513;
        if (_504)
        {
            _513 = abs(rel.y) < hb.y;
        }
        else
        {
            _513 = _504;
        }
        if (_513)
        {
            float2 param_6 = cc + ((rel * _135_R.y) / _135_R);
            float4 sc = tx(param_6);
            float2 param_7 = cc + ((rel * _135_R.y) / _135_R);
            float param_8 = _135_P[5];
            float param_9 = th;
            float mm = MK(param_7, param_8, param_9);
            if (mm > 0.300000011920928955078125f)
            {
                col = sc.xyz * (1.0f - (prog * 0.300000011920928955078125f));
                al = mm;
                break;
            }
        }
    }
    float4 param_10 = c;
    float3 param_11 = col;
    float param_12 = al;
    float param_13 = _135_P[7];
    float4 _570 = nmix(param_10, param_11, param_12, param_13);
    o = _570;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_neon", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _169_R : packoffset(c0);
    float _169_t : packoffset(c0.z);
    float _169_B : packoffset(c0.w);
    float _169_Bi : packoffset(c1);
    float _169_ri : packoffset(c1.y);
    float _169_KC : packoffset(c1.z);
    float _169_P[8] : packoffset(c2);
    float4 _169_C0 : packoffset(c10);
    float4 _169_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _130 = p.x < 0.0f;
    bool _137;
    if (!_130)
    {
        _137 = p.y < 0.0f;
    }
    else
    {
        _137 = _130;
    }
    bool _144;
    if (!_137)
    {
        _144 = p.x > 1.0f;
    }
    else
    {
        _144 = _137;
    }
    bool _151;
    if (!_144)
    {
        _151 = p.y > 1.0f;
    }
    else
    {
        _151 = _144;
    }
    if (_151)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _169_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _244;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _244 = lum(param_5) * s.w;
        }
        else
        {
            _244 = s.w;
        }
        v = _244;
    }
    float k = max(_169_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float SDF(float2 p, float m, float th, float rp)
{
    float2 q = 1.0f.xx / _169_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float ins = step(0.5f, MK(param, param_1, param_2));
    float best = rp;
    for (int i = 0; i < 20; i++)
    {
        float a = float(i) * 0.31415998935699462890625f;
        float2 dir = float2(cos(a), sin(a)) * q;
        float lo = 0.0f;
        float hi = -1.0f;
        for (int k = 1; k <= 7; k++)
        {
            float rr = (rp * float(k)) / 7.0f;
            if (rr >= best)
            {
                break;
            }
            float2 param_3 = p + (dir * rr);
            float param_4 = m;
            float param_5 = th;
            if (step(0.5f, MK(param_3, param_4, param_5)) != ins)
            {
                hi = rr;
                break;
            }
            lo = rr;
        }
        if (hi > 0.0f)
        {
            for (int b = 0; b < 4; b++)
            {
                float mi = (lo + hi) * 0.5f;
                float2 param_6 = p + (dir * mi);
                float param_7 = m;
                float param_8 = th;
                if (step(0.5f, MK(param_6, param_7, param_8)) != ins)
                {
                    hi = mi;
                }
                else
                {
                    lo = mi;
                }
            }
            best = min(best, hi);
        }
    }
    float _460;
    if (ins > 0.5f)
    {
        _460 = best;
    }
    else
    {
        _460 = -best;
    }
    return _460;
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _169_R;
    float asp = _169_R.x / _169_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float W2 = _169_P[0];
    float rp = (W2 * 9.0f) + 22.0f;
    float2 param_1 = u;
    float param_2 = _169_P[4];
    float param_3 = _169_P[5] / 100.0f;
    float param_4 = rp;
    float sd = SDF(param_1, param_2, param_3, param_4);
    float ad = abs(sd);
    float tube = exp(((-ad) * ad) / ((W2 * W2) * 0.300000011920928955078125f));
    float core = exp(((-ad) * ad) / ((W2 * W2) * 0.0500000007450580596923828125f));
    float halo = exp((-ad) / (W2 * 2.0f)) * 0.449999988079071044921875f;
    float2 AS = float2(_169_R.x / _169_R.y, 1.0f);
    float g = 0.5f + (0.5f * sin(dot(u * AS, float2(5.0f, 3.0f)) + (((_169_t * _169_P[1]) / 100.0f) * 2.5f)));
    float3 nc = lerp(_169_C0.xyz, _169_C1.xyz, smoothstep(0.1500000059604644775390625f, 0.85000002384185791015625f, g).xxx);
    float2 param_5 = float2(floor(_169_t * 12.0f), 3.0f);
    float2 param_6 = float2(floor(_169_t * 40.0f), 1.0f);
    float fk = 1.0f - ((((_169_P[2] / 100.0f) * 0.85000002384185791015625f) * step(0.85000002384185791015625f, h1(param_5))) * (0.4000000059604644775390625f + (0.60000002384185791015625f * h1(param_6))));
    float2 param_7 = (u * AS) * 38.0f;
    float gl2 = (0.819999992847442626953125f + (0.300000011920928955078125f * nz(param_7))) + (0.07999999821186065673828125f * sin(_169_t * 120.0f));
    float spill = (exp((-ad) / (W2 * 2.599999904632568359375f)) * 0.300000011920928955078125f) * smoothstep(rp, rp * 0.550000011920928955078125f, ad);
    float ins = (step(0.0f, sd) * _169_P[3]) / 100.0f;
    float3 col = ((((nc * ((((tube * 1.7999999523162841796875f) * gl2) + halo) + spill)) + (((float3(1.0f, 0.949999988079071044921875f, 1.0f) * core) * 1.60000002384185791015625f) * gl2)) * fk) + ((c.xyz * c.w) * ins)) + ((((c.xyz * nc) * spill) * 1.39999997615814208984375f) * (1.0f - step(0.0f, sd)));
    float4 param_8 = c;
    float3 param_9 = col;
    float param_10 = clamp(((tube + halo) + spill) + ins, 0.0f, 1.0f);
    float param_11 = _169_P[6];
    float4 _736 = nmix(param_8, param_9, param_10, param_11);
    o = _736;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_holo", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _123_R : packoffset(c0);
    float _123_t : packoffset(c0.z);
    float _123_B : packoffset(c0.w);
    float _123_Bi : packoffset(c1);
    float _123_ri : packoffset(c1.y);
    float _123_KC : packoffset(c1.z);
    float _123_P[8] : packoffset(c2);
    float4 _123_C0 : packoffset(c10);
    float4 _123_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _123_R;
    float asp = _123_R.x / _123_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float sd = floor(_123_t * 8.0f);
    float2 param_1 = float2(floor(u.y * 40.0f), sd);
    float2 param_2 = float2(sd, floor(u.y * 40.0f));
    float gj = (step(1.0f - ((_123_P[4] / 100.0f) * 0.5f), h1(param_1)) * (h1(param_2) - 0.5f)) * 0.07999999821186065673828125f;
    float2 q = u + float2(gj, 0.0f);
    float ch = _123_P[2] / _123_R.x;
    float2 param_3 = q;
    float4 sc = tx(param_3);
    float2 param_4 = q + float2(ch, 0.0f);
    float2 param_5 = q - float2(ch, 0.0f);
    float3 col = float3(tx(param_4).x, sc.y, tx(param_5).z);
    float scan = 0.699999988079071044921875f + (0.300000011920928955078125f * sin(((u.y * _123_P[0]) * 3.1400001049041748046875f) - (((_123_t * _123_P[1]) / 100.0f) * 8.0f)));
    float band = 0.60000002384185791015625f + (0.4000000059604644775390625f * smoothstep(0.0f, 0.0500000007450580596923828125f, abs(frac(u.y - (((_123_t * _123_P[1]) / 100.0f) * 0.20000000298023223876953125f)) - 0.5f)));
    float2 param_6 = floor(_123_t * 20.0f).xx;
    float fl = 1.0f - (((_123_P[3] / 100.0f) * 0.5f) * h1(param_6));
    float3 param_7 = col;
    col = ((((((lerp(col, lum(param_7).xxx, 0.5f.xxx) * _123_C0.xyz) * 1.60000002384185791015625f) * scan) * band) * fl) * _123_P[5]) / 100.0f.xxx;
    float4 param_8 = c;
    float3 param_9 = col;
    float param_10 = sc.w * 0.920000016689300537109375f;
    float param_11 = _123_P[6];
    float4 _327 = nmix(param_8, param_9, param_10, param_11);
    o = _327;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_aura", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _209_R : packoffset(c0);
    float _209_t : packoffset(c0.z);
    float _209_B : packoffset(c0.w);
    float _209_Bi : packoffset(c1);
    float _209_ri : packoffset(c1.y);
    float _209_KC : packoffset(c1.z);
    float _209_P[8] : packoffset(c2);
    float4 _209_C0 : packoffset(c10);
    float4 _209_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _170 = p.x < 0.0f;
    bool _177;
    if (!_170)
    {
        _177 = p.y < 0.0f;
    }
    else
    {
        _177 = _170;
    }
    bool _184;
    if (!_177)
    {
        _184 = p.x > 1.0f;
    }
    else
    {
        _184 = _177;
    }
    bool _191;
    if (!_184)
    {
        _191 = p.y > 1.0f;
    }
    else
    {
        _191 = _184;
    }
    if (_191)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _209_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _281;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _281 = lum(param_5) * s.w;
        }
        else
        {
            _281 = s.w;
        }
        v = _281;
    }
    float k = max(_209_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float SDF(float2 p, float m, float th, float rp)
{
    float2 q = 1.0f.xx / _209_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float ins = step(0.5f, MK(param, param_1, param_2));
    float best = rp;
    for (int i = 0; i < 20; i++)
    {
        float a = float(i) * 0.31415998935699462890625f;
        float2 dir = float2(cos(a), sin(a)) * q;
        float lo = 0.0f;
        float hi = -1.0f;
        for (int k = 1; k <= 7; k++)
        {
            float rr = (rp * float(k)) / 7.0f;
            if (rr >= best)
            {
                break;
            }
            float2 param_3 = p + (dir * rr);
            float param_4 = m;
            float param_5 = th;
            if (step(0.5f, MK(param_3, param_4, param_5)) != ins)
            {
                hi = rr;
                break;
            }
            lo = rr;
        }
        if (hi > 0.0f)
        {
            for (int b = 0; b < 4; b++)
            {
                float mi = (lo + hi) * 0.5f;
                float2 param_6 = p + (dir * mi);
                float param_7 = m;
                float param_8 = th;
                if (step(0.5f, MK(param_6, param_7, param_8)) != ins)
                {
                    hi = mi;
                }
                else
                {
                    lo = mi;
                }
            }
            best = min(best, hi);
        }
    }
    float _494;
    if (ins > 0.5f)
    {
        _494 = best;
    }
    else
    {
        _494 = -best;
    }
    return _494;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _209_R;
    float asp = _209_R.x / _209_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float RD = _209_P[0];
    float2 AS = float2(_209_R.x / _209_R.y, 1.0f);
    float pul = 1.0f + (((_209_P[1] / 100.0f) * 0.3499999940395355224609375f) * sin(_209_t * 3.2000000476837158203125f));
    float2 param_1 = ((u * AS) * 5.0f) + float2(0.0f, (-_209_t) * 1.2999999523162841796875f);
    float _575 = fbm(param_1);
    float2 param_2 = ((u * AS) * 12.0f) + float2(_209_t * 0.4000000059604644775390625f, (-_209_t) * 2.599999904632568359375f);
    float _595 = fbm(param_2);
    float n = (_575 * 0.60000002384185791015625f) + (_595 * 0.4000000059604644775390625f);
    float2 lu = u - float2(0.0f, (((((n - 0.5f) * RD) / _209_R.y) * _209_P[2]) / 100.0f) * 0.800000011920928955078125f);
    float2 param_3 = lu;
    float param_4 = _209_P[4];
    float param_5 = _209_P[5] / 100.0f;
    float param_6 = RD * 1.60000002384185791015625f;
    float sd = SDF(param_3, param_4, param_5, param_6);
    float reach = (RD * pul) * ((1.0f - ((_209_P[2] / 100.0f) * 0.60000002384185791015625f)) + (((_209_P[2] / 100.0f) * 1.2999999523162841796875f) * n));
    float od = max(-sd, 0.0f);
    float _655;
    if (sd > 0.0f)
    {
        _655 = 0.0f;
    }
    else
    {
        _655 = pow(clamp(1.0f - (od / max(reach, 1.0f)), 0.0f, 1.0f), 1.7000000476837158203125f);
    }
    float k = _655;
    float3 col = ((((lerp(_209_C1.xyz, _209_C0.xyz, pow(k, 1.5f).xxx) * k) * 1.7000000476837158203125f) + ((1.0f.xxx * pow(k, 8.0f)) * 0.800000011920928955078125f)) * _209_P[3]) / 100.0f.xxx;
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = k;
    float param_10 = _209_P[6];
    float4 _705 = nmix(param_7, param_8, param_9, param_10);
    o = _705;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_sparks", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _121_R : packoffset(c0);
    float _121_t : packoffset(c0.z);
    float _121_B : packoffset(c0.w);
    float _121_Bi : packoffset(c1);
    float _121_ri : packoffset(c1.y);
    float _121_KC : packoffset(c1.z);
    float _121_P[8] : packoffset(c2);
    float4 _121_C0 : packoffset(c10);
    float4 _121_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _80 = p.x < 0.0f;
    bool _88;
    if (!_80)
    {
        _88 = p.y < 0.0f;
    }
    else
    {
        _88 = _80;
    }
    bool _96;
    if (!_88)
    {
        _96 = p.x > 1.0f;
    }
    else
    {
        _96 = _88;
    }
    bool _103;
    if (!_96)
    {
        _103 = p.y > 1.0f;
    }
    else
    {
        _103 = _96;
    }
    if (_103)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _121_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _196;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _196 = lum(param_5) * s.w;
        }
        else
        {
            _196 = s.w;
        }
        v = _196;
    }
    float k = max(_121_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _121_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _121_R;
    float asp = _121_R.x / _121_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_121_R.x / _121_R.y, 1.0f);
    float cs = 1.0f / _121_P[0];
    float2 q = (u * AS) / cs.xx;
    float2 id = floor(q);
    float3 acc = 0.0f.xxx;
    float spd = _121_P[1] / 100.0f;
    float th = _121_P[5] / 100.0f;
    float2 _572;
    for (int L = 0; L < 2; L++)
    {
        float fl = float(L);
        for (int j = -2; j <= 2; j++)
        {
            for (int i = -2; i <= 2; i++)
            {
                float2 cid = id + float2(float(i), float(j));
                float2 param_1 = cid + (fl * 7.69999980926513671875f).xx;
                float h = h1(param_1);
                float2 param_2 = ((cid * 1.2999999523162841796875f) + fl.xx) + 2.0f.xx;
                float h2 = h1(param_2);
                float2 param_3 = ((cid * 0.699999988079071044921875f) + 5.0f.xx) + fl.xx;
                float h3 = h1(param_3);
                float2 o0 = cid + float2(h, h2);
                float2 sp = (o0 * cs) / AS;
                float2 param_4 = sp;
                float param_5 = _121_P[4];
                float param_6 = th;
                float param_7 = (cs * _121_R.y) * 0.449999988079071044921875f;
                float em = MKD(param_4, param_5, param_6, param_7);
                if (em < 0.5f)
                {
                    continue;
                }
                float2 e = (cs * 0.89999997615814208984375f).xx / AS;
                float2 param_8 = sp + float2(e.x, 0.0f);
                float param_9 = _121_P[4];
                float param_10 = th;
                float param_11 = 4.0f;
                float2 param_12 = sp - float2(e.x, 0.0f);
                float param_13 = _121_P[4];
                float param_14 = th;
                float param_15 = 4.0f;
                float gx = MKD(param_8, param_9, param_10, param_11) - MKD(param_12, param_13, param_14, param_15);
                float2 param_16 = sp + float2(0.0f, e.y);
                float param_17 = _121_P[4];
                float param_18 = th;
                float param_19 = 4.0f;
                float2 param_20 = sp - float2(0.0f, e.y);
                float param_21 = _121_P[4];
                float param_22 = th;
                float param_23 = 4.0f;
                float gy = MKD(param_16, param_17, param_18, param_19) - MKD(param_20, param_21, param_22, param_23);
                if (length(float2(gx, gy)) > 0.100000001490116119384765625f)
                {
                    _572 = -normalize(float2(gx, gy));
                }
                else
                {
                    _572 = float2(0.0f, 1.0f);
                }
                float2 nrm = _572;
                float per = 0.550000011920928955078125f + (h3 * 0.800000011920928955078125f);
                float tt = (_121_t * (0.3499999940395355224609375f + spd)) + (h * 9.0f);
                float life = frac(tt / per);
                float cyc = floor(tt / per);
                float2 param_24 = (cid + (cyc * 1.37000000476837158203125f).xx) + fl.xx;
                float hr = h1(param_24);
                if (hr > 0.60000002384185791015625f)
                {
                    continue;
                }
                float2 v0 = normalize(nrm + float2((hr - 0.300000011920928955078125f) * 1.60000002384185791015625f, 0.699999988079071044921875f)) * (0.800000011920928955078125f + (h2 * 0.89999997615814208984375f));
                float tau = life * 1.25f;
                float2 g = float2(0.0f, ((-_121_P[3]) / 100.0f) * 1.60000002384185791015625f);
                float2 p1 = (o0 + (v0 * tau)) + (((g * 0.5f) * tau) * tau);
                float t0 = max(tau - 0.07999999821186065673828125f, 0.0f);
                float2 p0 = (o0 + (v0 * t0)) + (((g * 0.5f) * t0) * t0);
                float2 pa = q - p0;
                float2 ba = p1 - p0;
                float hh = clamp(dot(pa, ba) / max(dot(ba, ba), 9.9999999747524270787835121154785e-07f), 0.0f, 1.0f);
                float dd = (length(pa - (ba * hh)) * cs) * _121_R.y;
                float s = _121_P[2] * (0.60000002384185791015625f + (h3 * 0.699999988079071044921875f));
                float fade = 1.0f - life;
                fade *= (fade * smoothstep(2.400000095367431640625f, 1.60000002384185791015625f, length(p1 - o0)));
                float k = (((exp(((-dd) * dd) / (s * s)) * 3.0f) + (exp((-dd) / (s * 3.0f)) * 0.25f)) * fade) * (0.4000000059604644775390625f + (hh * 0.89999997615814208984375f));
                acc += (lerp(_121_C0.xyz, float3(1.0f, 0.959999978542327880859375f, 0.85000002384185791015625f), (0.550000011920928955078125f * (1.0f - life)).xxx) * k);
            }
        }
    }
    float3 param_25 = acc;
    float4 param_26 = c;
    float3 param_27 = acc;
    float param_28 = min(1.0f, lum(param_25));
    float param_29 = _121_P[6];
    float4 _798 = nmix(param_26, param_27, param_28, param_29);
    o = _798;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_stardust", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 cs = (40.0f / (_114_P[0] / 100.0f)).xx;
    float2 g = (u * _114_R) / cs;
    float2 id = floor(g);
    float3 col = 0.0f.xxx;
    float al = 0.0f;
    for (int j = -1; j <= 1; j++)
    {
        for (int i = -1; i <= 1; i++)
        {
            float2 cid = id + float2(float(i), float(j));
            float2 param_1 = cid;
            float2 param_2 = cid + 2.7000000476837158203125f.xx;
            float2 cp = cid + float2(h1(param_1), h1(param_2));
            float2 cu = (cp * cs) / _114_R;
            float2 param_3 = cu;
            float param_4 = _114_P[4];
            float param_5 = _114_P[5] / 100.0f;
            float m0 = MK(param_3, param_4, param_5);
            if (m0 < 0.100000001490116119384765625f)
            {
                continue;
            }
            float2 param_6 = cid + 9.0f.xx;
            float ph = 0.5f + (0.5f * sin((((_114_t * _114_P[2]) / 100.0f) * 4.0f) + (h1(param_6) * 30.0f)));
            float2 dq = (g - cp) * cs;
            float ray = max(smoothstep(2.0f, 0.0f, abs(dq.x)) * smoothstep(_114_P[1] * 2.0f, 0.0f, abs(dq.y)), smoothstep(2.0f, 0.0f, abs(dq.y)) * smoothstep(_114_P[1] * 2.0f, 0.0f, abs(dq.x)));
            float core = smoothstep(5.0f, 0.0f, length(dq)) * 1.5f;
            float s = ((ray + core) * ph) * m0;
            float2 param_7 = cu;
            col += (((((_114_C0.xyz * 0.60000002384185791015625f) + (tx(param_7).xyz * 0.60000002384185791015625f)) * s) * _114_P[3]) / 100.0f.xxx);
            al = max(al, s);
        }
    }
    float4 param_8 = c;
    float3 param_9 = col;
    float param_10 = clamp(al, 0.0f, 1.0f);
    float param_11 = _114_P[6];
    float4 _501 = nmix(param_8, param_9, param_10, param_11);
    o = _501;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_extrude", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float an = radians(_99_P[1]) + ((_99_t * _99_P[2]) / 100.0f);
    float2 dv = float2(cos(an), sin(an)) / _99_R;
    float th = _99_P[5] / 100.0f;
    float3 col = 0.0f.xxx;
    float al = 0.0f;
    float2 param_1 = u;
    float param_2 = _99_P[4];
    float param_3 = th;
    if (MK(param_1, param_2, param_3) > 0.5f)
    {
        float2 param_4 = u;
        col = tx(param_4).xyz;
        al = 1.0f;
    }
    else
    {
        for (int k = 1; k <= 64; k++)
        {
            float fk = (float(k) / 64.0f) * _99_P[0];
            float2 param_5 = u + (dv * fk);
            float param_6 = _99_P[4];
            float param_7 = th;
            if (MK(param_5, param_6, param_7) > 0.5f)
            {
                float dk = fk / max(1.0f, _99_P[0]);
                float2 param_8 = u + (dv * fk);
                col = lerp(tx(param_8).xyz * (1.0f - (_99_P[3] / 100.0f)), _99_C0.xyz, 0.5f.xxx) * (1.0f - (((dk * _99_P[3]) / 100.0f) * 0.60000002384185791015625f));
                al = 1.0f;
                break;
            }
        }
    }
    float4 param_9 = c;
    float3 param_10 = col;
    float param_11 = al;
    float param_12 = _99_P[6];
    float4 _419 = nmix(param_9, param_10, param_11, param_12);
    o = _419;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_shadow", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _92_R : packoffset(c0);
    float _92_t : packoffset(c0.z);
    float _92_B : packoffset(c0.w);
    float _92_Bi : packoffset(c1);
    float _92_ri : packoffset(c1.y);
    float _92_KC : packoffset(c1.z);
    float _92_P[8] : packoffset(c2);
    float4 _92_C0 : packoffset(c10);
    float4 _92_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _50 = p.x < 0.0f;
    bool _58;
    if (!_50)
    {
        _58 = p.y < 0.0f;
    }
    else
    {
        _58 = _50;
    }
    bool _66;
    if (!_58)
    {
        _66 = p.x > 1.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _73;
    if (!_66)
    {
        _73 = p.y > 1.0f;
    }
    else
    {
        _73 = _66;
    }
    if (_73)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _92_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _167;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _167 = lum(param_5) * s.w;
        }
        else
        {
            _167 = s.w;
        }
        v = _167;
    }
    float k = max(_92_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _92_R;
    float asp = _92_R.x / _92_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float an = radians(_92_P[1]);
    float2 dv = float2(cos(an), sin(an)) / _92_R;
    float th = _92_P[5] / 100.0f;
    float sh = 0.0f;
    for (int k = 1; k <= 48; k++)
    {
        float fk = float(k) / 48.0f;
        float2 param_1 = u - ((dv * fk) * _92_P[0]);
        float param_2 = _92_P[4];
        float param_3 = th;
        if (MK(param_1, param_2, param_3) > 0.5f)
        {
            sh = 1.0f - ((fk * _92_P[2]) / 100.0f);
            break;
        }
    }
    float2 param_4 = u;
    float param_5 = _92_P[4];
    float param_6 = th;
    float inside = MK(param_4, param_5, param_6);
    float a2 = ((sh * (1.0f - inside)) * _92_P[3]) / 100.0f;
    float4 base = c;
    float4 _326;
    if (_92_P[6] > 1.5f)
    {
        _326 = float4(_92_C0.xyz * a2, a2);
    }
    else
    {
        _326 = float4(lerp(base.xyz, _92_C0.xyz, a2.xxx), max(base.w, a2));
    }
    o = _326;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_scanner", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _96_R : packoffset(c0);
    float _96_t : packoffset(c0.z);
    float _96_B : packoffset(c0.w);
    float _96_Bi : packoffset(c1);
    float _96_ri : packoffset(c1.y);
    float _96_KC : packoffset(c1.z);
    float _96_P[8] : packoffset(c2);
    float4 _96_C0 : packoffset(c10);
    float4 _96_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _96_R;
    float asp = _96_R.x / _96_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float ph = frac(_96_t / _96_P[0]);
    float _144;
    if (_96_P[3] < 0.5f)
    {
        _144 = 1.0f - u.y;
    }
    else
    {
        _144 = u.x;
    }
    float pos = _144;
    float _161;
    if (_96_P[3] < 0.5f)
    {
        _161 = _96_R.y;
    }
    else
    {
        _161 = _96_R.x;
    }
    float dl = (pos - ph) * _161;
    float beam = smoothstep(_96_P[1], 0.0f, abs(dl));
    float glow = (((_96_P[2] / 100.0f) * _96_P[1]) * 2.0f) / (abs(dl) + (_96_P[1] * 2.0f));
    float _200;
    if (_96_P[4] > 0.5f)
    {
        _200 = step(dl, 0.0f);
    }
    else
    {
        _200 = 1.0f;
    }
    float seen = _200;
    float2 param_1 = u;
    float4 sc = tx(param_1);
    float grid = (((max(step(0.959999978542327880859375f, frac((u.x * _96_R.x) / 24.0f)), step(0.959999978542327880859375f, frac((u.y * _96_R.y) / 24.0f))) * _96_P[5]) / 100.0f) * smoothstep(-200.0f, 0.0f, dl)) * step(dl, 0.0f);
    float3 col = ((sc.xyz * seen) + ((_96_C0.xyz * ((beam * 2.0f) + (glow * 0.60000002384185791015625f))) * max(sc.w, 0.25f))) + ((_96_C0.xyz * grid) * sc.w);
    float4 param_2 = c;
    float3 param_3 = col;
    float param_4 = max(sc.w * seen, beam);
    float param_5 = _96_P[6];
    float4 _289 = nmix(param_2, param_3, param_4, param_5);
    o = _289;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_rain", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _156_R : packoffset(c0);
    float _156_t : packoffset(c0.z);
    float _156_B : packoffset(c0.w);
    float _156_Bi : packoffset(c1);
    float _156_ri : packoffset(c1.y);
    float _156_KC : packoffset(c1.z);
    float _156_P[8] : packoffset(c2);
    float4 _156_C0 : packoffset(c10);
    float4 _156_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _156_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _156_R;
    float asp = _156_R.x / _156_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_156_R.x / _156_R.y, 1.0f);
    float2 q = (u * AS) * _156_P[0];
    float2 param_1 = float2(floor(q.x), 3.0f);
    float2 id = floor(float2(q.x, q.y + ((((_156_t * _156_P[2]) / 100.0f) * h1(param_1)) * 2.0f)));
    float2 off = 0.0f.xx;
    float dm = 0.0f;
    for (int j = -1; j <= 1; j++)
    {
        for (int i = -1; i <= 1; i++)
        {
            float2 cid = id + float2(float(i), float(j));
            float2 param_2 = float2(cid.x, 3.0f);
            float2 qq = float2(q.x, q.y + ((((_156_t * _156_P[2]) / 100.0f) * h1(param_2)) * 2.0f));
            float2 param_3 = cid;
            float2 param_4 = cid + 1.89999997615814208984375f.xx;
            float2 cp = cid + float2(h1(param_3), h1(param_4));
            float2 param_5 = cid + 4.400000095367431640625f.xx;
            float rad = ((0.180000007152557373046875f * _156_P[1]) / 100.0f) * (0.5f + h1(param_5));
            float2 dq = (qq - cp) * float2(1.0f, 0.800000011920928955078125f);
            float l = length(dq);
            if (l < rad)
            {
                off = (dq / rad.xx) * sqrt(1.0f - ((l * l) / (rad * rad)));
                dm = max(dm, 1.0f);
            }
        }
    }
    float2 param_6 = u;
    float param_7 = (_156_P[3] / 100.0f) * 25.0f;
    float3 fog = blur(param_6, param_7).xyz * (1.0f - ((_156_P[3] / 100.0f) * 0.25f));
    float2 param_8 = u - (((off * _156_P[4]) / 100.0f.xx) * 0.0500000007450580596923828125f);
    float3 drop = tx(param_8).xyz * 1.10000002384185791015625f;
    float3 col = lerp(fog, drop, dm.xxx);
    float4 param_9 = c;
    float3 param_10 = col;
    float param_11 = 1.0f;
    float param_12 = _156_P[5];
    float4 _417 = nmix(param_9, param_10, param_11, param_12);
    o = _417;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_matrix", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_114_R.x / _114_R.y, 1.0f);
    float nc = _114_P[0];
    float2 cs = float2(1.0f / nc, ((1.0f / nc) * AS.x) * 1.39999997615814208984375f);
    float2 cell = floor(u / cs);
    float2 fu = frac(u / cs);
    float2 param_1 = float2(cell.x, 1.0f);
    float h = h1(param_1);
    float head = frac(((((-_114_t) * _114_P[1]) / 100.0f) * (0.300000011920928955078125f + (h * 0.5f))) + (h * 7.0f));
    float yy = 1.0f - (cell.y * cs.y);
    float dh = frac(yy - head);
    float tail = 1.0f - smoothstep(0.0f, _114_P[2] / 100.0f, dh);
    float2 gp = floor(fu * float2(4.0f, 6.0f));
    float2 param_2 = (gp + (cell * 7.0f)) + floor((((_114_t * _114_P[3]) / 100.0f) * 4.0f) + (h * 10.0f)).xx;
    float bit = step(0.5f, h1(param_2));
    float glyph = (((bit * step(0.119999997317790985107421875f, fu.x)) * step(fu.x, 0.87999999523162841796875f)) * step(0.100000001490116119384765625f, fu.y)) * step(fu.y, 0.89999997615814208984375f);
    float2 cu = (cell + 0.5f.xx) * cs;
    float2 param_3 = cu;
    float param_4 = _114_P[5];
    float param_5 = _114_P[6] / 100.0f;
    float m0 = MK(param_3, param_4, param_5);
    float k = (glyph * tail) * (0.25f + (0.75f * m0));
    float2 param_6 = u;
    float3 col = ((_114_C0.xyz * k) + (((1.0f.xxx * glyph) * smoothstep(0.02999999932944774627685546875f, 0.0f, dh)) * m0)) + ((tx(param_6).xyz * _114_P[4]) / 100.0f.xxx);
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = clamp(k + (_114_P[4] / 100.0f), 0.0f, 1.0f);
    float param_10 = _114_P[7];
    float4 _502 = nmix(param_7, param_8, param_9, param_10);
    o = _502;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_ripple", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _96_R : packoffset(c0);
    float _96_t : packoffset(c0.z);
    float _96_B : packoffset(c0.w);
    float _96_Bi : packoffset(c1);
    float _96_ri : packoffset(c1.y);
    float _96_KC : packoffset(c1.z);
    float _96_P[8] : packoffset(c2);
    float4 _96_C0 : packoffset(c10);
    float4 _96_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _96_R;
    float asp = _96_R.x / _96_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_96_R.x / _96_R.y, 1.0f);
    float2 dv = (u - (float2(_96_P[0], _96_P[1]) / 100.0f.xx)) * AS;
    float rr = length(dv);
    float w = sin(((rr * _96_P[2]) * 6.280000209808349609375f) - (((_96_t * _96_P[4]) / 100.0f) * 6.0f)) * exp((((-rr) * _96_P[5]) / 100.0f) * 6.0f);
    float2 off = ((normalize(dv + 9.9999997473787516355514526367188e-05f.xx) * w) * _96_P[3]) / _96_R.y.xx;
    float2 param_1 = u - ((off / AS) * AS.y);
    float4 sc = tx(param_1);
    float3 col = sc.xyz + (((max(0.0f, w) * _96_P[6]) / 100.0f) * 0.3499999940395355224609375f).xxx;
    float4 param_2 = c;
    float3 param_3 = col;
    float param_4 = max(sc.w, 0.0f);
    float param_5 = _96_P[7];
    float4 _236 = nmix(param_2, param_3, param_4, param_5);
    o = _236;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_hex", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 g = (u * _99_R) / _99_P[0].xx;
    float2 s3 = float2(1.0f, 1.73205077648162841796875f);
    float2 a = mod(g, s3) - (s3 * 0.5f);
    float2 b = mod(g - (s3 * 0.5f), s3) - (s3 * 0.5f);
    bool2 _331 = (dot(a, a) < dot(b, b)).xx;
    float2 hv = float2(_331.x ? a.x : b.x, _331.y ? a.y : b.y);
    float2 hc = g - hv;
    float2 cu = (hc * _99_P[0]) / _99_R;
    float2 param_1 = cu;
    float4 sc = tx(param_1);
    float2 param_2 = cu;
    float param_3 = _99_P[4];
    float param_4 = _99_P[5] / 100.0f;
    float m0 = MK(param_2, param_3, param_4);
    float hd = max(abs(hv.x), dot(abs(hv), float2(0.5f, 0.866025388240814208984375f)));
    float pu = 0.5f + (0.5f * sin((((_99_t * _99_P[2]) / 100.0f) * 4.0f) + dot(hc, float2(0.300000011920928955078125f, 0.20000000298023223876953125f))));
    float3 param_5 = sc.xyz + 0.100000001490116119384765625f.xxx;
    float sz = ((0.5f * (1.0f - (_99_P[1] / 100.0f))) * lerp(1.0f, (m0 * lum(param_5)) * 1.60000002384185791015625f, _99_P[4] / 100.0f)) * (0.85000002384185791015625f + (0.1500000059604644775390625f * pu));
    float fill = smoothstep(sz, sz - 0.02999999932944774627685546875f, hd);
    float edge = ((smoothstep(0.039999999105930328369140625f, 0.0f, abs(hd - sz)) * _99_P[3]) / 100.0f) * m0;
    float3 col = (sc.xyz * fill) + (_99_C0.xyz * edge);
    float4 param_6 = c;
    float3 param_7 = col;
    float param_8 = clamp((fill * sc.w) + edge, 0.0f, 1.0f);
    float param_9 = _99_P[6];
    float4 _469 = nmix(param_6, param_7, param_8, param_9);
    o = _469;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_tiles", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _96_R : packoffset(c0);
    float _96_t : packoffset(c0.z);
    float _96_B : packoffset(c0.w);
    float _96_Bi : packoffset(c1);
    float _96_ri : packoffset(c1.y);
    float _96_KC : packoffset(c1.z);
    float _96_P[8] : packoffset(c2);
    float4 _96_C0 : packoffset(c10);
    float4 _96_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _96_R;
    float asp = _96_R.x / _96_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_96_R.x / _96_R.y, 1.0f);
    float2 q = (u * AS) * _96_P[0];
    float2 cell = floor(q);
    float2 fq = frac(q) - 0.5f.xx;
    float ph = (((_96_t * _96_P[1]) / 100.0f) * 2.0f) - ((((cell.x + cell.y) * _96_P[2]) / 100.0f) * 0.25f);
    float cs = cos(ph * 3.141590118408203125f);
    float sx = abs(cs);
    float inx = step(abs(fq.x), sx * (0.5f - ((_96_P[3] / 100.0f) * 0.5f)));
    float iny = step(abs(fq.y), 0.5f - ((_96_P[3] / 100.0f) * 0.5f));
    float2 src = (((cell + 0.5f.xx) + float2(fq.x / max(sx, 0.001000000047497451305389404296875f), fq.y)) / _96_P[0].xx) / AS;
    float2 param_1 = src;
    float4 sc = tx(param_1);
    float3 _235;
    if (cs > 0.0f)
    {
        _235 = sc.xyz * (0.60000002384185791015625f + (0.4000000059604644775390625f * sx));
    }
    else
    {
        _235 = _96_C0.xyz * (0.60000002384185791015625f + (0.4000000059604644775390625f * sx));
    }
    float3 col = _235;
    float a2 = inx * iny;
    float _267;
    if (cs > 0.0f)
    {
        _267 = sc.w;
    }
    else
    {
        _267 = 1.0f;
    }
    float4 param_2 = c;
    float3 param_3 = col * a2;
    float param_4 = a2 * _267;
    float param_5 = _96_P[4];
    float4 _283 = nmix(param_2, param_3, param_4, param_5);
    o = _283;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_blocks", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _111_R : packoffset(c0);
    float _111_t : packoffset(c0.z);
    float _111_B : packoffset(c0.w);
    float _111_Bi : packoffset(c1);
    float _111_ri : packoffset(c1.y);
    float _111_KC : packoffset(c1.z);
    float _111_P[8] : packoffset(c2);
    float4 _111_C0 : packoffset(c10);
    float4 _111_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _111_R;
    float asp = _111_R.x / _111_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float sd = floor(((_111_t * _111_P[2]) / 100.0f) * 10.0f);
    float row = floor((u.y * _111_R.y) / _111_P[1]);
    float2 param_1 = float2(row, sd);
    float on = step(1.0f - (_111_P[4] / 100.0f), h1(param_1));
    float2 param_2 = float2(sd, row * 3.099999904632568359375f);
    float sh = ((((h1(param_2) - 0.5f) * _111_P[0]) / 100.0f) * 0.20000000298023223876953125f) * on;
    float cw = (_111_P[3] / _111_R.x) * on;
    float2 q = u + float2(sh, 0.0f);
    float2 param_3 = q;
    float4 sc = tx(param_3);
    float2 param_4 = q + float2(cw, 0.0f);
    float2 param_5 = q - float2(cw, 0.0f);
    float3 col = float3(tx(param_4).x, sc.y, tx(param_5).z);
    float4 param_6 = c;
    float3 param_7 = col;
    float param_8 = sc.w;
    float param_9 = _111_P[5];
    float4 _246 = nmix(param_6, param_7, param_8, param_9);
    o = _246;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_thermal", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _168_R : packoffset(c0);
    float _168_t : packoffset(c0.z);
    float _168_B : packoffset(c0.w);
    float _168_Bi : packoffset(c1);
    float _168_ri : packoffset(c1.y);
    float _168_KC : packoffset(c1.z);
    float _168_P[8] : packoffset(c2);
    float4 _168_C0 : packoffset(c10);
    float4 _168_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _168_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _168_R;
    float asp = _168_R.x / _168_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float2 param_2 = u;
    float param_3 = (_168_P[3] / 100.0f) * 12.0f;
    float4 sc = lerp(tx(param_1), blur(param_2, param_3), (_168_P[3] / 100.0f).xxxx);
    float3 param_4 = sc.xyz;
    float2 param_5 = (u * _168_R) + (frac(_168_t) * 91.0f).xx;
    float l = clamp(((((lum(param_4) - 0.5f) * _168_P[0]) / 100.0f) + 0.5f) + ((((h1(param_5) - 0.5f) * _168_P[1]) / 100.0f) * 0.20000000298023223876953125f), 0.0f, 1.0f);
    float3 col = clamp(float3((1.5f * l) - 0.20000000298023223876953125f, (((1.60000002384185791015625f * l) * l) * l) + 0.0f, (((1.0f - l) * sin(l * 3.1400001049041748046875f)) * 1.2999999523162841796875f) + ((((l * l) * l) * l) * 1.2000000476837158203125f)), 0.0f.xxx, 1.0f.xxx);
    col *= (1.0f - (((_168_P[2] / 100.0f) * 0.25f) * (0.5f + (0.5f * sin((u.y * _168_R.y) * 1.2000000476837158203125f)))));
    float4 param_6 = c;
    float3 param_7 = col;
    float param_8 = sc.w;
    float param_9 = _168_P[4];
    float4 _347 = nmix(param_6, param_7, param_8, param_9);
    o = _347;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_flow", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _202_R : packoffset(c0);
    float _202_t : packoffset(c0.z);
    float _202_B : packoffset(c0.w);
    float _202_Bi : packoffset(c1);
    float _202_ri : packoffset(c1.y);
    float _202_KC : packoffset(c1.z);
    float _202_P[8] : packoffset(c2);
    float4 _202_C0 : packoffset(c10);
    float4 _202_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _163 = p.x < 0.0f;
    bool _170;
    if (!_163)
    {
        _170 = p.y < 0.0f;
    }
    else
    {
        _170 = _163;
    }
    bool _177;
    if (!_170)
    {
        _177 = p.x > 1.0f;
    }
    else
    {
        _177 = _170;
    }
    bool _184;
    if (!_177)
    {
        _184 = p.y > 1.0f;
    }
    else
    {
        _184 = _177;
    }
    if (_184)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _202_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _274;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _274 = lum(param_5) * s.w;
        }
        else
        {
            _274 = s.w;
        }
        v = _274;
    }
    float k = max(_202_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _202_R;
    float asp = _202_R.x / _202_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(_202_R.x / _202_R.y, 1.0f);
    float2 q = (u * AS) * _202_P[0];
    float2 param_1 = q + float2(((_202_t * _202_P[1]) / 100.0f) * 0.20000000298023223876953125f, 0.0f);
    float _418 = fbm(param_1);
    float2 param_2 = (q * 2.2999999523162841796875f) - float2(0.0f, ((_202_t * _202_P[1]) / 100.0f) * 0.1500000059604644775390625f);
    float _434 = fbm(param_2);
    float pot = (_418 * 3.0f) + _434;
    float ln = frac((pot * _202_P[2]) * 0.20000000298023223876953125f);
    float _line = smoothstep((_202_P[3] / 100.0f) * 0.5f, 0.0f, (abs(ln - 0.5f) - 0.5f) + ((_202_P[3] / 100.0f) * 0.5f));
    float2 param_3 = u;
    float param_4 = _202_P[5];
    float param_5 = _202_P[6] / 100.0f;
    float m0 = MK(param_3, param_4, param_5);
    float2 param_6 = u;
    float3 ic = tx(param_6).xyz;
    float3 col = (((((ic * 1.2999999523162841796875f) + (_202_C0.xyz * 0.300000011920928955078125f)) * _line) * m0) * _202_P[4]) / 100.0f.xxx;
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = _line * m0;
    float param_10 = _202_P[7];
    float4 _509 = nmix(param_7, param_8, param_9, param_10);
    o = _509;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_topo", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _104_R : packoffset(c0);
    float _104_t : packoffset(c0.z);
    float _104_B : packoffset(c0.w);
    float _104_Bi : packoffset(c1);
    float _104_ri : packoffset(c1.y);
    float _104_KC : packoffset(c1.z);
    float _104_P[8] : packoffset(c2);
    float4 _104_C0 : packoffset(c10);
    float4 _104_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _63 = p.x < 0.0f;
    bool _71;
    if (!_63)
    {
        _71 = p.y < 0.0f;
    }
    else
    {
        _71 = _63;
    }
    bool _79;
    if (!_71)
    {
        _79 = p.x > 1.0f;
    }
    else
    {
        _79 = _71;
    }
    bool _86;
    if (!_79)
    {
        _86 = p.y > 1.0f;
    }
    else
    {
        _86 = _79;
    }
    if (_86)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _104_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _179;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _179 = lum(param_5) * s.w;
        }
        else
        {
            _179 = s.w;
        }
        v = _179;
    }
    float k = max(_104_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _104_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _104_R;
    float asp = _104_R.x / _104_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _104_P[5] / 100.0f;
    float2 param_1 = u;
    float param_2 = _104_P[4];
    float param_3 = th;
    float m0 = MK(param_1, param_2, param_3);
    float2 param_4 = u;
    float param_5 = 5.0f;
    float3 param_6 = blur(param_4, param_5).xyz;
    float l = lum(param_6);
    float f = frac((l * _104_P[0]) - (((_104_t * _104_P[1]) / 100.0f) * 0.300000011920928955078125f));
    float ln = smoothstep((_104_P[2] / 100.0f) * 0.5f, 0.0f, min(f, 1.0f - f));
    float3 col = (((lerp(_104_C0.xyz, _104_C1.xyz, l.xxx) * ln) * m0) * _104_P[3]) / 100.0f.xxx;
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = ln * m0;
    float param_10 = _104_P[6];
    float4 _446 = nmix(param_7, param_8, param_9, param_10);
    o = _446;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_halftone", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _120_R : packoffset(c0);
    float _120_t : packoffset(c0.z);
    float _120_B : packoffset(c0.w);
    float _120_Bi : packoffset(c1);
    float _120_ri : packoffset(c1.y);
    float _120_KC : packoffset(c1.z);
    float _120_P[8] : packoffset(c2);
    float4 _120_C0 : packoffset(c10);
    float4 _120_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2x2 rot(float a)
{
    float c = cos(a);
    float s = sin(a);
    return float2x2(float2(c, -s), float2(s, c));
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _80 = p.x < 0.0f;
    bool _88;
    if (!_80)
    {
        _88 = p.y < 0.0f;
    }
    else
    {
        _88 = _80;
    }
    bool _95;
    if (!_88)
    {
        _95 = p.x > 1.0f;
    }
    else
    {
        _95 = _88;
    }
    bool _102;
    if (!_95)
    {
        _102 = p.y > 1.0f;
    }
    else
    {
        _102 = _95;
    }
    if (_102)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _120_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _195;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _195 = lum(param_5) * s.w;
        }
        else
        {
            _195 = s.w;
        }
        v = _195;
    }
    float k = max(_120_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _120_R;
    float asp = _120_R.x / _120_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _120_P[5] / 100.0f;
    float an = _120_P[1] * 0.01744999922811985015869140625f;
    float param_1 = an;
    float2 p = mul(u * _120_R, rot(param_1));
    float2 cell = floor(p / _120_P[0].xx);
    float2 f = frac(p / _120_P[0].xx) - 0.5f.xx;
    float param_2 = -an;
    float2 cc = mul((cell + 0.5f.xx) * _120_P[0], rot(param_2)) / _120_R;
    float2 param_3 = cc;
    float param_4 = _120_P[4];
    float param_5 = th;
    float m0 = MK(param_3, param_4, param_5);
    float2 param_6 = cc;
    float3 param_7 = tx(param_6).xyz;
    float l = lum(param_7);
    float rr = (0.5f * sqrt(l)) * (1.0f + (((_120_P[2] / 100.0f) * 0.25f) * sin(((_120_t * 3.0f) + (cell.x * 0.300000011920928955078125f)) + (cell.y * 0.20000000298023223876953125f))));
    float dd = smoothstep(rr, rr - 0.07999999821186065673828125f, length(f)) * m0;
    float4 param_8 = c;
    float3 param_9 = ((_120_C0.xyz * dd) * _120_P[3]) / 100.0f.xxx;
    float param_10 = dd;
    float param_11 = _120_P[6];
    float4 _438 = nmix(param_8, param_9, param_10, param_11);
    o = _438;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_mosaic", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _114_P[5] / 100.0f;
    float2 b = floor((u * _114_R) / _114_P[0].xx);
    float2 cc = ((b + 0.5f.xx) * _114_P[0]) / _114_R;
    float2 param_1 = cc;
    float param_2 = _114_P[4];
    float param_3 = th;
    float m0 = MK(param_1, param_2, param_3);
    float2 param_4 = b;
    float ph = floor((((_114_t * _114_P[1]) / 100.0f) * 4.0f) + (h1(param_4) * 10.0f));
    float2 param_5 = b + (ph * 0.12999999523162841796875f).xx;
    float on = step(1.0f - (_114_P[2] / 100.0f), h1(param_5));
    float2 f = frac((u * _114_R) / _114_P[0].xx);
    float ed = ((step(0.0599999986588954925537109375f, f.x) * step(0.0599999986588954925537109375f, f.y)) * step(f.x, 0.939999997615814208984375f)) * step(f.y, 0.939999997615814208984375f);
    float2 param_6 = b + ph.xx;
    float2 param_7 = cc;
    float3 col = ((lerp(_114_C0.xyz, _114_C1.xyz, h1(param_6).xxx) * (0.4000000059604644775390625f.xxx + (tx(param_7).xyz * 1.2000000476837158203125f))) * _114_P[3]) / 100.0f.xxx;
    float4 param_8 = c;
    float3 param_9 = col;
    float param_10 = (m0 * on) * ed;
    float param_11 = _114_P[6];
    float4 _448 = nmix(param_8, param_9, param_10, param_11);
    o = _448;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_ants", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 st = 1.0f.xx / _99_R;
    float th = _99_P[5] / 100.0f;
    float e = 0.0f;
    for (int k = 0; k < 4; k++)
    {
        float a = float(k) * 0.785000026226043701171875f;
        float2 o2 = (float2(cos(a), sin(a)) * st) * _99_P[0];
        float2 param_1 = u + o2;
        float param_2 = _99_P[4];
        float param_3 = th;
        float2 param_4 = u - o2;
        float param_5 = _99_P[4];
        float param_6 = th;
        e = max(e, abs(MK(param_1, param_2, param_3) - MK(param_4, param_5, param_6)));
    }
    float sw = (((atan2(d.y, d.x) * max(r, 0.0199999995529651641845703125f)) * _99_R.y) / _99_P[1]) - (((_99_t * _99_P[2]) / 100.0f) * 3.0f);
    float ds = step(0.5f, frac(sw));
    float3 col = ((lerp(_99_C0.xyz, _99_C1.xyz, ds.xxx) * e) * _99_P[3]) / 100.0f.xxx;
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = e;
    float param_10 = _99_P[6];
    float4 _414 = nmix(param_7, param_8, param_9, param_10);
    o = _414;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_echo", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 st = 1.0f.xx / _99_R;
    float th = _99_P[5] / 100.0f;
    float rd = _99_P[2];
    float g = 0.0f;
    float wt = 0.0f;
    for (int k = 1; k <= 8; k++)
    {
        float rk = (rd * float(k)) / 8.0f;
        float s4 = 0.0f;
        for (int a = 0; a < 10; a++)
        {
            float an = (float(a) * 0.628300011157989501953125f) + (float(k) * 0.37000000476837158203125f);
            float2 param_1 = u + ((float2(cos(an), sin(an)) * st) * rk);
            float param_2 = _99_P[4];
            float param_3 = th;
            s4 += MK(param_1, param_2, param_3);
        }
        float w = 1.0f / float(k);
        g += ((s4 / 10.0f) * w);
        wt += w;
    }
    g = clamp((g / wt) * 1.60000002384185791015625f, 0.0f, 1.0f);
    float2 param_4 = u;
    float param_5 = _99_P[4];
    float param_6 = th;
    float ins = MK(param_4, param_5, param_6);
    float ou = 1.0f - g;
    float ring = (pow(0.5f + (0.5f * sin(((ou * _99_P[0]) * 6.28299999237060546875f) - (((_99_t * _99_P[1]) / 100.0f) * 6.0f))), 5.0f) * smoothstep(0.0f, 0.119999997317790985107421875f, g)) * (1.0f - ins);
    float3 col = ((lerp(_99_C0.xyz, _99_C1.xyz, ou.xxx) * ring) * _99_P[3]) / 100.0f.xxx;
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = ring;
    float param_10 = _99_P[6];
    float4 _457 = nmix(param_7, param_8, param_9, param_10);
    o = _457;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_glitchobj", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _114_P[5] / 100.0f;
    float row = floor(u.y * _114_P[2]);
    float tk = floor(((_114_t * _114_P[1]) / 100.0f) * 12.0f);
    float2 param_1 = float2(row, tk);
    float on = step(0.550000011920928955078125f, h1(param_1));
    float2 param_2 = float2(row * 1.7000000476837158203125f, tk);
    float sh = ((((h1(param_2) - 0.5f) * 0.1500000059604644775390625f) * _114_P[0]) / 100.0f) * on;
    float2 q = u + float2(sh, 0.0f);
    float2 param_3 = q;
    float param_4 = _114_P[4];
    float param_5 = th;
    float m1 = MK(param_3, param_4, param_5);
    float cs = ((_114_P[3] / 100.0f) * 0.008000000379979610443115234375f) * on;
    float2 param_6 = q + float2(cs, 0.0f);
    float2 param_7 = q;
    float2 param_8 = q - float2(cs, 0.0f);
    float3 col = float3(tx(param_6).x, tx(param_7).y, tx(param_8).z);
    float4 param_9 = c;
    float3 param_10 = col;
    float param_11 = m1 * on;
    float param_12 = _114_P[6];
    float4 _411 = nmix(param_9, param_10, param_11, param_12);
    o = _411;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_electric", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _162_R : packoffset(c0);
    float _162_t : packoffset(c0.z);
    float _162_B : packoffset(c0.w);
    float _162_Bi : packoffset(c1);
    float _162_ri : packoffset(c1.y);
    float _162_KC : packoffset(c1.z);
    float _162_P[8] : packoffset(c2);
    float4 _162_C0 : packoffset(c10);
    float4 _162_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _123 = p.x < 0.0f;
    bool _130;
    if (!_123)
    {
        _130 = p.y < 0.0f;
    }
    else
    {
        _130 = _123;
    }
    bool _137;
    if (!_130)
    {
        _137 = p.x > 1.0f;
    }
    else
    {
        _137 = _130;
    }
    bool _144;
    if (!_137)
    {
        _144 = p.y > 1.0f;
    }
    else
    {
        _144 = _137;
    }
    if (_144)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _162_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _237;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _237 = lum(param_5) * s.w;
        }
        else
        {
            _237 = s.w;
        }
        v = _237;
    }
    float k = max(_162_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _162_R;
    float asp = _162_R.x / _162_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 st = 1.0f.xx / _162_R;
    float th = _162_P[5] / 100.0f;
    float tt = ((_162_t * _162_P[2]) / 100.0f) * 3.0f;
    float2 param_1 = (u * 18.0f) + float2(tt, 0.0f);
    float2 param_2 = ((u * 18.0f) + float2(0.0f, tt)) + 7.0f.xx;
    float2 j = (((float2(nz(param_1), nz(param_2)) - 0.5f.xx) * st) * _162_P[1]) * 0.25f;
    float e = 0.0f;
    for (int k = 0; k < 4; k++)
    {
        float a = float(k) * 0.785000026226043701171875f;
        float2 o2 = (float2(cos(a), sin(a)) * st) * _162_P[0];
        float2 param_3 = (u + j) + o2;
        float param_4 = _162_P[4];
        float param_5 = th;
        float2 param_6 = (u + j) - o2;
        float param_7 = _162_P[4];
        float param_8 = th;
        e = max(e, abs(MK(param_3, param_4, param_5) - MK(param_6, param_7, param_8)));
    }
    float2 param_9 = floor(_162_t * 20.0f).xx;
    float fl = 0.60000002384185791015625f + (0.4000000059604644775390625f * step(0.300000011920928955078125f, h1(param_9)));
    float2 param_10 = (u * 6.0f) + _162_t.xx;
    float3 col = (((lerp(_162_C0.xyz, _162_C1.xyz, nz(param_10).xxx) * e) * fl) * _162_P[3]) / 100.0f.xxx;
    float4 param_11 = c;
    float3 param_12 = col;
    float param_13 = e * fl;
    float param_14 = _162_P[6];
    float4 _515 = nmix(param_11, param_12, param_13, param_14);
    o = _515;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_rainbow", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _206_R : packoffset(c0);
    float _206_t : packoffset(c0.z);
    float _206_B : packoffset(c0.w);
    float _206_Bi : packoffset(c1);
    float _206_ri : packoffset(c1.y);
    float _206_KC : packoffset(c1.z);
    float _206_P[8] : packoffset(c2);
    float4 _206_C0 : packoffset(c10);
    float4 _206_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _167 = p.x < 0.0f;
    bool _174;
    if (!_167)
    {
        _174 = p.y < 0.0f;
    }
    else
    {
        _174 = _167;
    }
    bool _181;
    if (!_174)
    {
        _181 = p.x > 1.0f;
    }
    else
    {
        _181 = _174;
    }
    bool _188;
    if (!_181)
    {
        _188 = p.y > 1.0f;
    }
    else
    {
        _188 = _181;
    }
    if (_188)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _206_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _278;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _278 = lum(param_5) * s.w;
        }
        else
        {
            _278 = s.w;
        }
        v = _278;
    }
    float k = max(_206_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float3 rgb(float3 c)
{
    float3 p = abs((frac(c.xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx);
    return lerp(1.0f.xxx, clamp(p - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), c.y.xxx) * c.z;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _206_R;
    float asp = _206_R.x / _206_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _206_P[5] / 100.0f;
    float2 param_1 = u;
    float param_2 = _206_P[4];
    float param_3 = th;
    float m0 = MK(param_1, param_2, param_3);
    float2 param_4 = u * 3.0f;
    float _463 = fbm(param_4);
    float h = frac(((((u.x + (u.y * 0.60000002384185791015625f)) * _206_P[0]) * 0.300000011920928955078125f) - (((_206_t * _206_P[1]) / 100.0f) * 0.20000000298023223876953125f)) + (_463 * 0.300000011920928955078125f));
    float3 param_5 = float3(h, _206_P[2] / 100.0f, 1.0f);
    float3 rb = rgb(param_5);
    float3 param_6 = c.xyz;
    float3 col = rb * lerp(1.0f, lum(param_6) * 1.60000002384185791015625f, _206_P[3] / 100.0f);
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = m0;
    float param_10 = _206_P[6];
    float4 _499 = nmix(param_7, param_8, param_9, param_10);
    o = _499;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_chrome", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _99_P[5] / 100.0f;
    float2 param_1 = u;
    float param_2 = _99_P[4];
    float param_3 = th;
    float m0 = MK(param_1, param_2, param_3);
    float2 ex = float2(_99_P[3], 0.0f) / _99_R;
    float2 ey = float2(0.0f, _99_P[3]) / _99_R;
    float2 param_4 = u + ex;
    float3 param_5 = tx(param_4).xyz;
    float2 param_6 = u - ex;
    float3 param_7 = tx(param_6).xyz;
    float hx = lum(param_5) - lum(param_7);
    float2 param_8 = u + ey;
    float3 param_9 = tx(param_8).xyz;
    float2 param_10 = u - ey;
    float3 param_11 = tx(param_10).xyz;
    float hy = lum(param_9) - lum(param_11);
    float3 n = normalize(float3(((-hx) * _99_P[0]) / 25.0f, ((-hy) * _99_P[0]) / 25.0f, 1.0f));
    float env = 0.5f + (0.5f * sin(((((n.x * 3.0f) + (n.y * 2.0f)) + (u.y * 2.0f)) * 3.0f) - (((_99_t * _99_P[2]) / 100.0f) * 2.0f)));
    float3 col = lerp(0.0599999986588954925537109375f.xxx, _99_C0.xyz, env.xxx) + ((pow(max(0.0f, dot(n, float3(0.3903600275516510009765625f, 0.487950026988983154296875f, 0.780720055103302001953125f))), 40.0f) * _99_P[1]) / 100.0f).xxx;
    float4 param_12 = c;
    float3 param_13 = col;
    float param_14 = m0;
    float param_15 = _99_P[6];
    float4 _436 = nmix(param_12, param_13, param_14, param_15);
    o = _436;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_glitter", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _114_P[5] / 100.0f;
    float cs = _114_P[1] * 3.0f;
    float2 g = (u * _114_R) / cs.xx;
    float2 id = floor(g);
    float2 f = frac(g) - 0.5f.xx;
    float2 param_1 = id;
    float rn = h1(param_1);
    float on = step(1.0f - (_114_P[0] / 300.0f), rn);
    float2 param_2 = ((id + 0.5f.xx) * cs) / _114_R;
    float param_3 = _114_P[4];
    float param_4 = th;
    float m0 = MK(param_2, param_3, param_4);
    float tw = pow(max(0.0f, sin((((_114_t * _114_P[2]) / 100.0f) * 4.0f) + (rn * 40.0f))), 8.0f);
    float star = (((max(0.0f, (0.07999999821186065673828125f / (abs(f.x) + 0.0199999995529651641845703125f)) - 0.5f) * max(0.0f, 1.0f - (abs(f.y) * 6.0f))) + (max(0.0f, (0.07999999821186065673828125f / (abs(f.y) + 0.0199999995529651641845703125f)) - 0.5f) * max(0.0f, 1.0f - (abs(f.x) * 6.0f)))) * 0.300000011920928955078125f) + (smoothstep(0.25f, 0.0f, length(f)) * 1.5f);
    float a = clamp(((star * tw) * on) * m0, 0.0f, 1.0f);
    float4 param_5 = c;
    float3 param_6 = ((_114_C0.xyz * a) * _114_P[3]) / 100.0f.xxx;
    float param_7 = a;
    float param_8 = _114_P[6];
    float4 _448 = nmix(param_5, param_6, param_7, param_8);
    o = _448;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_sweep", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _99_P[5] / 100.0f;
    float2 param_1 = u;
    float param_2 = _99_P[4];
    float param_3 = th;
    float m0 = MK(param_1, param_2, param_3);
    float2 dr = float2(cos(_99_P[0] * 0.01744999922811985015869140625f), sin(_99_P[0] * 0.01744999922811985015869140625f));
    float pp = dot((u - 0.5f.xx) * float2(_99_R.x / _99_R.y, 1.0f), dr);
    float x = (frac(((_99_t * _99_P[2]) / 100.0f) * 0.25f) * 3.0f) - 1.5f;
    float b = exp(-pow((pp - x) / (((_99_P[1] / 100.0f) * 0.5f) + 0.00999999977648258209228515625f), 2.0f));
    float3 param_4 = c.xyz;
    float4 param_5 = c;
    float3 param_6 = ((((_99_C0.xyz * b) * m0) * _99_P[3]) / 100.0f.xxx) * (0.5f + lum(param_4));
    float param_7 = b * m0;
    float param_8 = _99_P[6];
    float4 _390 = nmix(param_5, param_6, param_7, param_8);
    o = _390;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"n_mirror", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _104_R : packoffset(c0);
    float _104_t : packoffset(c0.z);
    float _104_B : packoffset(c0.w);
    float _104_Bi : packoffset(c1);
    float _104_ri : packoffset(c1.y);
    float _104_KC : packoffset(c1.z);
    float _104_P[8] : packoffset(c2);
    float4 _104_C0 : packoffset(c10);
    float4 _104_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 blur(float2 u, float r)
{
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -3; i <= 3; i++)
    {
        for (int j = -3; j <= 3; j++)
        {
            float2 k = float2(float(i), float(j));
            float g = exp((-dot(k, k)) / 8.0f);
            s += (T.SampleLevel(_T_sampler, u + (((k * r) / 3.0f.xx) / _104_R), 0.0f) * g);
            w += g;
        }
    }
    return s / w.xxxx;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _63 = p.x < 0.0f;
    bool _71;
    if (!_63)
    {
        _71 = p.y < 0.0f;
    }
    else
    {
        _71 = _63;
    }
    bool _79;
    if (!_71)
    {
        _79 = p.x > 1.0f;
    }
    else
    {
        _79 = _71;
    }
    bool _86;
    if (!_79)
    {
        _86 = p.y > 1.0f;
    }
    else
    {
        _86 = _79;
    }
    if (_86)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _104_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _179;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _179 = lum(param_5) * s.w;
        }
        else
        {
            _179 = s.w;
        }
        v = _179;
    }
    float k = max(_104_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _104_R;
    float asp = _104_R.x / _104_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float th = _104_P[5] / 100.0f;
    float fl = 1.0f - (_104_P[0] / 100.0f);
    float dd = fl - u.y;
    if (dd > 0.0f)
    {
        float2 q = float2(u.x, fl + dd);
        float fd = clamp(1.0f - (dd / ((_104_P[1] / 100.0f) + 0.001000000047497451305389404296875f)), 0.0f, 1.0f);
        float4 _404;
        if (_104_P[2] > 1.0f)
        {
            float2 param_1 = q;
            float param_2 = ((_104_P[2] / 100.0f) * 8.0f) * ((dd * 4.0f) + 0.20000000298023223876953125f);
            _404 = blur(param_1, param_2);
        }
        else
        {
            float2 param_3 = q;
            _404 = tx(param_3);
        }
        float4 sv = _404;
        float2 param_4 = q;
        float param_5 = _104_P[4];
        float param_6 = th;
        float a = ((MK(param_4, param_5, param_6) * fd) * _104_P[3]) / 100.0f;
        float4 param_7 = c;
        float3 param_8 = sv.xyz;
        float param_9 = a;
        float param_10 = _104_P[6];
        float4 _452 = nmix(param_7, param_8, param_9, param_10);
        o = _452;
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=bc", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 x = c.xyz;
    x = clamp((x * _35_P[0]) / 100.0f.xxx, 0.0f.xxx, 1.0f.xxx);
    x = (((x - 0.5f.xxx) * _35_P[1]) / 100.0f.xxx) + 0.5f.xxx;
    o = float4(clamp(x, 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=sat", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 x = c.xyz;
    float s = _35_P[0] / 100.0f;
    x = mul(x, float3x3(float3(0.212999999523162841796875f + (0.787000000476837158203125f * s), 0.212999999523162841796875f - (0.212999999523162841796875f * s), 0.212999999523162841796875f - (0.212999999523162841796875f * s)), float3(0.714999973773956298828125f - (0.714999973773956298828125f * s), 0.714999973773956298828125f + (0.2849999964237213134765625f * s), 0.714999973773956298828125f - (0.714999973773956298828125f * s)), float3(0.0719999969005584716796875f - (0.0719999969005584716796875f * s), 0.0719999969005584716796875f - (0.0719999969005584716796875f * s), 0.0719999969005584716796875f + (0.927999973297119140625f * s))));
    o = float4(clamp(x, 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=hue", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 x = c.xyz;
    float a = radians(_35_P[0]);
    float cs = cos(a);
    float sn = sin(a);
    x = mul(x, float3x3(float3((0.212999999523162841796875f + (cs * 0.787000000476837158203125f)) - (sn * 0.212999999523162841796875f), (0.212999999523162841796875f - (cs * 0.212999999523162841796875f)) + (sn * 0.14300000667572021484375f), (0.212999999523162841796875f - (cs * 0.212999999523162841796875f)) - (sn * 0.787000000476837158203125f)), float3((0.714999973773956298828125f - (cs * 0.714999973773956298828125f)) - (sn * 0.714999973773956298828125f), (0.714999973773956298828125f + (cs * 0.2849999964237213134765625f)) + (sn * 0.14000000059604644775390625f), (0.714999973773956298828125f - (cs * 0.714999973773956298828125f)) + (sn * 0.714999973773956298828125f)), float3((0.0719999969005584716796875f - (cs * 0.0719999969005584716796875f)) + (sn * 0.927999973297119140625f), (0.0719999969005584716796875f - (cs * 0.0719999969005584716796875f)) - (sn * 0.28299999237060546875f), (0.0719999969005584716796875f + (cs * 0.927999973297119140625f)) + (sn * 0.0719999969005584716796875f))));
    o = float4(clamp(x, 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=gray", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 x = c.xyz;
    float g = 1.0f - min(1.0f, _35_P[0] / 100.0f);
    x = mul(x, float3x3(float3(0.2125999927520751953125f + (0.7874000072479248046875f * g), 0.2125999927520751953125f - (0.2125999927520751953125f * g), 0.2125999927520751953125f - (0.2125999927520751953125f * g)), float3(0.715200006961822509765625f - (0.715200006961822509765625f * g), 0.715200006961822509765625f + (0.284799993038177490234375f * g), 0.715200006961822509765625f - (0.715200006961822509765625f * g)), float3(0.072200000286102294921875f - (0.072200000286102294921875f * g), 0.072200000286102294921875f - (0.072200000286102294921875f * g), 0.072200000286102294921875f + (0.927799999713897705078125f * g))));
    o = float4(clamp(x, 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=sepia", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 x = c.xyz;
    float g = 1.0f - min(1.0f, _35_P[0] / 100.0f);
    x = mul(x, float3x3(float3(0.39300000667572021484375f + (0.60699999332427978515625f * g), 0.3490000069141387939453125f - (0.3490000069141387939453125f * g), 0.272000014781951904296875f - (0.272000014781951904296875f * g)), float3(0.768999993801116943359375f - (0.768999993801116943359375f * g), 0.68599998950958251953125f + (0.31400001049041748046875f * g), 0.533999979496002197265625f - (0.533999979496002197265625f * g)), float3(0.18899999558925628662109375f - (0.18899999558925628662109375f * g), 0.16799999773502349853515625f - (0.16799999773502349853515625f * g), 0.13099999725818634033203125f + (0.869000017642974853515625f * g))));
    o = float4(clamp(x, 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=inv", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 x = c.xyz;
    float v = min(1.0f, _35_P[0] / 100.0f);
    x = lerp(x, 1.0f.xxx - x, v.xxx);
    o = float4(clamp(x, 0.0f.xxx, 1.0f.xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=blur", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _106_R : packoffset(c0);
    float _106_t : packoffset(c0.z);
    float _106_B : packoffset(c0.w);
    float _106_Bi : packoffset(c1);
    float _106_ri : packoffset(c1.y);
    float _106_KC : packoffset(c1.z);
    float _106_P[8] : packoffset(c2);
    float4 _106_C0 : packoffset(c10);
    float4 _106_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 e_tz(float2 p)
{
    bool _38 = p.x < 0.0f;
    bool _46;
    if (!_38)
    {
        _46 = p.y < 0.0f;
    }
    else
    {
        _46 = _38;
    }
    bool _54;
    if (!_46)
    {
        _54 = p.x > 1.0f;
    }
    else
    {
        _54 = _46;
    }
    bool _61;
    if (!_54)
    {
        _61 = p.y > 1.0f;
    }
    else
    {
        _61 = _54;
    }
    float4 _62;
    if (_61)
    {
        _62 = 0.0f.xxxx;
    }
    else
    {
        _62 = T.SampleLevel(_T_sampler, p, 0.0f);
    }
    return _62;
}

float4 e_unp(float4 q)
{
    float4 _77;
    if (q.w > 0.0f)
    {
        _77 = float4(q.xyz / q.w.xxx, q.w);
    }
    else
    {
        _77 = 0.0f.xxxx;
    }
    return _77;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _106_R;
    float asp = _106_R.x / _106_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float sg = max(_106_P[0], 9.9999997473787516355514526367188e-05f);
    int n = int(min(ceil(sg * 3.0f), 255.0f));
    float2 _159;
    if (_106_P[7] < 0.5f)
    {
        _159 = float2(1.0f / _106_R.x, 0.0f);
    }
    else
    {
        _159 = float2(0.0f, 1.0f / _106_R.y);
    }
    float2 dv = _159;
    float4 s = 0.0f.xxxx;
    float w = 0.0f;
    for (int i = -255; i <= 255; i++)
    {
        if ((i < (-n)) || (i > n))
        {
            continue;
        }
        float g = exp((-float(i * i)) / ((2.0f * sg) * sg));
        float2 param_1 = u + (dv * float(i));
        float4 q = e_tz(param_1);
        s += (float4(q.xyz * q.w, q.w) * g);
        w += g;
    }
    float4 param_2 = s / w.xxxx;
    o = e_unp(param_2);
    if (_106_P[0] <= 0.0f)
    {
        o = c;
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=colz", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _235_R : packoffset(c0);
    float _235_t : packoffset(c0.z);
    float _235_B : packoffset(c0.w);
    float _235_Bi : packoffset(c1);
    float _235_ri : packoffset(c1.y);
    float _235_KC : packoffset(c1.z);
    float _235_P[8] : packoffset(c2);
    float4 _235_C0 : packoffset(c10);
    float4 _235_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float3 e_hsl(float h, float s, float l)
{
    float3 k = clamp(abs(mod((h * 6.0f).xxx + float3(0.0f, 4.0f, 2.0f), 6.0f.xxx) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx);
    return l.xxx + (((k - 0.5f.xxx) * s) * (1.0f - abs((2.0f * l) - 1.0f)));
}

float e_lum(float3 c)
{
    return dot(c, float3(0.300000011920928955078125f, 0.589999973773956298828125f, 0.10999999940395355224609375f));
}

float3 e_clip(inout float3 c)
{
    float3 param = c;
    float l = e_lum(param);
    float n = min(c.x, min(c.y, c.z));
    float x = max(c.x, max(c.y, c.z));
    if (n < 0.0f)
    {
        c = l.xxx + (((c - l.xxx) * l) / (l - n).xxx);
    }
    if (x > 1.0f)
    {
        c = l.xxx + (((c - l.xxx) * (1.0f - l)) / (x - l).xxx);
    }
    return c;
}

float4 e_comp(float4 b, float3 cs, float as, float3 B2)
{
    return float4(((cs * ((1.0f - b.w) * as)) + (b.xyz * ((1.0f - as) * b.w))) + (B2 * (as * b.w)), as + (b.w * (1.0f - as)));
}

float4 e_unp(float4 q)
{
    float4 _206;
    if (q.w > 0.0f)
    {
        _206 = float4(q.xyz / q.w.xxx, q.w);
    }
    else
    {
        _206 = 0.0f.xxxx;
    }
    return _206;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _235_R;
    float asp = _235_R.x / _235_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float3 _273;
    if (_235_P[1] > 0.0f)
    {
        float param_1 = frac((_235_t * _235_P[1]) / 360.0f);
        float param_2 = 0.89999997615814208984375f;
        float param_3 = 0.5f;
        _273 = e_hsl(param_1, param_2, param_3);
    }
    else
    {
        _273 = _235_C0.xyz;
    }
    float3 cs = _273;
    float3 param_4 = c.xyz;
    float3 param_5 = cs;
    float3 param_6 = cs + (e_lum(param_4) - e_lum(param_5)).xxx;
    float3 _309 = e_clip(param_6);
    float3 BB = _309;
    float4 param_7 = c;
    float3 param_8 = cs;
    float param_9 = _235_P[0] / 100.0f;
    float3 param_10 = BB;
    float4 q = e_comp(param_7, param_8, param_9, param_10);
    q *= c.w;
    float4 param_11 = q;
    o = e_unp(param_11);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=addsub", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _111_R : packoffset(c0);
    float _111_t : packoffset(c0.z);
    float _111_B : packoffset(c0.w);
    float _111_Bi : packoffset(c1);
    float _111_ri : packoffset(c1.y);
    float _111_KC : packoffset(c1.z);
    float _111_P[8] : packoffset(c2);
    float4 _111_C0 : packoffset(c10);
    float4 _111_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 e_comp(float4 b, float3 cs, float as, float3 B2)
{
    return float4(((cs * ((1.0f - b.w) * as)) + (b.xyz * ((1.0f - as) * b.w))) + (B2 * (as * b.w)), as + (b.w * (1.0f - as)));
}

float4 e_unp(float4 q)
{
    float4 _82;
    if (q.w > 0.0f)
    {
        _82 = float4(q.xyz / q.w.xxx, q.w);
    }
    else
    {
        _82 = 0.0f.xxxx;
    }
    return _82;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _111_R;
    float asp = _111_R.x / _111_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float as = _111_P[1] / 100.0f;
    float4 q;
    if (_111_P[0] < 0.5f)
    {
        q = float4(min((c.xyz * c.w) + (_111_C0.xyz * as), 1.0f.xxx), min(1.0f, c.w + as));
    }
    else
    {
        float4 param_1 = c;
        float3 param_2 = _111_C0.xyz;
        float param_3 = as;
        float3 param_4 = c.xyz * _111_C0.xyz;
        q = e_comp(param_1, param_2, param_3, param_4);
    }
    q *= c.w;
    float4 param_5 = q;
    o = e_unp(param_5);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=bloom", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _67_R : packoffset(c0);
    float _67_t : packoffset(c0.z);
    float _67_B : packoffset(c0.w);
    float _67_Bi : packoffset(c1);
    float _67_ri : packoffset(c1.y);
    float _67_KC : packoffset(c1.z);
    float _67_P[8] : packoffset(c2);
    float4 _67_C0 : packoffset(c10);
    float4 _67_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 e_unp(float4 q)
{
    float4 _36;
    if (q.w > 0.0f)
    {
        _36 = float4(q.xyz / q.w.xxx, q.w);
    }
    else
    {
        _36 = 0.0f.xxxx;
    }
    return _36;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _67_R;
    float asp = _67_R.x / _67_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float4 b = H.SampleLevel(_H_sampler, u, 0.0f);
    float k = _67_P[1] / 100.0f;
    float4 param_1 = float4(min((c.xyz * c.w) + ((b.xyz * b.w) * k), 1.0f.xxx), min(1.0f, c.w + (b.w * k)));
    o = e_unp(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=crop", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _37_R : packoffset(c0);
    float _37_t : packoffset(c0.z);
    float _37_B : packoffset(c0.w);
    float _37_Bi : packoffset(c1);
    float _37_ri : packoffset(c1.y);
    float _37_KC : packoffset(c1.z);
    float _37_P[8] : packoffset(c2);
    float4 _37_C0 : packoffset(c10);
    float4 _37_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _37_R.x, (1.0f - u.y) * _37_R.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _37_R;
    float asp = _37_R.x / _37_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float2 q = e_cx(param_1);
    bool _105 = q.x < ((_37_R.x * _37_P[0]) / 100.0f);
    bool _122;
    if (!_105)
    {
        _122 = q.x > (_37_R.x - ((_37_R.x * _37_P[1]) / 100.0f));
    }
    else
    {
        _122 = _105;
    }
    bool _136;
    if (!_122)
    {
        _136 = q.y < ((_37_R.y * _37_P[2]) / 100.0f);
    }
    else
    {
        _136 = _122;
    }
    bool _153;
    if (!_136)
    {
        _153 = q.y > (_37_R.y - ((_37_R.y * _37_P[3]) / 100.0f));
    }
    else
    {
        _153 = _136;
    }
    bool4 _157 = _153.xxxx;
    o = float4(_157.x ? 0.0f.xxxx.x : c.x, _157.y ? 0.0f.xxxx.y : c.y, _157.z ? 0.0f.xxxx.z : c.z, _157.w ? 0.0f.xxxx.w : c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=mirror", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 q = u;
    bool _78 = _35_P[0] > 0.5f;
    bool _84;
    if (_78)
    {
        _84 = q.y < 0.5f;
    }
    else
    {
        _84 = _78;
    }
    if (_84)
    {
        q.y = 1.0f - q.y;
    }
    bool _93 = _35_P[0] != 1.0f;
    bool _99;
    if (_93)
    {
        _99 = q.x > 0.5f;
    }
    else
    {
        _99 = _93;
    }
    if (_99)
    {
        q.x = 1.0f - q.x;
    }
    float2 param_1 = q;
    o = tx(param_1);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=kal", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _43_R : packoffset(c0);
    float _43_t : packoffset(c0.z);
    float _43_B : packoffset(c0.w);
    float _43_Bi : packoffset(c1);
    float _43_ri : packoffset(c1.y);
    float _43_KC : packoffset(c1.z);
    float _43_P[8] : packoffset(c2);
    float4 _43_C0 : packoffset(c10);
    float4 _43_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _43_R.x, (1.0f - u.y) * _43_R.y);
}

float2 e_cu(float2 p)
{
    return float2(p.x / _43_R.x, 1.0f - (p.y / _43_R.y));
}

float4 e_tz(float2 p)
{
    bool _78 = p.x < 0.0f;
    bool _85;
    if (!_78)
    {
        _85 = p.y < 0.0f;
    }
    else
    {
        _85 = _78;
    }
    bool _92;
    if (!_85)
    {
        _92 = p.x > 1.0f;
    }
    else
    {
        _92 = _85;
    }
    bool _99;
    if (!_92)
    {
        _99 = p.y > 1.0f;
    }
    else
    {
        _99 = _92;
    }
    float4 _101;
    if (_99)
    {
        _101 = 0.0f.xxxx;
    }
    else
    {
        _101 = T.SampleLevel(_T_sampler, p, 0.0f);
    }
    return _101;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _43_R;
    float asp = _43_R.x / _43_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float n = max(2.0f, floor(_43_P[0] + 0.5f));
    float a = 6.283185482025146484375f / n;
    float r0 = radians(_43_P[1] + (_43_t * _43_P[2]));
    float2 param_1 = u;
    float2 dv = e_cx(param_1) - (_43_R * 0.5f);
    float ang = mod(atan2(dv.y, dv.x), 6.283185482025146484375f);
    float i = min(n - 1.0f, floor(ang / a));
    float2 l;
    if (mod(i, 2.0f) < 0.5f)
    {
        float b = (-i) * a;
        l = float2((cos(b) * dv.x) - (sin(b) * dv.y), (sin(b) * dv.x) + (cos(b) * dv.y));
    }
    else
    {
        float b_1 = (-(i + 1.0f)) * a;
        l = float2((cos(b_1) * dv.x) - (sin(b_1) * dv.y), (sin(b_1) * dv.x) + (cos(b_1) * dv.y));
        l.y = -l.y;
    }
    float2 sp = float2((cos(-r0) * l.x) - (sin(-r0) * l.y), (sin(-r0) * l.x) + (cos(-r0) * l.y)) + (_43_R * 0.5f);
    float2 param_2 = sp;
    float2 param_3 = e_cu(param_2);
    o = e_tz(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=tile", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _40_R : packoffset(c0);
    float _40_t : packoffset(c0.z);
    float _40_B : packoffset(c0.w);
    float _40_Bi : packoffset(c1);
    float _40_ri : packoffset(c1.y);
    float _40_KC : packoffset(c1.z);
    float _40_P[8] : packoffset(c2);
    float4 _40_C0 : packoffset(c10);
    float4 _40_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _40_R.x, (1.0f - u.y) * _40_R.y);
}

float2 e_cu(float2 p)
{
    return float2(p.x / _40_R.x, 1.0f - (p.y / _40_R.y));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _40_R;
    float asp = _40_R.x / _40_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 n = float2(floor(_40_P[0] + 0.5f), floor(_40_P[1] + 0.5f));
    float2 param_1 = u;
    float2 q = (e_cx(param_1) * n) / _40_R;
    float2 param_2 = frac(q) * _40_R;
    float2 param_3 = e_cu(param_2);
    o = tx(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=pix", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _40_R : packoffset(c0);
    float _40_t : packoffset(c0.z);
    float _40_B : packoffset(c0.w);
    float _40_Bi : packoffset(c1);
    float _40_ri : packoffset(c1.y);
    float _40_KC : packoffset(c1.z);
    float _40_P[8] : packoffset(c2);
    float4 _40_C0 : packoffset(c10);
    float4 _40_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _40_R.x, (1.0f - u.y) * _40_R.y);
}

float2 e_cu(float2 p)
{
    return float2(p.x / _40_R.x, 1.0f - (p.y / _40_R.y));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _40_R;
    float asp = _40_R.x / _40_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 ab = max(1.0f.xx, ceil(_40_R / _40_P[0].xx));
    float2 param_1 = u;
    float2 cell = floor((e_cx(param_1) * ab) / _40_R);
    float2 param_2 = ((cell + 0.5f.xx) * _40_R) / ab;
    float2 param_3 = e_cu(param_2);
    o = tx(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=vig", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _37_R : packoffset(c0);
    float _37_t : packoffset(c0.z);
    float _37_B : packoffset(c0.w);
    float _37_Bi : packoffset(c1);
    float _37_ri : packoffset(c1.y);
    float _37_KC : packoffset(c1.z);
    float _37_P[8] : packoffset(c2);
    float4 _37_C0 : packoffset(c10);
    float4 _37_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _37_R.x, (1.0f - u.y) * _37_R.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _37_R;
    float asp = _37_R.x / _37_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float Rr = ((length(_37_R) / 2.0f) * _37_P[0]) / 100.0f;
    float r1 = Rr * (1.0f - (_37_P[1] / 100.0f));
    float2 param_1 = u;
    float k = clamp((length(e_cx(param_1) - (_37_R * 0.5f)) - r1) / max(Rr - r1, 9.9999997473787516355514526367188e-05f), 0.0f, 1.0f);
    if (Rr <= r1)
    {
        float2 param_2 = u;
        k = step(Rr, length(e_cx(param_2) - (_37_R * 0.5f)));
    }
    o = float4(c.xyz * (1.0f - k), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=strobe", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float ph = frac((_35_B + _35_Bi) / max(_35_P[0], 9.9999997473787516355514526367188e-05f));
    bool4 _98 = (ph < (_35_P[1] / 100.0f)).xxxx;
    o = float4(_98.x ? c.x : 0.0f.xxxx.x, _98.y ? c.y : 0.0f.xxxx.y, _98.z ? c.z : 0.0f.xxxx.z, _98.w ? c.w : 0.0f.xxxx.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=rgb", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _106_R : packoffset(c0);
    float _106_t : packoffset(c0.z);
    float _106_B : packoffset(c0.w);
    float _106_Bi : packoffset(c1);
    float _106_ri : packoffset(c1.y);
    float _106_KC : packoffset(c1.z);
    float _106_P[8] : packoffset(c2);
    float4 _106_C0 : packoffset(c10);
    float4 _106_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float4 e_tz(float2 p)
{
    bool _38 = p.x < 0.0f;
    bool _46;
    if (!_38)
    {
        _46 = p.y < 0.0f;
    }
    else
    {
        _46 = _38;
    }
    bool _54;
    if (!_46)
    {
        _54 = p.x > 1.0f;
    }
    else
    {
        _54 = _46;
    }
    bool _61;
    if (!_54)
    {
        _61 = p.y > 1.0f;
    }
    else
    {
        _61 = _54;
    }
    float4 _62;
    if (_61)
    {
        _62 = 0.0f.xxxx;
    }
    else
    {
        _62 = T.SampleLevel(_T_sampler, p, 0.0f);
    }
    return _62;
}

float4 e_unp(float4 q)
{
    float4 _77;
    if (q.w > 0.0f)
    {
        _77 = float4(q.xyz / q.w.xxx, q.w);
    }
    else
    {
        _77 = 0.0f.xxxx;
    }
    return _77;
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _106_R;
    float asp = _106_R.x / _106_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 sh = float2(_106_P[0] / _106_R.x, 0.0f);
    float2 param_1 = u + sh;
    float4 a = e_tz(param_1);
    float4 g = c;
    float2 param_2 = u - sh;
    float4 b = e_tz(param_2);
    float4 q = float4(a.x * a.w, g.y * g.w, b.z * b.w, min(1.0f, (a.w + g.w) + b.w));
    float4 param_3 = q;
    o = e_unp(param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=grain", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _52_R : packoffset(c0);
    float _52_t : packoffset(c0.z);
    float _52_B : packoffset(c0.w);
    float _52_Bi : packoffset(c1);
    float _52_ri : packoffset(c1.y);
    float _52_KC : packoffset(c1.z);
    float _52_P[8] : packoffset(c2);
    float4 _52_C0 : packoffset(c10);
    float4 _52_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _52_R.x, (1.0f - u.y) * _52_R.y);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _52_R;
    float asp = _52_R.x / _52_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float2 q = floor(e_cx(param_1) / max(_52_P[1], 1.0f).xx);
    float2 param_2 = q + (float2(17.299999237060546875f, 9.1000003814697265625f) * floor(_52_t * 60.0f));
    float v = h1(param_2);
    float3 bl = lerp((c.xyz * 2.0f) * v, 1.0f.xxx - (((1.0f.xxx - c.xyz) * 2.0f) * (1.0f - v)), step(0.5f.xxx, c.xyz));
    o = float4(lerp(c.xyz, bl, (_52_P[0] / 100.0f).xxx), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"=_ch", "eng", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float _96;
    if (_35_P[3] > 0.5f)
    {
        _96 = c.w;
    }
    else
    {
        _96 = 1.0f;
    }
    o = float4(c.x * _35_P[0], c.y * _35_P[1], c.z * _35_P[2], _96);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Шум", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _37_R : packoffset(c0);
    float _37_t : packoffset(c0.z);
    float _37_B : packoffset(c0.w);
    float _37_Bi : packoffset(c1);
    float _37_ri : packoffset(c1.y);
    float _37_KC : packoffset(c1.z);
    float _37_P[8] : packoffset(c2);
    float4 _37_C0 : packoffset(c10);
    float4 _37_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _37_R.x, (1.0f - u.y) * _37_R.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _37_R;
    float asp = _37_R.x / _37_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float2 q = floor(e_cx(param_1) / max(1.0f, _37_P[0]).xx);
    float f = floor(_37_t * 60.0f);
    float v = frac(sin(dot(q + float2(f * 13.1700000762939453125f, f * 7.309999942779541015625f), float2(12.98980045318603515625f, 78.233001708984375f))) * 43758.546875f);
    o = float4(v.xxx, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Красное поле", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = float4(_35_C0.xyz, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Цветные полосы", "gen", R"FX(static const float3 _108[7] = { 0.7530000209808349609375f.xxx, float3(0.7530000209808349609375f, 0.7530000209808349609375f, 0.0f), float3(0.0f, 0.7530000209808349609375f, 0.7530000209808349609375f), float3(0.0f, 0.7530000209808349609375f, 0.0f), float3(0.7530000209808349609375f, 0.0f, 0.7530000209808349609375f), float3(0.7530000209808349609375f, 0.0f, 0.0f), float3(0.0f, 0.0f, 0.7530000209808349609375f) };

cbuffer UB : register(b0)
{
    float2 _37_R : packoffset(c0);
    float _37_t : packoffset(c0.z);
    float _37_B : packoffset(c0.w);
    float _37_Bi : packoffset(c1);
    float _37_ri : packoffset(c1.y);
    float _37_KC : packoffset(c1.z);
    float _37_P[8] : packoffset(c2);
    float4 _37_C0 : packoffset(c10);
    float4 _37_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _37_R.x, (1.0f - u.y) * _37_R.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _37_R;
    float asp = _37_R.x / _37_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float2 Q = floor(e_cx(param_1));
    int i = 0;
    for (int j = 0; j < 7; j++)
    {
        if (floor((float(j) * _37_R.x) / 7.0f) <= Q.x)
        {
            i = j;
        }
    }
    int g = 0;
    for (int j_1 = 0; j_1 < 8; j_1++)
    {
        if (floor((float(j_1) * _37_R.x) / 8.0f) <= Q.x)
        {
            g = j_1;
        }
    }
    float v = floor(((float(g) * 255.0f) / 7.0f) + 0.5f) / 255.0f;
    float top = clamp((_37_R.y * 0.75f) - Q.y, 0.0f, 1.0f);
    o = float4(lerp(v.xxx, _108[i], top.xxx), 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Бегущая линия", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _49_R.x, (1.0f - u.y) * _49_R.y);
}

float cov(float x, float a, float b)
{
    return clamp(min(x + 1.0f, b) - max(x, a), 0.0f, 1.0f);
}

float4 ovr(float4 d, float4 s)
{
    float a = s.w + (d.w * (1.0f - s.w));
    float3 _94;
    if (a > 0.0f)
    {
        _94 = ((s.xyz * s.w) + ((d.xyz * d.w) * (1.0f - s.w))) / a.xxx;
    }
    else
    {
        _94 = 0.0f.xxx;
    }
    return float4(_94, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float T_1 = _49_t * 1000.0f;
    float bw = _49_P[0];
    float2 param_1 = u;
    float2 Q = floor(e_cx(param_1));
    float x0 = (frac(T_1 / 2500.0f) * (_49_R.x + bw)) - bw;
    float y0 = (frac(T_1 / 3500.0f) * (_49_R.y + bw)) - bw;
    float param_2 = Q.x;
    float param_3 = x0;
    float param_4 = x0 + bw;
    float a1 = cov(param_2, param_3, param_4);
    float param_5 = Q.y;
    float param_6 = y0;
    float param_7 = y0 + bw;
    float a2 = cov(param_5, param_6, param_7);
    bool4 _227 = (_49_P[1] > 0.5f).xxxx;
    float4 dc = float4(_227.x ? 0.0f.xxxx.x : float4(0.0f, 0.0f, 0.0f, 1.0f).x, _227.y ? 0.0f.xxxx.y : float4(0.0f, 0.0f, 0.0f, 1.0f).y, _227.z ? 0.0f.xxxx.z : float4(0.0f, 0.0f, 0.0f, 1.0f).z, _227.w ? 0.0f.xxxx.w : float4(0.0f, 0.0f, 0.0f, 1.0f).w);
    float4 param_8 = dc;
    float4 param_9 = float4(_49_C0.xyz, a1);
    dc = ovr(param_8, param_9);
    float4 param_10 = dc;
    float4 param_11 = float4(_49_C0.xyz, a2);
    dc = ovr(param_10, param_11);
    o = dc;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Полосы", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _43_R : packoffset(c0);
    float _43_t : packoffset(c0.z);
    float _43_B : packoffset(c0.w);
    float _43_Bi : packoffset(c1);
    float _43_ri : packoffset(c1.y);
    float _43_KC : packoffset(c1.z);
    float _43_P[8] : packoffset(c2);
    float4 _43_C0 : packoffset(c10);
    float4 _43_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _43_R.x, (1.0f - u.y) * _43_R.y);
}

float4 ovr(float4 d, float4 s)
{
    float a = s.w + (d.w * (1.0f - s.w));
    float3 _77;
    if (a > 0.0f)
    {
        _77 = ((s.xyz * s.w) + ((d.xyz * d.w) * (1.0f - s.w))) / a.xxx;
    }
    else
    {
        _77 = 0.0f.xxx;
    }
    return float4(_77, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _43_R;
    float asp = _43_R.x / _43_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float T_1 = _43_t * 1000.0f;
    float2 param_1 = u;
    float2 q = e_cx(param_1) - (_43_R * 0.5f);
    float a = -radians(_43_P[2]);
    float2 rq = float2((cos(a) * q.x) - (sin(a) * q.y), (sin(a) * q.x) + (cos(a) * q.y));
    float Rr = length(_43_R);
    float per = (Rr * 2.0f) / _43_P[0];
    float off = mod(T_1 / 8.0f, per);
    float x0 = ((-Rr) - per) + off;
    float ph = mod(rq.x - x0, per);
    float wd = (per * _43_P[1]) / 100.0f;
    float c2 = clamp(min(ph + 0.5f, (wd - ph) + 0.5f), 0.0f, 1.0f) + clamp((ph - per) + 0.5f, 0.0f, 1.0f);
    float4 _245;
    if (_43_P[3] > 0.5f)
    {
        _245 = 0.0f.xxxx;
    }
    else
    {
        _245 = float4(_43_C1.xyz, 1.0f);
    }
    float4 dc = _245;
    float4 param_2 = dc;
    float4 param_3 = float4(_43_C0.xyz, clamp(c2, 0.0f, 1.0f));
    o = ovr(param_2, param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Шашки", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _37_R : packoffset(c0);
    float _37_t : packoffset(c0.z);
    float _37_B : packoffset(c0.w);
    float _37_Bi : packoffset(c1);
    float _37_ri : packoffset(c1.y);
    float _37_KC : packoffset(c1.z);
    float _37_P[8] : packoffset(c2);
    float4 _37_C0 : packoffset(c10);
    float4 _37_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _37_R.x, (1.0f - u.y) * _37_R.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _37_R;
    float asp = _37_R.x / _37_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float2 Q = floor(e_cx(param_1) / _37_P[0].xx);
    float3 _111;
    if (mod(Q.x + Q.y, 2.0f) > 0.5f)
    {
        _111 = _37_C0.xyz;
    }
    else
    {
        _111 = _37_C1.xyz;
    }
    o = float4(_111, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Плазма", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _44_R : packoffset(c0);
    float _44_t : packoffset(c0.z);
    float _44_B : packoffset(c0.w);
    float _44_Bi : packoffset(c1);
    float _44_ri : packoffset(c1.y);
    float _44_KC : packoffset(c1.z);
    float _44_P[8] : packoffset(c2);
    float4 _44_C0 : packoffset(c10);
    float4 _44_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _44_R.x, (1.0f - u.y) * _44_R.y);
}

float3 e_hsl(float h, float s, float l)
{
    float3 k = clamp(abs(mod((h * 6.0f).xxx + float3(0.0f, 4.0f, 2.0f), 6.0f.xxx) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx);
    return l.xxx + (((k - 0.5f.xxx) * s) * (1.0f - abs((2.0f * l) - 1.0f)));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _44_R;
    float asp = _44_R.x / _44_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float k = _44_t;
    float2 param_1 = u;
    float2 q = e_cx(param_1);
    float param_2 = frac((k * 20.0f) / 360.0f);
    float param_3 = 0.699999988079071044921875f;
    float param_4 = 0.119999997317790985107421875f;
    float3 bg = e_hsl(param_2, param_3, param_4);
    float3 acc = bg;
    for (int i = 0; i < 4; i++)
    {
        float fi = float(i);
        float2 c2 = _44_R * float2(0.5f + (0.4000000059604644775390625f * sin((k * 0.60000002384185791015625f) + (fi * 1.7000000476837158203125f))), 0.5f + (0.4000000059604644775390625f * cos((k * 0.449999988079071044921875f) + (fi * 2.2999999523162841796875f))));
        float r_1 = max(_44_R.x, _44_R.y) * 0.550000011920928955078125f;
        float f = clamp(length(q - c2) / r_1, 0.0f, 1.0f);
        float param_5 = frac(((k * 40.0f) + (fi * 90.0f)) / 360.0f);
        float param_6 = _44_P[0] / 100.0f;
        float param_7 = 0.550000011920928955078125f;
        float3 cc = e_hsl(param_5, param_6, param_7);
        acc += ((cc * (1.0f - f)) * (0.85000002384185791015625f * (1.0f - f)));
    }
    o = float4(min(acc, 1.0f.xxx), 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Градиент", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _37_R : packoffset(c0);
    float _37_t : packoffset(c0.z);
    float _37_B : packoffset(c0.w);
    float _37_Bi : packoffset(c1);
    float _37_ri : packoffset(c1.y);
    float _37_KC : packoffset(c1.z);
    float _37_P[8] : packoffset(c2);
    float4 _37_C0 : packoffset(c10);
    float4 _37_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _37_R.x, (1.0f - u.y) * _37_R.y);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _37_R;
    float asp = _37_R.x / _37_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float2 q = e_cx(param_1);
    float a = radians(_37_P[0]);
    float2 dd = (float2(cos(a), sin(a)) * length(_37_R)) * 0.5f;
    float2 p0 = (_37_R * 0.5f) - dd;
    float f = clamp(dot(q - p0, dd * 2.0f) / dot(dd * 2.0f, dd * 2.0f), 0.0f, 1.0f);
    o = float4(lerp(_37_C0.xyz, _37_C1.xyz, f.xxx), 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Сплошной цвет", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = float4(_35_C0.xyz, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Круги", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _43_R : packoffset(c0);
    float _43_t : packoffset(c0.z);
    float _43_B : packoffset(c0.w);
    float _43_Bi : packoffset(c1);
    float _43_ri : packoffset(c1.y);
    float _43_KC : packoffset(c1.z);
    float _43_P[8] : packoffset(c2);
    float4 _43_C0 : packoffset(c10);
    float4 _43_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float mod(float x, float y)
{
    return x - y * floor(x / y);
}

float2 mod(float2 x, float2 y)
{
    return x - y * floor(x / y);
}

float3 mod(float3 x, float3 y)
{
    return x - y * floor(x / y);
}

float4 mod(float4 x, float4 y)
{
    return x - y * floor(x / y);
}

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _43_R.x, (1.0f - u.y) * _43_R.y);
}

float4 ovr(float4 d, float4 s)
{
    float a = s.w + (d.w * (1.0f - s.w));
    float3 _77;
    if (a > 0.0f)
    {
        _77 = ((s.xyz * s.w) + ((d.xyz * d.w) * (1.0f - s.w))) / a.xxx;
    }
    else
    {
        _77 = 0.0f.xxx;
    }
    return float4(_77, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _43_R;
    float asp = _43_R.x / _43_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float T_1 = _43_t * 1000.0f;
    float sp = _43_P[0];
    float lw = _43_P[1];
    float2 param_1 = u;
    float dq = length(e_cx(param_1) - (_43_R * 0.5f));
    float Rr = length(_43_R) * 0.5f;
    float off = mod(T_1 / 20.0f, sp);
    float a = 0.0f;
    float k0 = floor((dq - off) / sp);
    for (int j = -1; j <= 2; j++)
    {
        float rr = off + ((k0 + float(j)) * sp);
        if ((rr < (off - 0.001000000047497451305389404296875f)) || (rr >= Rr))
        {
            continue;
        }
        rr = max(0.100000001490116119384765625f, rr);
        a = max(a, clamp(((lw * 0.5f) - abs(dq - rr)) + 0.5f, 0.0f, 1.0f));
    }
    float4 _235;
    if (_43_P[2] > 0.5f)
    {
        _235 = 0.0f.xxxx;
    }
    else
    {
        _235 = float4(_43_C1.xyz, 1.0f);
    }
    float4 bg = _235;
    float4 param_2 = bg;
    float4 param_3 = float4(_43_C0.xyz, a);
    o = ovr(param_2, param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Точки", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _43_R : packoffset(c0);
    float _43_t : packoffset(c0.z);
    float _43_B : packoffset(c0.w);
    float _43_Bi : packoffset(c1);
    float _43_ri : packoffset(c1.y);
    float _43_KC : packoffset(c1.z);
    float _43_P[8] : packoffset(c2);
    float4 _43_C0 : packoffset(c10);
    float4 _43_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _43_R.x, (1.0f - u.y) * _43_R.y);
}

float4 ovr(float4 d, float4 s)
{
    float a = s.w + (d.w * (1.0f - s.w));
    float3 _77;
    if (a > 0.0f)
    {
        _77 = ((s.xyz * s.w) + ((d.xyz * d.w) * (1.0f - s.w))) / a.xxx;
    }
    else
    {
        _77 = 0.0f.xxx;
    }
    return float4(_77, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _43_R;
    float asp = _43_R.x / _43_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float T_1 = _43_t * 1000.0f;
    float sp = _43_P[0];
    float2 param_1 = u;
    float2 q = e_cx(param_1);
    float2 c2 = (floor(q / sp.xx) * sp) + (sp * 0.5f).xx;
    float a = 0.0f;
    for (int j = -1; j <= 1; j++)
    {
        for (int i = -1; i <= 1; i++)
        {
            float2 cc = c2 + (float2(float(i), float(j)) * sp);
            bool _201 = cc.x >= _43_R.x;
            bool _210;
            if (!_201)
            {
                _210 = cc.y >= _43_R.y;
            }
            else
            {
                _210 = _201;
            }
            bool _217;
            if (!_210)
            {
                _217 = cc.x < 0.0f;
            }
            else
            {
                _217 = _210;
            }
            bool _224;
            if (!_217)
            {
                _224 = cc.y < 0.0f;
            }
            else
            {
                _224 = _217;
            }
            if (_224)
            {
                continue;
            }
            float r_1 = max(0.100000001490116119384765625f, _43_P[1] * (0.550000011920928955078125f + (0.449999988079071044921875f * sin((T_1 / 400.0f) + ((cc.x + cc.y) / 120.0f)))));
            a = max(a, clamp((r_1 - length(q - cc)) + 0.5f, 0.0f, 1.0f));
        }
    }
    float4 _269;
    if (_43_P[2] > 0.5f)
    {
        _269 = 0.0f.xxxx;
    }
    else
    {
        _269 = float4(_43_C1.xyz, 1.0f);
    }
    float4 bg = _269;
    float4 param_2 = bg;
    float4 param_3 = float4(_43_C0.xyz, a);
    o = ovr(param_2, param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Волны", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _43_R : packoffset(c0);
    float _43_t : packoffset(c0.z);
    float _43_B : packoffset(c0.w);
    float _43_Bi : packoffset(c1);
    float _43_ri : packoffset(c1.y);
    float _43_KC : packoffset(c1.z);
    float _43_P[8] : packoffset(c2);
    float4 _43_C0 : packoffset(c10);
    float4 _43_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _43_R.x, (1.0f - u.y) * _43_R.y);
}

float4 ovr(float4 d, float4 s)
{
    float a = s.w + (d.w * (1.0f - s.w));
    float3 _77;
    if (a > 0.0f)
    {
        _77 = ((s.xyz * s.w) + ((d.xyz * d.w) * (1.0f - s.w))) / a.xxx;
    }
    else
    {
        _77 = 0.0f.xxx;
    }
    return float4(_77, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _43_R;
    float asp = _43_R.x / _43_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float T_1 = _43_t * 1000.0f;
    float2 param_1 = u;
    float2 q = e_cx(param_1);
    float n = _43_P[0];
    float a = 0.0f;
    for (int i = 0; i < 60; i++)
    {
        if (float(i) >= n)
        {
            break;
        }
        float fi = float(i);
        float y0 = (_43_R.y * (fi + 0.5f)) / n;
        for (int sg = -1; sg <= 1; sg++)
        {
            float x0 = (floor(q.x / 8.0f) + float(sg)) * 8.0f;
            bool _205 = x0 < 0.0f;
            bool _213;
            if (!_205)
            {
                _213 = x0 >= _43_R.x;
            }
            else
            {
                _213 = _205;
            }
            if (_213)
            {
                continue;
            }
            float x1 = min(x0 + 8.0f, _43_R.x);
            float ya = y0 + (sin((((((x0 / _43_R.x) * 3.1415927410125732421875f) * 2.0f) * _43_P[2]) + (T_1 / 500.0f)) + (fi * 0.60000002384185791015625f)) * _43_P[1]);
            float yb = y0 + (sin((((((x1 / _43_R.x) * 3.1415927410125732421875f) * 2.0f) * _43_P[2]) + (T_1 / 500.0f)) + (fi * 0.60000002384185791015625f)) * _43_P[1]);
            float2 A = float2(x0, ya);
            float2 Bq = float2(x1, yb);
            float2 pa = q - A;
            float2 ba = Bq - A;
            float h = clamp(dot(pa, ba) / max(dot(ba, ba), 9.9999999747524270787835121154785e-07f), 0.0f, 1.0f);
            float dd = length(pa - (ba * h));
            a = max(a, clamp(((_43_P[3] * 0.5f) - dd) + 0.5f, 0.0f, 1.0f));
        }
    }
    float4 _325;
    if (_43_P[4] > 0.5f)
    {
        _325 = 0.0f.xxxx;
    }
    else
    {
        _325 = float4(_43_C1.xyz, 1.0f);
    }
    float4 bg = _325;
    float4 param_2 = bg;
    float4 param_3 = float4(_43_C0.xyz, a);
    o = ovr(param_2, param_3);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:Пусто", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    o = 0.0f.xxxx;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"g:_marker", "gen", R"FX(cbuffer UB : register(b0)
{
    float2 _43_R : packoffset(c0);
    float _43_t : packoffset(c0.z);
    float _43_B : packoffset(c0.w);
    float _43_Bi : packoffset(c1);
    float _43_ri : packoffset(c1.y);
    float _43_KC : packoffset(c1.z);
    float _43_P[8] : packoffset(c2);
    float4 _43_C0 : packoffset(c10);
    float4 _43_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float2 e_cx(float2 u)
{
    return float2(u.x * _43_R.x, (1.0f - u.y) * _43_R.y);
}

float cov(float x, float a, float b)
{
    return clamp(min(x + 1.0f, b) - max(x, a), 0.0f, 1.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _43_R;
    float asp = _43_R.x / _43_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float T_1 = _43_t * 1000.0f;
    float2 param_1 = u;
    float2 Q = floor(e_cx(param_1));
    float x0 = (frac(T_1 / 2000.0f) * _43_R.x) - 4.0f;
    float param_2 = Q.x;
    float param_3 = x0;
    float param_4 = x0 + 8.0f;
    float param_5 = Q.y;
    float param_6 = _43_R.y - 14.0f;
    float param_7 = _43_R.y - 4.0f;
    o = float4(_43_C0.xyz, cov(param_2, param_3, param_4) * cov(param_5, param_6, param_7));
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_laserscan", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _106_R : packoffset(c0);
    float _106_t : packoffset(c0.z);
    float _106_B : packoffset(c0.w);
    float _106_Bi : packoffset(c1);
    float _106_ri : packoffset(c1.y);
    float _106_KC : packoffset(c1.z);
    float _106_P[8] : packoffset(c2);
    float4 _106_C0 : packoffset(c10);
    float4 _106_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _65 = p.x < 0.0f;
    bool _73;
    if (!_65)
    {
        _73 = p.y < 0.0f;
    }
    else
    {
        _73 = _65;
    }
    bool _81;
    if (!_73)
    {
        _81 = p.x > 1.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _88;
    if (!_81)
    {
        _88 = p.y > 1.0f;
    }
    else
    {
        _88 = _81;
    }
    if (_88)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _106_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _181;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _181 = lum(param_5) * s.w;
        }
        else
        {
            _181 = s.w;
        }
        v = _181;
    }
    float k = max(_106_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _106_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _106_R;
    float asp = _106_R.x / _106_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(asp, 1.0f);
    float an = _106_P[0] * 0.01744999922811985015869140625f;
    float2 dr = float2(cos(an), sin(an));
    float pp = dot((u - 0.5f.xx) * AS, dr);
    float span = (0.5f * ((abs(dr.x) * asp) + abs(dr.y))) + 0.02999999932944774627685546875f;
    float cyc = ((_106_t * _106_P[1]) / 100.0f) * 0.2199999988079071044921875f;
    float x = (((frac(cyc) * 2.0f) - 1.0f) * span) * 1.10000002384185791015625f;
    float beh = x - pp;
    if (beh < 0.0f)
    {
        beh += (span * 2.2000000476837158203125f);
    }
    float bw = max(_106_P[3], 0.5f) / _106_R.y;
    float beam = exp(((-beh) * beh) / (bw * bw)) + (exp(((-beh) * beh) / ((bw * bw) * 36.0f)) * 0.25f);
    float2 param_1 = u;
    float param_2 = _106_P[4];
    float param_3 = _106_P[5] / 100.0f;
    float param_4 = 1.5f;
    float em = MKD(param_1, param_2, param_3, param_4);
    float dec = ((_106_P[2] / 100.0f) * 1.60000002384185791015625f) + 0.0199999995529651641845703125f;
    float trail = exp((-beh) / (dec * 0.3499999940395355224609375f)) * (1.0f - smoothstep(span * 1.60000002384185791015625f, span * 2.2000000476837158203125f, beh));
    float fl = 0.85000002384185791015625f + (0.1500000059604644775390625f * sin((_106_t * 60.0f) + (pp * 300.0f)));
    float3 col = (((_106_C0.xyz * beam) * (0.449999988079071044921875f + (4.0f * em))) * fl) + ((lerp(_106_C0.xyz, 1.0f.xxx, 0.300000011920928955078125f.xxx) * em) * ((trail * 2.2000000476837158203125f) + (beam * 2.0f)));
    float al = clamp((beam * (0.3499999940395355224609375f + em)) + ((em * trail) * 1.5f), 0.0f, 1.0f);
    float4 param_5 = c;
    float3 param_6 = col;
    float param_7 = al;
    float param_8 = _106_P[6];
    float4 _552 = nmix(param_5, param_6, param_7, param_8);
    o = _552;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_edgepulse", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _106_R : packoffset(c0);
    float _106_t : packoffset(c0.z);
    float _106_B : packoffset(c0.w);
    float _106_Bi : packoffset(c1);
    float _106_ri : packoffset(c1.y);
    float _106_KC : packoffset(c1.z);
    float _106_P[8] : packoffset(c2);
    float4 _106_C0 : packoffset(c10);
    float4 _106_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _65 = p.x < 0.0f;
    bool _73;
    if (!_65)
    {
        _73 = p.y < 0.0f;
    }
    else
    {
        _73 = _65;
    }
    bool _81;
    if (!_73)
    {
        _81 = p.x > 1.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _88;
    if (!_81)
    {
        _88 = p.y > 1.0f;
    }
    else
    {
        _88 = _81;
    }
    if (_88)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _106_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _181;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _181 = lum(param_5) * s.w;
        }
        else
        {
            _181 = s.w;
        }
        v = _181;
    }
    float k = max(_106_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float SDF(float2 p, float m, float th, float rp)
{
    float2 q = 1.0f.xx / _106_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float ins = step(0.5f, MK(param, param_1, param_2));
    float best = rp;
    for (int i = 0; i < 20; i++)
    {
        float a = float(i) * 0.31415998935699462890625f;
        float2 dir = float2(cos(a), sin(a)) * q;
        float lo = 0.0f;
        float hi = -1.0f;
        for (int k = 1; k <= 7; k++)
        {
            float rr = (rp * float(k)) / 7.0f;
            if (rr >= best)
            {
                break;
            }
            float2 param_3 = p + (dir * rr);
            float param_4 = m;
            float param_5 = th;
            if (step(0.5f, MK(param_3, param_4, param_5)) != ins)
            {
                hi = rr;
                break;
            }
            lo = rr;
        }
        if (hi > 0.0f)
        {
            for (int b = 0; b < 4; b++)
            {
                float mi = (lo + hi) * 0.5f;
                float2 param_6 = p + (dir * mi);
                float param_7 = m;
                float param_8 = th;
                if (step(0.5f, MK(param_6, param_7, param_8)) != ins)
                {
                    hi = mi;
                }
                else
                {
                    lo = mi;
                }
            }
            best = min(best, hi);
        }
    }
    float _397;
    if (ins > 0.5f)
    {
        _397 = best;
    }
    else
    {
        _397 = -best;
    }
    return _397;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _106_R;
    float asp = _106_R.x / _106_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 param_1 = u;
    float param_2 = _106_P[4];
    float param_3 = _106_P[5] / 100.0f;
    float param_4 = _106_P[2];
    float sd = SDF(param_1, param_2, param_3, param_4);
    float dd = max(-sd, 0.0f);
    float ph = (dd / _106_P[0]) - (((_106_t * _106_P[1]) / 100.0f) * 1.39999997615814208984375f);
    float fx2 = frac(ph);
    float dp = min(fx2, 1.0f - fx2) * _106_P[0];
    float ring = (exp(((-dp) * dp) / (_106_P[3] * _106_P[3])) * smoothstep(_106_P[2], _106_P[2] * 0.20000000298023223876953125f, dd)) * step(0.5f, dd);
    float core = exp(((-sd) * sd) / ((_106_P[3] * _106_P[3]) * 0.60000002384185791015625f));
    float hu = 0.5f + (0.5f * sin((dd * 0.02999999932944774627685546875f) - (_106_t * 1.5f)));
    float3 col = lerp(_106_C0.xyz, 1.0f.xxx, (0.25f * hu).xxx) * ((ring * 1.39999997615814208984375f) + (core * 1.60000002384185791015625f));
    float4 param_5 = c;
    float3 param_6 = col;
    float param_7 = clamp(ring + core, 0.0f, 1.0f);
    float param_8 = _106_P[6];
    float4 _564 = nmix(param_5, param_6, param_7, param_8);
    o = _564;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_electric", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _209_R : packoffset(c0);
    float _209_t : packoffset(c0.z);
    float _209_B : packoffset(c0.w);
    float _209_Bi : packoffset(c1);
    float _209_ri : packoffset(c1.y);
    float _209_KC : packoffset(c1.z);
    float _209_P[8] : packoffset(c2);
    float4 _209_C0 : packoffset(c10);
    float4 _209_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _170 = p.x < 0.0f;
    bool _177;
    if (!_170)
    {
        _177 = p.y < 0.0f;
    }
    else
    {
        _177 = _170;
    }
    bool _184;
    if (!_177)
    {
        _184 = p.x > 1.0f;
    }
    else
    {
        _184 = _177;
    }
    bool _191;
    if (!_184)
    {
        _191 = p.y > 1.0f;
    }
    else
    {
        _191 = _184;
    }
    if (_191)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _209_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _281;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _281 = lum(param_5) * s.w;
        }
        else
        {
            _281 = s.w;
        }
        v = _281;
    }
    float k = max(_209_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _209_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _209_R;
    float asp = _209_R.x / _209_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(asp, 1.0f);
    float tt = floor(_209_t * (4.0f + ((_209_P[2] / 100.0f) * 18.0f)));
    float2 q = u * AS;
    float2 param_1 = (q * 9.0f) + (tt * 3.1700000762939453125f).xx;
    float _478 = fbm(param_1);
    float2 param_2 = ((q * 9.0f) + float2(5.19999980926513671875f, 1.2999999523162841796875f)) + (tt * 1.71000003814697265625f).xx;
    float _491 = fbm(param_2);
    float2 off = (((float2(_478, _491) - 0.5f.xx) * _209_P[1]) / 100.0f.xx) * 0.0199999995529651641845703125f;
    float2 param_3 = u + off;
    float param_4 = _209_P[4];
    float param_5 = _209_P[5] / 100.0f;
    float e1 = MK(param_3, param_4, param_5);
    float2 param_6 = u + (off * 1.7000000476837158203125f);
    float param_7 = _209_P[4];
    float param_8 = _209_P[5] / 100.0f;
    float param_9 = _209_P[0] * 2.0f;
    float e2 = MKD(param_6, param_7, param_8, param_9);
    float2 param_10 = (q * 6.0f) + float2(tt * 0.730000019073486328125f, (-tt) * 0.4099999964237213134765625f);
    float arc = smoothstep(0.5f, 0.660000026226043701171875f, nz(param_10));
    float2 param_11 = float2(tt, 7.0f);
    float fl = 0.60000002384185791015625f + (0.4000000059604644775390625f * h1(param_11));
    float2 param_12 = u;
    float param_13 = _209_P[4];
    float param_14 = _209_P[5] / 100.0f;
    float param_15 = _209_P[0] * 9.0f;
    float nb = MKD(param_12, param_13, param_14, param_15);
    float2 param_16 = (q * 14.0f) + float2(tt * 1.89999997615814208984375f, tt * 0.699999988079071044921875f);
    float _587 = fbm(param_16);
    float fil = _587;
    float2 param_17 = (q * 3.0f) + (tt * 0.37000000476837158203125f).xx;
    float bolt = (((exp((-abs(fil - 0.5f)) * 60.0f) * nb) * (1.0f - (e2 * 0.800000011920928955078125f))) * smoothstep(0.449999988079071044921875f, 0.60000002384185791015625f, nz(param_17))) * 1.5f;
    float2 param_18 = floor((u * _209_R) / 3.0f.xx) + tt.xx;
    float spark = step(0.987999975681304931640625f, h1(param_18)) * e2;
    float3 col = ((((((((1.0f.xxx * pow(e1, 3.0f)) * arc) * 1.39999997615814208984375f) + ((_209_C0.xyz * e2) * (0.20000000298023223876953125f + (1.5f * arc)))) + ((lerp(_209_C0.xyz, 1.0f.xxx, 0.5f.xxx) * bolt) * 1.7999999523162841796875f)) + ((1.0f.xxx * spark) * 2.0f)) * fl) * _209_P[3]) / 100.0f.xxx;
    float4 param_19 = c;
    float3 param_20 = col;
    float param_21 = clamp(((e2 * (0.1500000059604644775390625f + (0.85000002384185791015625f * arc))) + bolt) + spark, 0.0f, 1.0f);
    float param_22 = _209_P[6];
    float4 _697 = nmix(param_19, param_20, param_21, param_22);
    o = _697;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_embers", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(asp, 1.0f);
    float3 acc = 0.0f.xxx;
    float v = max((_114_P[2] / 100.0f) * 1.60000002384185791015625f, 0.00999999977648258209228515625f);
    for (int L = 0; L < 3; L++)
    {
        float fl = float(L);
        float sc = _114_P[0] * (0.75f + (fl * 0.5f));
        float ht = ((_114_P[3] / 100.0f) * 0.699999988079071044921875f) * (1.0f - (fl * 0.1500000059604644775390625f));
        float2 q = (u * AS) * sc;
        q.y -= (_114_t * v);
        float2 id0 = floor(q);
        float Tp = (ht * sc) / v;
        for (int j = -1; j <= 1; j++)
        {
            for (int i = -1; i <= 1; i++)
            {
                float2 cid = id0 + float2(float(i), float(j));
                float2 param_1 = cid + (fl * 13.1000003814697265625f).xx;
                float h = h1(param_1);
                float2 param_2 = (cid * 1.37000000476837158203125f) + (fl * 2.2999999523162841796875f).xx;
                float h2 = h1(param_2);
                float2 param_3 = (cid + 7.69999980926513671875f.xx) + fl.xx;
                float h3 = h1(param_3);
                float2 pq = (cid + 0.1500000059604644775390625f.xx) + (float2(h2, h3) * 0.699999988079071044921875f);
                float2 pos = (float2(pq.x, pq.y + (_114_t * v)) / sc.xx) / AS;
                float life = frac((_114_t / Tp) + h);
                float2 born = pos - float2(0.0f, life * ht);
                float2 param_4 = born;
                float param_5 = _114_P[4];
                float param_6 = _114_P[5] / 100.0f;
                float em = MK(param_4, param_5, param_6);
                if (em < 0.0500000007450580596923828125f)
                {
                    continue;
                }
                pos.x += ((sin((life * 5.0f) + (h * 30.0f)) * 0.01200000010430812835693359375f) * life);
                float2 dv = (u - pos) * _114_R;
                float dl = length(dv);
                float s = (_114_P[1] * (1.14999997615814208984375f - (life * 0.699999988079071044921875f))) * (0.60000002384185791015625f + (0.800000011920928955078125f * h2));
                float g = (exp(((-dl) * dl) / (s * s)) * 2.0f) + (exp((-dl) / (s * 2.5f)) * 0.180000007152557373046875f);
                float fade = (smoothstep(0.0f, 0.0599999986588954925537109375f, life) * (1.0f - life)) * (1.0f - life);
                acc += ((((lerp(_114_C0.xyz, _114_C1.xyz, smoothstep(0.100000001490116119384765625f, 0.800000011920928955078125f, life).xxx) * g) * fade) * em) * (0.699999988079071044921875f + (0.60000002384185791015625f * h3)));
            }
        }
    }
    float3 param_7 = acc;
    float4 param_8 = c;
    float3 param_9 = acc;
    float param_10 = min(1.0f, lum(param_7));
    float param_11 = _114_P[6];
    float4 _606 = nmix(param_8, param_9, param_10, param_11);
    o = _606;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_crystal", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _121_R : packoffset(c0);
    float _121_t : packoffset(c0.z);
    float _121_B : packoffset(c0.w);
    float _121_Bi : packoffset(c1);
    float _121_ri : packoffset(c1.y);
    float _121_KC : packoffset(c1.z);
    float _121_P[8] : packoffset(c2);
    float4 _121_C0 : packoffset(c10);
    float4 _121_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _80 = p.x < 0.0f;
    bool _88;
    if (!_80)
    {
        _88 = p.y < 0.0f;
    }
    else
    {
        _88 = _80;
    }
    bool _96;
    if (!_88)
    {
        _96 = p.x > 1.0f;
    }
    else
    {
        _96 = _88;
    }
    bool _103;
    if (!_96)
    {
        _103 = p.y > 1.0f;
    }
    else
    {
        _103 = _96;
    }
    if (_103)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _121_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _196;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _196 = lum(param_5) * s.w;
        }
        else
        {
            _196 = s.w;
        }
        v = _196;
    }
    float k = max(_121_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _121_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _121_R;
    float asp = _121_R.x / _121_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 g = (u * _121_R) / _121_P[0].xx;
    float2 gi = floor(g);
    float2 gf = frac(g);
    float d1 = 9.0f;
    float d2 = 9.0f;
    float2 best = 0.0f.xx;
    float2 bc = 0.0f.xx;
    for (int j = -1; j <= 1; j++)
    {
        for (int i = -1; i <= 1; i++)
        {
            float2 cc = gi + float2(float(i), float(j));
            float2 param_1 = cc;
            float2 param_2 = cc + 5.30000019073486328125f.xx;
            float2 pt = (float2(h1(param_1), h1(param_2)) * 0.800000011920928955078125f) + 0.100000001490116119384765625f.xx;
            float dl = length((float2(float(i), float(j)) + pt) - gf);
            if (dl < d1)
            {
                d2 = d1;
                d1 = dl;
                best = cc;
                bc = pt;
            }
            else
            {
                if (dl < d2)
                {
                    d2 = dl;
                }
            }
        }
    }
    float2 cuv = ((best + bc) * _121_P[0]) / _121_R;
    float2 param_3 = cuv;
    float param_4 = _121_P[4];
    float param_5 = _121_P[5] / 100.0f;
    float param_6 = _121_P[0] * 0.699999988079071044921875f;
    float act = MKD(param_3, param_4, param_5, param_6);
    float2 param_7 = best;
    float2 param_8 = best + 3.099999904632568359375f.xx;
    float3 nrm = normalize(float3((h1(param_7) - 0.5f) * 1.7000000476837158203125f, (h1(param_8) - 0.5f) * 1.7000000476837158203125f, 1.0f));
    float la = ((_121_t * _121_P[2]) / 100.0f) * 1.5f;
    float3 Ld = normalize(float3(cos(la), sin(la), 1.10000002384185791015625f));
    float df = max(dot(nrm, Ld), 0.0f);
    float spc = (pow(max(dot(reflect(-Ld, nrm), float3(0.0f, 0.0f, 1.0f)), 0.0f), 28.0f) * _121_P[1]) / 100.0f;
    float edg = 1.0f - smoothstep(0.0f, 0.070000000298023223876953125f, d2 - d1);
    float2 param_9 = cuv;
    float3 base = tx(param_9).xyz;
    float3 col = ((base * (0.4000000059604644775390625f + (0.85000002384185791015625f * df))) + (spc.xxx * 1.2000000476837158203125f)) + ((((_121_C0.xyz * edg) * _121_P[3]) / 100.0f.xxx) * (0.5f + df));
    float4 param_10 = c;
    float3 param_11 = col;
    float param_12 = act;
    float param_13 = _121_P[6];
    float4 _590 = nmix(param_10, param_11, param_12, param_13);
    o = _590;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_ink", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _209_R : packoffset(c0);
    float _209_t : packoffset(c0.z);
    float _209_B : packoffset(c0.w);
    float _209_Bi : packoffset(c1);
    float _209_ri : packoffset(c1.y);
    float _209_KC : packoffset(c1.z);
    float _209_P[8] : packoffset(c2);
    float4 _209_C0 : packoffset(c10);
    float4 _209_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float nz(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float2 param_1 = i + float2(1.0f, 0.0f);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float2 param_3 = i + 1.0f.xx;
    return lerp(lerp(h1(param), h1(param_1), f.x), lerp(h1(param_2), h1(param_3), f.x), f.y);
}

float fbm(inout float2 p)
{
    float v = 0.0f;
    float a = 0.5f;
    for (int i = 0; i < 5; i++)
    {
        float2 param = p;
        v += (a * nz(param));
        p = (p * 2.0299999713897705078125f) + float2(1.7000000476837158203125f, 9.19999980926513671875f);
        a *= 0.5f;
    }
    return v;
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _170 = p.x < 0.0f;
    bool _177;
    if (!_170)
    {
        _177 = p.y < 0.0f;
    }
    else
    {
        _177 = _170;
    }
    bool _184;
    if (!_177)
    {
        _184 = p.x > 1.0f;
    }
    else
    {
        _184 = _177;
    }
    bool _191;
    if (!_184)
    {
        _191 = p.y > 1.0f;
    }
    else
    {
        _191 = _184;
    }
    if (_191)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _209_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _281;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _281 = lum(param_5) * s.w;
        }
        else
        {
            _281 = s.w;
        }
        v = _281;
    }
    float k = max(_209_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _209_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _209_R;
    float asp = _209_R.x / _209_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(asp, 1.0f);
    float s = 0.0f;
    float tt = ((_209_t * _209_P[1]) / 100.0f) * 0.3499999940395355224609375f;
    float rr = _209_P[0] / _209_R.y;
    float2 param_1 = (u * _209_R) + (frac(_209_t * 3.7000000476837158203125f) * 91.0f).xx;
    float jt0 = h1(param_1);
    for (int k = 0; k < 8; k++)
    {
        float fk = (float(k) + jt0) / 8.0f;
        float2 param_2 = ((u * AS) * _209_P[3]) + float2(tt, float(k) * 0.699999988079071044921875f);
        float _514 = fbm(param_2);
        float2 param_3 = ((u * AS) * _209_P[3]) + float2(3.099999904632568359375f, (-tt) + (float(k) * 0.4000000059604644775390625f));
        float _532 = fbm(param_3);
        float2 w = float2(_514, _532) - 0.5f.xx;
        float2 q = (u - float2(0.0f, (fk * rr) * 2.2000000476837158203125f)) + ((((w * fk) * rr) * 5.0f) / AS);
        float2 param_4 = q;
        float param_5 = _209_P[4];
        float param_6 = _209_P[5] / 100.0f;
        float param_7 = 2.0f + ((fk * _209_P[0]) * 0.3499999940395355224609375f);
        s += (MKD(param_4, param_5, param_6, param_7) * (1.0f - (fk * 0.75f)));
    }
    float2 param_8 = (((u * AS) * _209_P[3]) * 1.7000000476837158203125f) + float2(tt * 0.60000002384185791015625f, (-tt) * 1.60000002384185791015625f);
    float _600 = fbm(param_8);
    float sm2 = _600;
    float dn = clamp((((s / 4.0f) * _209_P[2]) / 100.0f) * (0.449999988079071044921875f + (0.89999997615814208984375f * sm2)), 0.0f, 1.0f);
    float2 param_9 = ((u * AS) * 3.0f) + float2(0.0f, (-tt) * 2.0f);
    float _628 = fbm(param_9);
    float m2 = _628;
    float3 col = (lerp(_209_C0.xyz, _209_C1.xyz, m2.xxx) * dn) * 1.25f;
    float4 param_10 = c;
    float3 param_11 = col;
    float param_12 = dn;
    float param_13 = _209_P[6];
    float4 _654 = nmix(param_10, param_11, param_12, param_13);
    o = _654;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_chroma", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _106_R : packoffset(c0);
    float _106_t : packoffset(c0.z);
    float _106_B : packoffset(c0.w);
    float _106_Bi : packoffset(c1);
    float _106_ri : packoffset(c1.y);
    float _106_KC : packoffset(c1.z);
    float _106_P[8] : packoffset(c2);
    float4 _106_C0 : packoffset(c10);
    float4 _106_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _65 = p.x < 0.0f;
    bool _73;
    if (!_65)
    {
        _73 = p.y < 0.0f;
    }
    else
    {
        _73 = _65;
    }
    bool _81;
    if (!_73)
    {
        _81 = p.x > 1.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _88;
    if (!_81)
    {
        _88 = p.y > 1.0f;
    }
    else
    {
        _88 = _81;
    }
    if (_88)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _106_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _181;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _181 = lum(param_5) * s.w;
        }
        else
        {
            _181 = s.w;
        }
        v = _181;
    }
    float k = max(_106_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _106_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _106_R;
    float asp = _106_R.x / _106_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float an = ((_106_t * _106_P[1]) / 100.0f) * 1.5f;
    float2 dv = (float2(cos(an), sin(an)) * _106_P[0]) / _106_R;
    float2 param_1 = u + dv;
    float param_2 = _106_P[4];
    float param_3 = _106_P[5] / 100.0f;
    float param_4 = _106_P[2];
    float er = MKD(param_1, param_2, param_3, param_4);
    float2 param_5 = u + (float2(-dv.y, dv.x) * 0.60000002384185791015625f);
    float param_6 = _106_P[4];
    float param_7 = _106_P[5] / 100.0f;
    float param_8 = _106_P[2];
    float eg = MKD(param_5, param_6, param_7, param_8);
    float2 param_9 = u - dv;
    float param_10 = _106_P[4];
    float param_11 = _106_P[5] / 100.0f;
    float param_12 = _106_P[2];
    float eb = MKD(param_9, param_10, param_11, param_12);
    float3 col = (float3(er, eg, eb) * _106_P[3]) / 100.0f.xxx;
    float4 param_13 = c;
    float3 param_14 = col;
    float param_15 = max(er, max(eg, eb));
    float param_16 = _106_P[6];
    float4 _452 = nmix(param_13, param_14, param_15, param_16);
    o = _452;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_dots", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _99_R : packoffset(c0);
    float _99_t : packoffset(c0.z);
    float _99_B : packoffset(c0.w);
    float _99_Bi : packoffset(c1);
    float _99_ri : packoffset(c1.y);
    float _99_KC : packoffset(c1.z);
    float _99_P[8] : packoffset(c2);
    float4 _99_C0 : packoffset(c10);
    float4 _99_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _58 = p.x < 0.0f;
    bool _66;
    if (!_58)
    {
        _66 = p.y < 0.0f;
    }
    else
    {
        _66 = _58;
    }
    bool _74;
    if (!_66)
    {
        _74 = p.x > 1.0f;
    }
    else
    {
        _74 = _66;
    }
    bool _81;
    if (!_74)
    {
        _81 = p.y > 1.0f;
    }
    else
    {
        _81 = _74;
    }
    if (_81)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _99_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _174;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _174 = lum(param_5) * s.w;
        }
        else
        {
            _174 = s.w;
        }
        v = _174;
    }
    float k = max(_99_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _99_R;
    float asp = _99_R.x / _99_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(asp, 1.0f);
    float2 g = (u * _99_R) / _99_P[0].xx;
    float2 gi = floor(g);
    float2 gf = frac(g) - 0.5f.xx;
    float2 cuv = ((gi + 0.5f.xx) * _99_P[0]) / _99_R;
    float2 param_1 = cuv;
    float param_2 = _99_P[4];
    float param_3 = _99_P[5] / 100.0f;
    float em = MK(param_1, param_2, param_3);
    float wv = 0.5f + (0.5f * sin((((_99_t * _99_P[2]) / 100.0f) * 3.0f) - (length((cuv - 0.5f.xx) * AS) * 14.0f)));
    float rad = (((0.5f * _99_P[1]) / 100.0f) * em) * (0.5f + (0.5f * wv));
    float dl = length(gf);
    float ins = smoothstep(rad, rad - 0.0599999986588954925537109375f, dl);
    float zz = sqrt(max(0.0f, 1.0f - ((dl * dl) / max(rad * rad, 9.9999997473787516355514526367188e-05f))));
    float3 nrm = normalize(float3(gf / max(rad, 0.001000000047497451305389404296875f).xx, zz + 0.001000000047497451305389404296875f));
    float3 Ld = float3(-0.447213590145111083984375f, 0.536656320095062255859375f, 0.715541779994964599609375f);
    float sh = 0.300000011920928955078125f + (0.75f * max(dot(nrm, Ld), 0.0f));
    float spc = pow(max(dot(reflect(-Ld, nrm), float3(0.0f, 0.0f, 1.0f)), 0.0f), 30.0f);
    float2 param_4 = cuv;
    float3 col = (tx(param_4).xyz * lerp(1.0f, sh, _99_P[3] / 100.0f)) + (((spc.xxx * 0.800000011920928955078125f) * _99_P[3]) / 100.0f.xxx);
    float4 param_5 = c;
    float3 param_6 = col;
    float param_7 = ins;
    float param_8 = _99_P[6];
    float4 _459 = nmix(param_5, param_6, param_7, param_8);
    o = _459;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_rays", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _114_R : packoffset(c0);
    float _114_t : packoffset(c0.z);
    float _114_B : packoffset(c0.w);
    float _114_Bi : packoffset(c1);
    float _114_ri : packoffset(c1.y);
    float _114_KC : packoffset(c1.z);
    float _114_P[8] : packoffset(c2);
    float4 _114_C0 : packoffset(c10);
    float4 _114_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _73 = p.x < 0.0f;
    bool _81;
    if (!_73)
    {
        _81 = p.y < 0.0f;
    }
    else
    {
        _81 = _73;
    }
    bool _89;
    if (!_81)
    {
        _89 = p.x > 1.0f;
    }
    else
    {
        _89 = _81;
    }
    bool _96;
    if (!_89)
    {
        _96 = p.y > 1.0f;
    }
    else
    {
        _96 = _89;
    }
    if (_96)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _114_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _189;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _189 = lum(param_5) * s.w;
        }
        else
        {
            _189 = s.w;
        }
        v = _189;
    }
    float k = max(_114_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _114_R;
    float asp = _114_R.x / _114_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 ctr = float2(_114_P[0], _114_P[1]) / 100.0f.xx;
    ctr += (float2(sin(_114_t * 0.37000000476837158203125f), cos(_114_t * 0.2899999916553497314453125f)) * 0.00999999977648258209228515625f);
    float3 acc = 0.0f.xxx;
    float wsum = 0.0f;
    float2 param_1 = (u * _114_R) + frac(_114_t).xx;
    float jt = h1(param_1) * 0.89999997615814208984375f;
    for (int k = 0; k < 40; k++)
    {
        float fk = (float(k) + jt) / 40.0f;
        float2 q = lerp(u, ctr, (((fk * _114_P[2]) / 100.0f) * 0.949999988079071044921875f).xx);
        float w = 1.0f - (fk * 0.699999988079071044921875f);
        float2 param_2 = q;
        float param_3 = _114_P[4];
        float param_4 = _114_P[5] / 100.0f;
        float2 param_5 = q;
        acc += ((tx(param_5).xyz * MK(param_2, param_3, param_4)) * w);
        wsum += w;
    }
    float3 col = ((((acc / wsum.xxx) * _114_C0.xyz) * _114_P[3]) / 100.0f.xxx) * 2.0f;
    float3 param_6 = col;
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = min(1.0f, lum(param_6));
    float param_10 = _114_P[6];
    float4 _439 = nmix(param_7, param_8, param_9, param_10);
    o = _439;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_strobe", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _121_R : packoffset(c0);
    float _121_t : packoffset(c0.z);
    float _121_B : packoffset(c0.w);
    float _121_Bi : packoffset(c1);
    float _121_ri : packoffset(c1.y);
    float _121_KC : packoffset(c1.z);
    float _121_P[8] : packoffset(c2);
    float4 _121_C0 : packoffset(c10);
    float4 _121_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

float MK(float2 p, float m, float th)
{
    bool _80 = p.x < 0.0f;
    bool _88;
    if (!_80)
    {
        _88 = p.y < 0.0f;
    }
    else
    {
        _88 = _80;
    }
    bool _96;
    if (!_88)
    {
        _96 = p.x > 1.0f;
    }
    else
    {
        _96 = _88;
    }
    bool _103;
    if (!_96)
    {
        _103 = p.y > 1.0f;
    }
    else
    {
        _103 = _96;
    }
    if (_103)
    {
        return 0.0f;
    }
    float4 s = T.SampleLevel(_T_sampler, p, 0.0f);
    float v;
    if (m > 1.5f)
    {
        float2 e = 1.5f.xx / _121_R;
        float3 param = s.xyz;
        float l0 = lum(param);
        float3 param_1 = T.SampleLevel(_T_sampler, p + float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_2 = T.SampleLevel(_T_sampler, p - float2(e.x, 0.0f), 0.0f).xyz;
        float3 param_3 = T.SampleLevel(_T_sampler, p + float2(0.0f, e.y), 0.0f).xyz;
        float3 param_4 = T.SampleLevel(_T_sampler, p - float2(0.0f, e.y), 0.0f).xyz;
        float a = ((lum(param_1) + lum(param_2)) + lum(param_3)) + lum(param_4);
        v = clamp(abs(l0 - (a * 0.25f)) * 6.0f, 0.0f, 1.0f) * s.w;
    }
    else
    {
        float _196;
        if (m < 0.5f)
        {
            float3 param_5 = s.xyz;
            _196 = lum(param_5) * s.w;
        }
        else
        {
            _196 = s.w;
        }
        v = _196;
    }
    float k = max(_121_KC, 0.0199999995529651641845703125f);
    v = clamp(((v - 0.5f) * k) + 0.5f, 0.0f, 1.0f);
    return smoothstep(th, th + (0.119999997317790985107421875f / max(k, 1.0f)), v);
}

float MKD(float2 p, float m, float th, float r)
{
    float2 q = r.xx / _121_R;
    float2 param = p;
    float param_1 = m;
    float param_2 = th;
    float v = MK(param, param_1, param_2);
    for (int i = 0; i < 8; i++)
    {
        float a = float(i) * 0.785399973392486572265625f;
        float2 param_3 = p + (float2(cos(a), sin(a)) * q);
        float param_4 = m;
        float param_5 = th;
        v = max(v, MK(param_3, param_4, param_5));
    }
    return v;
}

float4 nmix(float4 c, float3 e, inout float a, float m)
{
    a = clamp(a, 0.0f, 1.0f);
    if (m < 0.5f)
    {
        return float4(c.xyz + e, max(c.w, a));
    }
    if (m < 1.5f)
    {
        return float4(lerp(c.xyz, e, a.xxx), max(c.w, a));
    }
    return float4(e, a);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _121_R;
    float asp = _121_R.x / _121_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 bi = floor((u * _121_R) / _121_P[0].xx);
    float tt = floor(_121_t * (2.0f + ((_121_P[1] / 100.0f) * 14.0f)));
    float2 param_1 = bi + (tt * 1.309999942779541015625f).xx;
    float on = step(1.0f - (_121_P[2] / 100.0f), h1(param_1));
    float2 param_2 = u;
    float param_3 = _121_P[4];
    float param_4 = _121_P[5] / 100.0f;
    float param_5 = _121_P[3];
    float em = MKD(param_2, param_3, param_4, param_5);
    float2 param_6 = (bi * 2.099999904632568359375f) + tt.xx;
    float3 cl = lerp(_121_C0.xyz, _121_C1.xyz, step(0.5f, h1(param_6)).xxx);
    float dec = 1.0f - (frac(_121_t * (2.0f + ((_121_P[1] / 100.0f) * 14.0f))) * 0.60000002384185791015625f);
    float3 col = (((cl * em) * on) * 2.2000000476837158203125f) * dec;
    float4 param_7 = c;
    float3 param_8 = col;
    float param_9 = clamp((em * on) * 1.2999999523162841796875f, 0.0f, 1.0f);
    float param_10 = _121_P[6];
    float4 _476 = nmix(param_7, param_8, param_9, param_10);
    o = _476;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_rutt", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float tl = _49_P[2] * 0.01744999922811985015869140625f;
    float az = ((_49_t * _49_P[3]) * 0.01744999922811985015869140625f) + ((sin(_49_t * 0.310000002384185791015625f) * 0.119999997317790985107421875f) * step(0.00999999977648258209228515625f, abs(_49_P[3])));
    float ca = cos(tl);
    float sa = sin(tl);
    float cz = cos(az);
    float sz = sin(az);
    float DST = 2.2000000476837158203125f;
    float3 ro = float3(0.0f, (-DST) * sa, DST * ca);
    float3 up = float3(0.0f, ca, sa);
    float3 fw = float3(0.0f, sa, -ca);
    float3 rt = float3(1.0f, 0.0f, 0.0f);
    ro = float3((ro.x * cz) - (ro.y * sz), (ro.x * sz) + (ro.y * cz), ro.z);
    up = float3((up.x * cz) - (up.y * sz), (up.x * sz) + (up.y * cz), up.z);
    fw = float3((fw.x * cz) - (fw.y * sz), (fw.x * sz) + (fw.y * cz), fw.z);
    rt = float3(cz, sz, 0.0f);
    float2 sxy = (u - 0.5f.xx) * float2(asp, 1.0f);
    float3 rd = normalize(((fw * DST) + (rt * sxy.x)) + (up * sxy.y));
    float SM = 0.800000011920928955078125f / _49_P[0];
    float Hm = (_49_P[1] / 100.0f) * 0.2199999988079071044921875f;
    float BK = _49_P[6];
    float3 _258;
    if (BK < 0.5f)
    {
        _258 = c.xyz;
    }
    else
    {
        _258 = 0.0f.xxx;
    }
    float3 bgc = _258;
    float _269;
    if (BK < 0.5f)
    {
        _269 = c.w;
    }
    else
    {
        _269 = (BK < 1.5f) ? 0.0f : 1.0f;
    }
    float bga = _269;
    o = float4(bgc, bga);
    if (rd.z < (-0.001000000047497451305389404296875f))
    {
        float tA = (Hm - ro.z) / rd.z;
        float tB = (0.0f - ro.z) / rd.z;
        float pt = tA;
        float hit = -1.0f;
        float2 hu = 0.0f.xx;
        float _372;
        for (int i = 0; i <= 100; i++)
        {
            float tt = lerp(tA, tB, float(i) / 100.0f);
            float3 p = ro + (rd * tt);
            float2 q = float2((p.x / asp) + 0.5f, p.y + 0.5f);
            bool _350 = q.x < 0.0f;
            bool _357;
            if (!_350)
            {
                _357 = q.y < 0.0f;
            }
            else
            {
                _357 = _350;
            }
            bool _364;
            if (!_357)
            {
                _364 = q.x > 1.0f;
            }
            else
            {
                _364 = _357;
            }
            bool _371;
            if (!_364)
            {
                _371 = q.y > 1.0f;
            }
            else
            {
                _371 = _364;
            }
            if (_371)
            {
                _372 = -1.0f;
            }
            else
            {
                float2 param_1 = q + SM.xx;
                float2 param_2 = q - SM.xx;
                float2 param_3 = q + float2(SM, -SM);
                float2 param_4 = q + float2(-SM, SM);
                float3 param_5 = ((tx(param_1).xyz + tx(param_2).xyz) + tx(param_3).xyz) + tx(param_4).xyz;
                _372 = (lum(param_5) * 0.25f) * Hm;
            }
            float hh = _372;
            if (p.z <= hh)
            {
                hit = tt;
                break;
            }
            pt = tt;
        }
        if (hit > 0.0f)
        {
            float a0 = pt;
            float a1 = hit;
            for (int b = 0; b < 6; b++)
            {
                float m = (a0 + a1) * 0.5f;
                float3 p_1 = ro + (rd * m);
                float2 q_1 = float2((p_1.x / asp) + 0.5f, p_1.y + 0.5f);
                float2 param_6 = q_1 + SM.xx;
                float2 param_7 = q_1 - SM.xx;
                float2 param_8 = q_1 + float2(SM, -SM);
                float2 param_9 = q_1 + float2(-SM, SM);
                float3 param_10 = ((tx(param_6).xyz + tx(param_7).xyz) + tx(param_8).xyz) + tx(param_9).xyz;
                if (p_1.z <= ((lum(param_10) * 0.25f) * Hm))
                {
                    a1 = m;
                }
                else
                {
                    a0 = m;
                }
            }
            float3 p_2 = ro + (rd * a1);
            float2 q_2 = float2((p_2.x / asp) + 0.5f, p_2.y + 0.5f);
            float gy = q_2.y * _49_P[0];
            float fy = abs(frac(gy) - 0.5f);
            float wl = (0.5f * _49_P[4]) / 100.0f;
            float ln = smoothstep(wl, wl * 0.3499999940395355224609375f, fy);
            float2 param_11 = float2(q_2.x, (floor(gy) + 0.5f) / _49_P[0]);
            float3 lc = lerp(_49_C0.xyz, (tx(param_11).xyz * 1.35000002384185791015625f) + 0.0500000007450580596923828125f.xxx, (_49_P[5] / 100.0f).xxx);
            float fog = exp((-max(0.0f, (a1 - DST) + 0.60000002384185791015625f)) * 0.60000002384185791015625f);
            float4 _600;
            if ((BK > 0.5f) && (BK < 1.5f))
            {
                _600 = float4(lc * fog, ln);
            }
            else
            {
                _600 = float4(lerp(bgc, lc * fog, ln.xxx), max(bga, ln));
            }
            o = _600;
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_voxel", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float tl = _49_P[2] * 0.01744999922811985015869140625f;
    float az = ((_49_t * _49_P[3]) * 0.01744999922811985015869140625f) + ((sin(_49_t * 0.310000002384185791015625f) * 0.119999997317790985107421875f) * step(0.00999999977648258209228515625f, abs(_49_P[3])));
    float ca = cos(tl);
    float sa = sin(tl);
    float cz = cos(az);
    float sz = sin(az);
    float DST = 2.2000000476837158203125f;
    float3 ro = float3(0.0f, (-DST) * sa, DST * ca);
    float3 up = float3(0.0f, ca, sa);
    float3 fw = float3(0.0f, sa, -ca);
    float3 rt = float3(1.0f, 0.0f, 0.0f);
    ro = float3((ro.x * cz) - (ro.y * sz), (ro.x * sz) + (ro.y * cz), ro.z);
    up = float3((up.x * cz) - (up.y * sz), (up.x * sz) + (up.y * cz), up.z);
    fw = float3((fw.x * cz) - (fw.y * sz), (fw.x * sz) + (fw.y * cz), fw.z);
    rt = float3(cz, sz, 0.0f);
    float2 sxy = (u - 0.5f.xx) * float2(asp, 1.0f);
    float3 rd = normalize(((fw * DST) + (rt * sxy.x)) + (up * sxy.y));
    float Hm = (_49_P[1] / 100.0f) * 0.25f;
    float NX = _49_P[0];
    float NY = max(1.0f, floor((_49_P[0] / asp) + 0.5f));
    float BK = _49_P[6];
    float3 _264;
    if (BK < 0.5f)
    {
        _264 = c.xyz;
    }
    else
    {
        _264 = 0.0f.xxx;
    }
    float3 bgc = _264;
    float _275;
    if (BK < 0.5f)
    {
        _275 = c.w;
    }
    else
    {
        _275 = (BK < 1.5f) ? 0.0f : 1.0f;
    }
    float bga = _275;
    o = float4(bgc, bga);
    if (rd.z < (-0.001000000047497451305389404296875f))
    {
        float tA = (Hm - ro.z) / rd.z;
        float tB = (0.0f - ro.z) / rd.z;
        float pt = tA;
        float hit = -1.0f;
        float _390;
        for (int i = 0; i <= 160; i++)
        {
            float tt = lerp(tA, tB, float(i) / 160.0f);
            float3 p = ro + (rd * tt);
            float2 q = float2((p.x / asp) + 0.5f, p.y + 0.5f);
            float2 cq = (floor(q * float2(NX, NY)) + 0.5f.xx) / float2(NX, NY);
            bool _368 = q.x < 0.0f;
            bool _375;
            if (!_368)
            {
                _375 = q.y < 0.0f;
            }
            else
            {
                _375 = _368;
            }
            bool _382;
            if (!_375)
            {
                _382 = q.x > 1.0f;
            }
            else
            {
                _382 = _375;
            }
            bool _389;
            if (!_382)
            {
                _389 = q.y > 1.0f;
            }
            else
            {
                _389 = _382;
            }
            if (_389)
            {
                _390 = -1.0f;
            }
            else
            {
                float2 param_1 = cq;
                float3 param_2 = tx(param_1).xyz;
                _390 = (0.0199999995529651641845703125f + lum(param_2)) * Hm;
            }
            float hh = _390;
            if (p.z <= hh)
            {
                hit = tt;
                break;
            }
            pt = tt;
        }
        if (hit > 0.0f)
        {
            float a0 = pt;
            float a1 = hit;
            for (int b = 0; b < 7; b++)
            {
                float m = (a0 + a1) * 0.5f;
                float3 p_1 = ro + (rd * m);
                float2 q_1 = float2((p_1.x / asp) + 0.5f, p_1.y + 0.5f);
                float2 cq_1 = (floor(q_1 * float2(NX, NY)) + 0.5f.xx) / float2(NX, NY);
                float2 param_3 = cq_1;
                float3 param_4 = tx(param_3).xyz;
                if (p_1.z <= ((0.0199999995529651641845703125f + lum(param_4)) * Hm))
                {
                    a1 = m;
                }
                else
                {
                    a0 = m;
                }
            }
            float3 p_2 = ro + (rd * a1);
            float2 q_2 = float2((p_2.x / asp) + 0.5f, p_2.y + 0.5f);
            float2 gq = q_2 * float2(NX, NY);
            float2 cq_2 = (floor(gq) + 0.5f.xx) / float2(NX, NY);
            float2 param_5 = cq_2;
            float3 bc = tx(param_5).xyz;
            float3 param_6 = bc;
            float top = (0.0199999995529651641845703125f + lum(param_6)) * Hm;
            float2 fq = frac(gq);
            float side = step(0.0024999999441206455230712890625f, top - p_2.z);
            float2 eg = min(fq, 1.0f.xx - fq);
            float gp = (_49_P[4] / 100.0f) * 0.5f;
            float sx = step(eg.x, eg.y);
            float _560;
            if (side > 0.5f)
            {
                _560 = 1.0f - ((_49_P[5] / 100.0f) * ((sx > 0.5f) ? 0.550000011920928955078125f : 0.300000011920928955078125f));
            }
            else
            {
                _560 = 1.0f;
            }
            float sh = _560;
            float _579;
            if (side > 0.5f)
            {
                _579 = 1.0f;
            }
            else
            {
                _579 = smoothstep(gp * 0.5f, (gp * 0.5f) + 0.039999999105930328369140625f, min(eg.x, eg.y));
            }
            float grout = _579;
            float fog = exp((-max(0.0f, (a1 - DST) + 0.60000002384185791015625f)) * 0.5f);
            o = float4(((bc * sh) * (0.3499999940395355224609375f + (0.64999997615814208984375f * grout))) * fog, 1.0f);
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_points", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float tl = _49_P[2] * 0.01744999922811985015869140625f;
    float az = ((_49_t * _49_P[3]) * 0.01744999922811985015869140625f) + ((sin(_49_t * 0.310000002384185791015625f) * 0.119999997317790985107421875f) * step(0.00999999977648258209228515625f, abs(_49_P[3])));
    float ca = cos(tl);
    float sa = sin(tl);
    float cz = cos(az);
    float sz = sin(az);
    float DST = 2.2000000476837158203125f;
    float3 ro = float3(0.0f, (-DST) * sa, DST * ca);
    float3 up = float3(0.0f, ca, sa);
    float3 fw = float3(0.0f, sa, -ca);
    float3 rt = float3(1.0f, 0.0f, 0.0f);
    ro = float3((ro.x * cz) - (ro.y * sz), (ro.x * sz) + (ro.y * cz), ro.z);
    up = float3((up.x * cz) - (up.y * sz), (up.x * sz) + (up.y * cz), up.z);
    fw = float3((fw.x * cz) - (fw.y * sz), (fw.x * sz) + (fw.y * cz), fw.z);
    rt = float3(cz, sz, 0.0f);
    float2 sxy = (u - 0.5f.xx) * float2(asp, 1.0f);
    float3 rd = normalize(((fw * DST) + (rt * sxy.x)) + (up * sxy.y));
    float SM = 0.800000011920928955078125f / _49_P[0];
    float Hm = (_49_P[1] / 100.0f) * 0.2199999988079071044921875f;
    float NX = _49_P[0];
    float NY = max(1.0f, floor((_49_P[0] / asp) + 0.5f));
    float BK = _49_P[6];
    float3 _269;
    if (BK < 0.5f)
    {
        _269 = c.xyz;
    }
    else
    {
        _269 = 0.0f.xxx;
    }
    float3 bgc = _269;
    float _280;
    if (BK < 0.5f)
    {
        _280 = c.w;
    }
    else
    {
        _280 = (BK < 1.5f) ? 0.0f : 1.0f;
    }
    float bga = _280;
    o = float4(bgc, bga);
    if (rd.z < (-0.001000000047497451305389404296875f))
    {
        float tA = (Hm - ro.z) / rd.z;
        float tB = (0.0f - ro.z) / rd.z;
        float pt = tA;
        float hit = -1.0f;
        float _381;
        for (int i = 0; i <= 100; i++)
        {
            float tt = lerp(tA, tB, float(i) / 100.0f);
            float3 p = ro + (rd * tt);
            float2 q = float2((p.x / asp) + 0.5f, p.y + 0.5f);
            bool _359 = q.x < 0.0f;
            bool _366;
            if (!_359)
            {
                _366 = q.y < 0.0f;
            }
            else
            {
                _366 = _359;
            }
            bool _373;
            if (!_366)
            {
                _373 = q.x > 1.0f;
            }
            else
            {
                _373 = _366;
            }
            bool _380;
            if (!_373)
            {
                _380 = q.y > 1.0f;
            }
            else
            {
                _380 = _373;
            }
            if (_380)
            {
                _381 = -1.0f;
            }
            else
            {
                float2 param_1 = q + SM.xx;
                float2 param_2 = q - SM.xx;
                float2 param_3 = q + float2(SM, -SM);
                float2 param_4 = q + float2(-SM, SM);
                float3 param_5 = ((tx(param_1).xyz + tx(param_2).xyz) + tx(param_3).xyz) + tx(param_4).xyz;
                _381 = (lum(param_5) * 0.25f) * Hm;
            }
            float hh = _381;
            if (p.z <= hh)
            {
                hit = tt;
                break;
            }
            pt = tt;
        }
        if (hit > 0.0f)
        {
            float a0 = pt;
            float a1 = hit;
            for (int b = 0; b < 6; b++)
            {
                float m = (a0 + a1) * 0.5f;
                float3 p_1 = ro + (rd * m);
                float2 q_1 = float2((p_1.x / asp) + 0.5f, p_1.y + 0.5f);
                float2 param_6 = q_1 + SM.xx;
                float2 param_7 = q_1 - SM.xx;
                float2 param_8 = q_1 + float2(SM, -SM);
                float2 param_9 = q_1 + float2(-SM, SM);
                float3 param_10 = ((tx(param_6).xyz + tx(param_7).xyz) + tx(param_8).xyz) + tx(param_9).xyz;
                if (p_1.z <= ((lum(param_10) * 0.25f) * Hm))
                {
                    a1 = m;
                }
                else
                {
                    a0 = m;
                }
            }
            float3 p_2 = ro + (rd * a1);
            float2 q_2 = float2((p_2.x / asp) + 0.5f, p_2.y + 0.5f);
            float2 gq = q_2 * float2(NX, NY);
            float2 cq = (floor(gq) + 0.5f.xx) / float2(NX, NY);
            float2 param_11 = cq;
            float3 bc = tx(param_11).xyz;
            float3 param_12 = bc;
            float rr = ((0.5f * _49_P[4]) / 100.0f) * ((0.550000011920928955078125f + (0.449999988079071044921875f * lum(param_12))) + 0.0f);
            float dl = length(frac(gq) - 0.5f.xx);
            float dot1 = smoothstep(rr, rr * 0.449999988079071044921875f, dl);
            float fog = exp((-max(0.0f, (a1 - DST) + 0.60000002384185791015625f)) * 0.60000002384185791015625f);
            float3 pc = ((((bc * 1.2000000476837158203125f) + 0.039999999105930328369140625f.xxx) * _49_P[5]) / 100.0f.xxx) * fog;
            float4 _618;
            if ((BK > 0.5f) && (BK < 1.5f))
            {
                _618 = float4(pc, dot1);
            }
            else
            {
                _618 = float4(bgc + (pc * dot1), max(bga, dot1));
            }
            o = _618;
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_flip", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _50_R : packoffset(c0);
    float _50_t : packoffset(c0.z);
    float _50_B : packoffset(c0.w);
    float _50_Bi : packoffset(c1);
    float _50_ri : packoffset(c1.y);
    float _50_KC : packoffset(c1.z);
    float _50_P[8] : packoffset(c2);
    float4 _50_C0 : packoffset(c10);
    float4 _50_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float h1(float2 p)
{
    return frac(sin(dot(p, float2(127.09999847412109375f, 311.70001220703125f))) * 43758.546875f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _50_R;
    float asp = _50_R.x / _50_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 AS = float2(asp, 1.0f);
    float NX = _50_P[0];
    float NY = max(1.0f, floor((_50_P[0] / asp) + 0.5f));
    float2 g = u * float2(NX, NY);
    float2 gi = floor(g);
    float2 f = frac(g) - 0.5f.xx;
    float dc = length(((gi + 0.5f.xx) / float2(NX, NY)) - 0.5f.xx);
    float2 param_1 = gi;
    float ph = (((_50_t * _50_P[1]) / 100.0f) * 0.4000000059604644775390625f) - lerp(h1(param_1) * 3.0f, dc * 2.5f, _50_P[2] / 100.0f);
    float an = 6.283185482025146484375f * smoothstep(0.550000011920928955078125f, 0.949999988079071044921875f, frac(ph));
    float ca = cos(an);
    float sa = sin(an);
    float2 _172;
    if (_50_P[4] > 0.5f)
    {
        _172 = f.yx;
    }
    else
    {
        _172 = f;
    }
    float2 ff = _172;
    float k = (_50_P[3] / 100.0f) * 1.2000000476837158203125f;
    float den = ca - ((ff.x * sa) * k);
    float x0 = ff.x / ((abs(den) < 9.9999997473787516355514526367188e-05f) ? 9.9999997473787516355514526367188e-05f : den);
    float zz = (x0 * sa) * k;
    float y0 = ff.y * (1.0f + zz);
    float gp = (_50_P[5] / 100.0f) * 0.5f;
    float2 _228;
    if (_50_P[4] > 0.5f)
    {
        _228 = float2(y0, x0);
    }
    else
    {
        _228 = float2(x0, y0);
    }
    float2 tf = _228;
    float4 _242;
    if (_50_P[6] < 0.5f)
    {
        _242 = c;
    }
    else
    {
        bool4 _254 = (_50_P[6] < 1.5f).xxxx;
        _242 = float4(_254.x ? 0.0f.xxxx.x : float4(0.0f, 0.0f, 0.0f, 1.0f).x, _254.y ? 0.0f.xxxx.y : float4(0.0f, 0.0f, 0.0f, 1.0f).y, _254.z ? 0.0f.xxxx.z : float4(0.0f, 0.0f, 0.0f, 1.0f).z, _254.w ? 0.0f.xxxx.w : float4(0.0f, 0.0f, 0.0f, 1.0f).w);
    }
    o = _242;
    bool _260 = (1.0f + zz) > 0.0500000007450580596923828125f;
    bool _269;
    if (_260)
    {
        _269 = abs(x0) < (0.5f - (gp * 0.5f));
    }
    else
    {
        _269 = _260;
    }
    bool _278;
    if (_269)
    {
        _278 = abs(y0) < (0.5f - (gp * 0.5f));
    }
    else
    {
        _278 = _269;
    }
    bool _285;
    if (_278)
    {
        _285 = abs(ca) > 0.0199999995529651641845703125f;
    }
    else
    {
        _285 = _278;
    }
    if (_285)
    {
        float2 _291;
        if (ca < 0.0f)
        {
            float2 _297;
            if (_50_P[4] > 0.5f)
            {
                _297 = float2(tf.x, -tf.y);
            }
            else
            {
                _297 = float2(-tf.x, tf.y);
            }
            _291 = _297;
        }
        else
        {
            _291 = tf;
        }
        float2 tf2 = _291;
        float2 param_2 = ((gi + 0.5f.xx) + tf2) / float2(NX, NY);
        float3 im = tx(param_2).xyz;
        float3 _335;
        if (ca > 0.0f)
        {
            _335 = im;
        }
        else
        {
            _335 = lerp(_50_C0.xyz, im * 0.3499999940395355224609375f, 0.3499999940395355224609375f.xxx);
        }
        float3 face = _335;
        float sh = 0.449999988079071044921875f + (0.550000011920928955078125f * abs(ca));
        float ed = smoothstep((0.5f - (gp * 0.5f)) - 0.0500000007450580596923828125f, 0.5f - (gp * 0.5f), max(abs(x0), abs(y0)));
        o = float4((face * sh) + (((_50_C1.xyz * ed) * 0.89999997615814208984375f) * (1.0f - (abs(ca) * 0.89999997615814208984375f))), 1.0f);
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_prism", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _35_R : packoffset(c0);
    float _35_t : packoffset(c0.z);
    float _35_B : packoffset(c0.w);
    float _35_Bi : packoffset(c1);
    float _35_ri : packoffset(c1.y);
    float _35_KC : packoffset(c1.z);
    float _35_P[8] : packoffset(c2);
    float4 _35_C0 : packoffset(c10);
    float4 _35_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _35_R;
    float asp = _35_R.x / _35_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float s0 = (_35_P[0] / 100.0f) * 0.4199999868869781494140625f;
    float a1 = (_35_t * _35_P[1]) * 0.01744999922811985015869140625f;
    float a2 = (a1 * 0.709999978542327880859375f) + 0.5f;
    float c1 = cos(a1);
    float s1 = sin(a1);
    float c2 = cos(a2);
    float s2 = sin(a2);
    float3x3 rm = mul(float3x3(float3(1.0f, 0.0f, 0.0f), float3(0.0f, c2, s2), float3(0.0f, -s2, c2)), float3x3(float3(c1, 0.0f, -s1), float3(0.0f, 1.0f, 0.0f), float3(s1, 0.0f, c1)));
    float SHP = _35_P[4];
    float2 sxy = (u - 0.5f.xx) * float2(asp, 1.0f);
    float3 ro = float3(0.0f, 0.0f, 2.0f);
    float3 rd = normalize(float3(sxy, -2.0f));
    float tt = 0.0f;
    float hit = -1.0f;
    float _174;
    float _232;
    float _262;
    for (int i = 0; i < 72; i++)
    {
        float3 p = ro + (rd * tt);
        if (SHP < 0.5f)
        {
            _174 = (length(max(abs(mul(p, rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(p, rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(p, rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(p, rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
        }
        else
        {
            if (SHP < 1.5f)
            {
                _232 = (((abs(mul(p, rm).x) + abs(mul(p, rm).y)) + abs(mul(p, rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
            }
            else
            {
                if (SHP < 2.5f)
                {
                    _262 = max(abs(mul(p, rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(p, rm).x) * 0.865999996662139892578125f) + (abs(mul(p, rm).y) * 0.5f), abs(mul(p, rm).y)) - (s0 * 0.89999997615814208984375f));
                }
                else
                {
                    _262 = length(mul(p, rm)) - (s0 * 1.0499999523162841796875f);
                }
                _232 = _262;
            }
            _174 = _232;
        }
        float dm = _174;
        if (dm < 0.0007999999797903001308441162109375f)
        {
            hit = tt;
            break;
        }
        tt += dm;
        if (tt > 4.0f)
        {
            break;
        }
    }
    if (hit > 0.0f)
    {
        float3 p_1 = ro + (rd * hit);
        float2 ee = float2(0.00150000001303851604461669921875f, 0.0f);
        float _345;
        if (SHP < 0.5f)
        {
            _345 = (length(max(abs(mul(p_1 + ee.xyy, rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(p_1 + ee.xyy, rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(p_1 + ee.xyy, rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(p_1 + ee.xyy, rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
        }
        else
        {
            float _411;
            if (SHP < 1.5f)
            {
                _411 = (((abs(mul(p_1 + ee.xyy, rm).x) + abs(mul(p_1 + ee.xyy, rm).y)) + abs(mul(p_1 + ee.xyy, rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
            }
            else
            {
                float _447;
                if (SHP < 2.5f)
                {
                    _447 = max(abs(mul(p_1 + ee.xyy, rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(p_1 + ee.xyy, rm).x) * 0.865999996662139892578125f) + (abs(mul(p_1 + ee.xyy, rm).y) * 0.5f), abs(mul(p_1 + ee.xyy, rm).y)) - (s0 * 0.89999997615814208984375f));
                }
                else
                {
                    _447 = length(mul(p_1 + ee.xyy, rm)) - (s0 * 1.0499999523162841796875f);
                }
                _411 = _447;
            }
            _345 = _411;
        }
        float _509;
        if (SHP < 0.5f)
        {
            _509 = (length(max(abs(mul(p_1 - ee.xyy, rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(p_1 - ee.xyy, rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(p_1 - ee.xyy, rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(p_1 - ee.xyy, rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
        }
        else
        {
            float _575;
            if (SHP < 1.5f)
            {
                _575 = (((abs(mul(p_1 - ee.xyy, rm).x) + abs(mul(p_1 - ee.xyy, rm).y)) + abs(mul(p_1 - ee.xyy, rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
            }
            else
            {
                float _611;
                if (SHP < 2.5f)
                {
                    _611 = max(abs(mul(p_1 - ee.xyy, rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(p_1 - ee.xyy, rm).x) * 0.865999996662139892578125f) + (abs(mul(p_1 - ee.xyy, rm).y) * 0.5f), abs(mul(p_1 - ee.xyy, rm).y)) - (s0 * 0.89999997615814208984375f));
                }
                else
                {
                    _611 = length(mul(p_1 - ee.xyy, rm)) - (s0 * 1.0499999523162841796875f);
                }
                _575 = _611;
            }
            _509 = _575;
        }
        float _674;
        if (SHP < 0.5f)
        {
            _674 = (length(max(abs(mul(p_1 + ee.yxy, rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(p_1 + ee.yxy, rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(p_1 + ee.yxy, rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(p_1 + ee.yxy, rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
        }
        else
        {
            float _740;
            if (SHP < 1.5f)
            {
                _740 = (((abs(mul(p_1 + ee.yxy, rm).x) + abs(mul(p_1 + ee.yxy, rm).y)) + abs(mul(p_1 + ee.yxy, rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
            }
            else
            {
                float _776;
                if (SHP < 2.5f)
                {
                    _776 = max(abs(mul(p_1 + ee.yxy, rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(p_1 + ee.yxy, rm).x) * 0.865999996662139892578125f) + (abs(mul(p_1 + ee.yxy, rm).y) * 0.5f), abs(mul(p_1 + ee.yxy, rm).y)) - (s0 * 0.89999997615814208984375f));
                }
                else
                {
                    _776 = length(mul(p_1 + ee.yxy, rm)) - (s0 * 1.0499999523162841796875f);
                }
                _740 = _776;
            }
            _674 = _740;
        }
        float _838;
        if (SHP < 0.5f)
        {
            _838 = (length(max(abs(mul(p_1 - ee.yxy, rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(p_1 - ee.yxy, rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(p_1 - ee.yxy, rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(p_1 - ee.yxy, rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
        }
        else
        {
            float _904;
            if (SHP < 1.5f)
            {
                _904 = (((abs(mul(p_1 - ee.yxy, rm).x) + abs(mul(p_1 - ee.yxy, rm).y)) + abs(mul(p_1 - ee.yxy, rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
            }
            else
            {
                float _940;
                if (SHP < 2.5f)
                {
                    _940 = max(abs(mul(p_1 - ee.yxy, rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(p_1 - ee.yxy, rm).x) * 0.865999996662139892578125f) + (abs(mul(p_1 - ee.yxy, rm).y) * 0.5f), abs(mul(p_1 - ee.yxy, rm).y)) - (s0 * 0.89999997615814208984375f));
                }
                else
                {
                    _940 = length(mul(p_1 - ee.yxy, rm)) - (s0 * 1.0499999523162841796875f);
                }
                _904 = _940;
            }
            _838 = _904;
        }
        float _1003;
        if (SHP < 0.5f)
        {
            _1003 = (length(max(abs(mul(p_1 + ee.yyx, rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(p_1 + ee.yyx, rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(p_1 + ee.yyx, rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(p_1 + ee.yyx, rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
        }
        else
        {
            float _1069;
            if (SHP < 1.5f)
            {
                _1069 = (((abs(mul(p_1 + ee.yyx, rm).x) + abs(mul(p_1 + ee.yyx, rm).y)) + abs(mul(p_1 + ee.yyx, rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
            }
            else
            {
                float _1105;
                if (SHP < 2.5f)
                {
                    _1105 = max(abs(mul(p_1 + ee.yyx, rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(p_1 + ee.yyx, rm).x) * 0.865999996662139892578125f) + (abs(mul(p_1 + ee.yyx, rm).y) * 0.5f), abs(mul(p_1 + ee.yyx, rm).y)) - (s0 * 0.89999997615814208984375f));
                }
                else
                {
                    _1105 = length(mul(p_1 + ee.yyx, rm)) - (s0 * 1.0499999523162841796875f);
                }
                _1069 = _1105;
            }
            _1003 = _1069;
        }
        float _1167;
        if (SHP < 0.5f)
        {
            _1167 = (length(max(abs(mul(p_1 - ee.yyx, rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(p_1 - ee.yyx, rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(p_1 - ee.yyx, rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(p_1 - ee.yyx, rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
        }
        else
        {
            float _1233;
            if (SHP < 1.5f)
            {
                _1233 = (((abs(mul(p_1 - ee.yyx, rm).x) + abs(mul(p_1 - ee.yyx, rm).y)) + abs(mul(p_1 - ee.yyx, rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
            }
            else
            {
                float _1269;
                if (SHP < 2.5f)
                {
                    _1269 = max(abs(mul(p_1 - ee.yyx, rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(p_1 - ee.yyx, rm).x) * 0.865999996662139892578125f) + (abs(mul(p_1 - ee.yyx, rm).y) * 0.5f), abs(mul(p_1 - ee.yyx, rm).y)) - (s0 * 0.89999997615814208984375f));
                }
                else
                {
                    _1269 = length(mul(p_1 - ee.yyx, rm)) - (s0 * 1.0499999523162841796875f);
                }
                _1233 = _1269;
            }
            _1167 = _1233;
        }
        float3 nr = normalize(float3(_345 - _509, _674 - _838, _1003 - _1167));
        float io = _35_P[2] / 100.0f;
        float ds = _35_P[3] / 100.0f;
        float2 sh = (((-nr.xy) * io) * 0.1599999964237213134765625f) - ((p_1.xy * io) * 0.25f);
        float2 param_1 = u + (sh * (1.0f + (ds * 0.60000002384185791015625f)));
        float2 param_2 = u + sh;
        float2 param_3 = u + (sh * (1.0f - (ds * 0.60000002384185791015625f)));
        float3 col = float3(tx(param_1).x, tx(param_2).y, tx(param_3).z);
        float fre = pow(1.0f - max(dot(-rd, nr), 0.0f), 2.5f);
        float3 Ld = float3(0.4256282746791839599609375f, 0.59587955474853515625f, 0.6810052394866943359375f);
        float3 L2 = float3(-0.741998493671417236328125f, -0.21199958026409149169921875f, 0.63599872589111328125f);
        float spc = pow(max(dot(reflect(rd, nr), Ld), 0.0f), 60.0f) + (pow(max(dot(reflect(rd, nr), L2), 0.0f), 30.0f) * 0.5f);
        float3 nr2 = nr;
        float fac = (abs(nr.x) + abs(nr.y)) + abs(nr.z);
        float3 tint = lerp(float3(0.85000002384185791015625f, 0.949999988079071044921875f, 1.0f), 0.5f.xxx + (nr * 0.5f), 0.25f.xxx);
        col = ((col * tint) * (0.89999997615814208984375f + (0.25f * nr.z))) + (((((float3(0.75f, 0.85000002384185791015625f, 1.0f) * fre) * 0.89999997615814208984375f) + (spc.xxx * 1.60000002384185791015625f)) * _35_P[5]) / 100.0f.xxx);
        o = float4(col, max(c.w, 1.0f));
    }
    else
    {
        if (_35_P[6] < 0.5f)
        {
            float3 p_2 = ro + (rd * 2.0f);
            float _1495;
            if (SHP < 0.5f)
            {
                _1495 = (length(max(abs(mul(float3(p_2.xy, 0.0f), rm)) - (s0 * 0.800000011920928955078125f).xxx, 0.0f.xxx)) + min(max(max(abs(mul(float3(p_2.xy, 0.0f), rm)).x - (s0 * 0.800000011920928955078125f).xxx.x, abs(mul(float3(p_2.xy, 0.0f), rm)).y - (s0 * 0.800000011920928955078125f).xxx.y), abs(mul(float3(p_2.xy, 0.0f), rm)).z - (s0 * 0.800000011920928955078125f).xxx.z), 0.0f)) - (s0 * 0.0599999986588954925537109375f);
            }
            else
            {
                float _1565;
                if (SHP < 1.5f)
                {
                    _1565 = (((abs(mul(float3(p_2.xy, 0.0f), rm).x) + abs(mul(float3(p_2.xy, 0.0f), rm).y)) + abs(mul(float3(p_2.xy, 0.0f), rm).z)) - (s0 * 1.4500000476837158203125f)) * 0.57735002040863037109375f;
                }
                else
                {
                    float _1604;
                    if (SHP < 2.5f)
                    {
                        _1604 = max(abs(mul(float3(p_2.xy, 0.0f), rm).z) - (s0 * 0.699999988079071044921875f), max((abs(mul(float3(p_2.xy, 0.0f), rm).x) * 0.865999996662139892578125f) + (abs(mul(float3(p_2.xy, 0.0f), rm).y) * 0.5f), abs(mul(float3(p_2.xy, 0.0f), rm).y)) - (s0 * 0.89999997615814208984375f));
                    }
                    else
                    {
                        _1604 = length(mul(float3(p_2.xy, 0.0f), rm)) - (s0 * 1.0499999523162841796875f);
                    }
                    _1565 = _1604;
                }
                _1495 = _1565;
            }
            float sd2 = _1495;
            o = float4(c.xyz * (1.0f - ((0.3499999940395355224609375f * exp((-max(sd2, 0.0f)) * 14.0f)) * step(0.0f, sd2))), c.w);
        }
        else
        {
            bool4 _1697 = (_35_P[6] < 1.5f).xxxx;
            o = float4(_1697.x ? 0.0f.xxxx.x : float4(0.0f, 0.0f, 0.0f, 1.0f).x, _1697.y ? 0.0f.xxxx.y : float4(0.0f, 0.0f, 0.0f, 1.0f).y, _1697.z ? 0.0f.xxxx.z : float4(0.0f, 0.0f, 0.0f, 1.0f).z, _1697.w ? 0.0f.xxxx.w : float4(0.0f, 0.0f, 0.0f, 1.0f).w);
        }
    }
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
  {"y6_relief", "fx", R"FX(cbuffer UB : register(b0)
{
    float2 _49_R : packoffset(c0);
    float _49_t : packoffset(c0.z);
    float _49_B : packoffset(c0.w);
    float _49_Bi : packoffset(c1);
    float _49_ri : packoffset(c1.y);
    float _49_KC : packoffset(c1.z);
    float _49_P[8] : packoffset(c2);
    float4 _49_C0 : packoffset(c10);
    float4 _49_C1 : packoffset(c11);
};

Texture2D<float4> T : register(t0);
SamplerState _T_sampler : register(s0);
Texture2D<float4> H : register(t1);
SamplerState _H_sampler : register(s1);
Texture2DArray<float4> HA : register(t2);
SamplerState _HA_sampler : register(s2);

static float2 uv;
static float4 o;

struct SPIRV_Cross_Input
{
    float2 uv : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float4 tx(float2 p)
{
    return T.SampleLevel(_T_sampler, p, 0.0f);
}

float lum(float3 c)
{
    return dot(c, float3(0.2989999949932098388671875f, 0.58700001239776611328125f, 0.114000000059604644775390625f));
}

void frag_main()
{
    float2 u = uv;
    float2 px = 1.0f.xx / _49_R;
    float asp = _49_R.x / _49_R.y;
    float2 d = (u - 0.5f.xx) * float2(asp, 1.0f);
    float r = length(d);
    float2 param = u;
    float4 c = tx(param);
    o = c;
    float2 e2 = float2(_49_P[4], 0.0f) / _49_R;
    float2 e3 = float2(0.0f, _49_P[4]) / _49_R;
    float2 param_1 = u - e2;
    float3 param_2 = tx(param_1).xyz;
    float hl = lum(param_2);
    float2 param_3 = u + e2;
    float3 param_4 = tx(param_3).xyz;
    float hr = lum(param_4);
    float2 param_5 = u - e3;
    float3 param_6 = tx(param_5).xyz;
    float hd = lum(param_6);
    float2 param_7 = u + e3;
    float3 param_8 = tx(param_7).xyz;
    float hu = lum(param_8);
    float k = (_49_P[0] / 100.0f) * 6.0f;
    float3 nr = normalize(float3((hl - hr) * k, (hd - hu) * k, 1.0f));
    float la = ((_49_t * _49_P[1]) * 0.01744999922811985015869140625f) + 0.800000011920928955078125f;
    float le = _49_P[2] * 0.01744999922811985015869140625f;
    float3 Ld = normalize(float3(cos(la) * cos(le), sin(la) * cos(le), sin(le)));
    float df = max(dot(nr, Ld), 0.0f);
    float spc = (pow(max(dot(reflect(-Ld, nr), float3(0.0f, 0.0f, 1.0f)), 0.0f), 24.0f) * _49_P[3]) / 100.0f;
    float3 base = lerp(0.550000011920928955078125f.xxx, c.xyz, (_49_P[5] / 100.0f).xxx);
    o = float4(((base * (0.20000000298023223876953125f + (1.0499999523162841796875f * df))) * _49_C0.xyz) + (_49_C0.xyz * spc), c.w);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    uv = stage_input.uv;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
)FX"},
};
inline const char* const kMeta = R"FX({"flip": {"st": "", "cat": "", "diff": 0, "par": [{"k": "m", "ty": "sel", "eng": false, "opts": ["h", "v", "b"], "def": "h"}], "pre2": false}, "posterize": {"st": "", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 5}], "pre2": false}, "threshold": {"st": "", "cat": "", "diff": 0, "par": [{"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#000000"}], "pre2": false}, "exposure": {"st": "", "cat": "", "diff": 0, "par": [{"k": "e", "ty": "n", "eng": false, "opts": null, "def": 0.5}], "pre2": false}, "levels": {"st": "", "cat": "", "diff": 0, "par": [{"k": "ib", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "iw", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "g", "ty": "n", "eng": false, "opts": null, "def": 1}, {"k": "ob", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "ow", "ty": "u%", "eng": false, "opts": null, "def": 100}], "pre2": false}, "colpass": {"st": "", "cat": "", "diff": 0, "par": [{"k": "h", "ty": "deg", "eng": false, "opts": null, "def": 0}, {"k": "rg", "ty": "deg", "eng": false, "opts": null, "def": 30}, {"k": "sf", "ty": "deg", "eng": false, "opts": null, "def": 15}], "pre2": false}, "heat": {"st": "", "cat": "", "diff": 0, "par": [{"k": "amt", "ty": "u%", "eng": false, "opts": null, "def": 100}], "pre2": false}, "recolour": {"st": "", "cat": "", "diff": 0, "par": [{"k": "pal", "ty": "sel", "eng": false, "opts": ["fire", "ice", "neon", "sun", "own"], "def": "fire"}, {"k": "amt", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#00ffaa"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ff00aa"}], "pre2": false}, "vibrance": {"st": "", "cat": "", "diff": 0, "par": [{"k": "v", "ty": "u%", "eng": false, "opts": null, "def": 60}], "pre2": false}, "invrgb": {"st": "", "cat": "", "diff": 0, "par": [{"k": "r", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "g", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "b", "ty": "u%", "eng": false, "opts": null, "def": 100}], "pre2": false}, "automask": {"st": "", "cat": "", "diff": 0, "par": [{"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 10}, {"k": "sf", "ty": "u%", "eng": false, "opts": null, "def": 10}, {"k": "iv", "ty": "chk", "eng": false, "opts": null, "def": false}], "pre2": false}, "chromakey": {"st": "", "cat": "", "diff": 0, "par": [{"k": "col", "ty": "color", "eng": false, "opts": null, "def": "#00ff00"}, {"k": "tol", "ty": "u%", "eng": false, "opts": null, "def": 25}, {"k": "sf", "ty": "u%", "eng": false, "opts": null, "def": 10}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 50}], "pre2": false}, "dropshadow": {"st": "", "cat": "", "diff": 0, "par": [{"k": "x", "ty": "px", "eng": false, "opts": null, "def": 20}, {"k": "y", "ty": "px", "eng": false, "opts": null, "def": -20}, {"k": "bl", "ty": "px", "eng": false, "opts": null, "def": 12}, {"k": "op", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "col", "ty": "color", "eng": false, "opts": null, "def": "#000000"}], "pre2": false}, "keystone": {"st": "", "cat": "", "diff": 0, "par": [{"k": "tlx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "tly", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "trx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "try", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "brx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "bry", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "blx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "bly", "ty": "u%", "eng": false, "opts": null, "def": 0}], "pre2": false}, "kscrop": {"st": "", "cat": "", "diff": 0, "par": [{"k": "tlx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "tly", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "trx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "try", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "brx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "bry", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "blx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "bly", "ty": "u%", "eng": false, "opts": null, "def": 0}], "pre2": false}, "ksmask": {"st": "", "cat": "", "diff": 0, "par": [{"k": "tlx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "tly", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "trx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "try", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "brx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "bry", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "blx", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "bly", "ty": "u%", "eng": false, "opts": null, "def": 0}], "pre2": false}, "slide": {"st": "", "cat": "", "diff": 0, "par": [{"k": "x", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "y", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "sx", "ty": "u%", "eng": false, "opts": null, "def": 10}, {"k": "sy", "ty": "u%", "eng": false, "opts": null, "def": 0}], "pre2": false}, "videowall": {"st": "", "cat": "", "diff": 0, "par": [{"k": "nx", "ty": "px", "eng": false, "opts": null, "def": 4}, {"k": "ny", "ty": "px", "eng": false, "opts": null, "def": 3}, {"k": "bz", "ty": "px", "eng": false, "opts": null, "def": 8}, {"k": "var", "ty": "u%", "eng": false, "opts": null, "def": 25}], "pre2": false}, "radialblur": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "cx", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "cy", "ty": "u%", "eng": false, "opts": null, "def": 50}], "pre2": false}, "tiltshift": {"st": "", "cat": "", "diff": 0, "par": [{"k": "f", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "bw", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "bl", "ty": "px", "eng": false, "opts": null, "def": 20}], "pre2": false}, "pixblur": {"st": "", "cat": "", "diff": 0, "par": [{"k": "r", "ty": "px", "eng": false, "opts": null, "def": 10}], "pre2": false}, "sharpen": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "r", "ty": "n", "eng": false, "opts": null, "def": 1.5}], "pre2": false}, "dilate": {"st": "", "cat": "", "diff": 0, "par": [{"k": "r", "ty": "px", "eng": false, "opts": null, "def": 3}, {"k": "m", "ty": "sel", "eng": false, "opts": ["d", "e"], "def": "d"}], "pre2": false}, "kuwahara": {"st": "", "cat": "", "diff": 0, "par": [{"k": "r", "ty": "px", "eng": false, "opts": null, "def": 6}], "pre2": false}, "acuarela": {"st": "", "cat": "", "diff": 0, "par": [{"k": "r", "ty": "px", "eng": false, "opts": null, "def": 6}, {"k": "ed", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "pp", "ty": "u%", "eng": false, "opts": null, "def": 40}], "pre2": false}, "edge": {"st": "", "cat": "", "diff": 0, "par": [{"k": "m", "ty": "sel", "eng": false, "opts": ["w", "c", "o"], "def": "w"}, {"k": "th", "ty": "n", "eng": false, "opts": null, "def": 1}, {"k": "g", "ty": "u%", "eng": false, "opts": null, "def": 200}], "pre2": false}, "pixelhp": {"st": "", "cat": "", "diff": 0, "par": [{"k": "r", "ty": "px", "eng": false, "opts": null, "def": 6}, {"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 100}], "pre2": false}, "fisheye": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 50}], "pre2": false}, "twisted": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "deg", "eng": false, "opts": null, "def": 180}, {"k": "rad", "ty": "u%", "eng": false, "opts": null, "def": 50}], "pre2": false}, "suckr": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 0}], "pre2": false}, "tunnel": {"st": "", "cat": "", "diff": 0, "par": [{"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "tw", "ty": "u%", "eng": false, "opts": null, "def": 10}, {"k": "sz", "ty": "u%", "eng": false, "opts": null, "def": 50}], "pre2": false}, "wavewarp": {"st": "", "cat": "", "diff": 0, "par": [{"k": "ax", "ty": "n", "eng": false, "opts": null, "def": 2}, {"k": "ay", "ty": "n", "eng": false, "opts": null, "def": 2}, {"k": "f", "ty": "n", "eng": false, "opts": null, "def": 6}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 1}], "pre2": false}, "ripples": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "n", "eng": false, "opts": null, "def": 1.5}, {"k": "f", "ty": "px", "eng": false, "opts": null, "def": 30}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "cx", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "cy", "ty": "u%", "eng": false, "opts": null, "def": 50}], "pre2": false}, "goo": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "sc", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 0.5}], "pre2": false}, "displace": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "n", "eng": false, "opts": null, "def": 8}, {"k": "ang", "ty": "deg", "eng": false, "opts": null, "def": 0}], "pre2": false}, "shiftglitch": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "bh", "ty": "px", "eng": false, "opts": null, "def": 24}, {"k": "sh", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "sp", "ty": "px", "eng": false, "opts": null, "def": 12}], "pre2": false}, "static": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "col", "ty": "u%", "eng": false, "opts": null, "def": 0}], "pre2": false}, "distortion": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "roll", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "ns", "ty": "u%", "eng": false, "opts": null, "def": 30}], "pre2": false}, "stripper": {"st": "", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 16}, {"k": "m", "ty": "sel", "eng": false, "opts": ["s", "a", "b"], "def": "s"}, {"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 0.5}, {"k": "dir", "ty": "sel", "eng": false, "opts": ["h", "v"], "def": "h"}], "pre2": false}, "snow": {"st": "", "cat": "", "diff": 0, "par": [{"k": "den", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "sz", "ty": "px", "eng": false, "opts": null, "def": 8}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "bg", "ty": "u%", "eng": false, "opts": null, "def": 15}], "pre2": false}, "circlesfx": {"st": "", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 40}, {"k": "gap", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "cx", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "cy", "ty": "u%", "eng": false, "opts": null, "def": 50}], "pre2": false}, "blow": {"st": "", "cat": "", "diff": 0, "par": [{"k": "len", "ty": "px", "eng": false, "opts": null, "def": 80}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 15}, {"k": "dir", "ty": "sel", "eng": false, "opts": ["r", "l", "u", "d"], "def": "r"}], "pre2": false}, "trails": {"st": "fb", "cat": "", "diff": 0, "par": [{"k": "dec", "ty": "u%", "eng": false, "opts": null, "def": 85}], "pre2": false}, "feedback": {"st": "fb", "cat": "", "diff": 0, "par": [{"k": "dec", "ty": "u%", "eng": false, "opts": null, "def": 90}, {"k": "zm", "ty": "n", "eng": false, "opts": null, "def": 101}, {"k": "rt", "ty": "n", "eng": false, "opts": null, "def": 0.5}, {"k": "hu", "ty": "deg", "eng": false, "opts": null, "def": 4}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 10}], "pre2": false}, "freeze": {"st": "freeze", "cat": "", "diff": 0, "par": [{"k": "on", "ty": "chk", "eng": false, "opts": null, "def": true}], "pre2": false}, "stopmotion": {"st": "stop", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 6}], "pre2": false}, "delayrgb": {"st": "ring", "cat": "", "diff": 0, "par": [{"k": "r", "ty": "px", "eng": false, "opts": null, "def": 0}, {"k": "g", "ty": "px", "eng": false, "opts": null, "def": 4}, {"k": "b", "ty": "px", "eng": false, "opts": null, "def": 8}], "pre2": false}, "slitscan": {"st": "ring", "cat": "", "diff": 0, "par": [{"k": "dir", "ty": "sel", "eng": false, "opts": ["v", "h"], "def": "v"}, {"k": "dep", "ty": "px", "eng": false, "opts": null, "def": 15}], "pre2": false}, "smoothtr": {"st": "", "cat": "", "diff": 0, "par": [{"k": "x", "ty": "px", "eng": false, "opts": null, "def": 0}, {"k": "y", "ty": "px", "eng": false, "opts": null, "def": 0}, {"k": "sc", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "rt", "ty": "deg", "eng": false, "opts": null, "def": 0}, {"k": "sm", "ty": "u%", "eng": false, "opts": null, "def": 90}], "pre2": true}, "shake": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "px", "eng": false, "opts": null, "def": 40}, {"k": "dec", "ty": "px", "eng": false, "opts": null, "def": 8}], "pre2": false}, "shifty": {"st": "", "cat": "", "diff": 0, "par": [{"k": "ax", "ty": "sel", "eng": false, "opts": ["h", "v"], "def": "h"}, {"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "sc", "ty": "px", "eng": false, "opts": null, "def": 20}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 1}, {"k": "rt", "ty": "deg", "eng": false, "opts": null, "def": 0}], "pre2": false}, "spacewarp": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "f", "ty": "n", "eng": false, "opts": null, "def": 6}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 1}], "pre2": false}, "reducto": {"st": "", "cat": "", "diff": 0, "par": [{"k": "px", "ty": "px", "eng": false, "opts": null, "def": 8}, {"k": "lv", "ty": "px", "eng": false, "opts": null, "def": 6}, {"k": "an", "ty": "n", "eng": false, "opts": null, "def": 0}], "pre2": false}, "lorez": {"st": "", "cat": "", "diff": 0, "par": [{"k": "px", "ty": "px", "eng": false, "opts": null, "def": 24}, {"k": "lv", "ty": "px", "eng": false, "opts": null, "def": 8}, {"k": "an", "ty": "n", "eng": false, "opts": null, "def": 4}], "pre2": false}, "vhs": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "sl", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "ab", "ty": "n", "eng": false, "opts": null, "def": 4}], "pre2": false}, "tva": {"st": "", "cat": "", "diff": 0, "par": [{"k": "a", "ty": "u%", "eng": false, "opts": null, "def": 60}], "pre2": false}, "cube": {"st": "", "cat": "", "diff": 0, "par": [{"k": "rx", "ty": "px", "eng": false, "opts": null, "def": 20}, {"k": "ry", "ty": "px", "eng": false, "opts": null, "def": 35}, {"k": "sz", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "bg", "ty": "u%", "eng": false, "opts": null, "def": 0}], "pre2": false}, "sphere": {"st": "", "cat": "", "diff": 0, "par": [{"k": "ry", "ty": "px", "eng": false, "opts": null, "def": 30}, {"k": "sz", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "bg", "ty": "u%", "eng": false, "opts": null, "def": 0}], "pre2": false}, "fragment": {"st": "", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 6}, {"k": "rad", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "sc", "ty": "u%", "eng": false, "opts": null, "def": 35}, {"k": "sp", "ty": "px", "eng": false, "opts": null, "def": 20}], "pre2": false}, "iterate": {"st": "", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 8}, {"k": "sc", "ty": "u%", "eng": false, "opts": null, "def": 85}, {"k": "rt", "ty": "deg", "eng": false, "opts": null, "def": 8}, {"k": "sp", "ty": "px", "eng": false, "opts": null, "def": 0}], "pre2": false}, "lumawaves": {"st": "", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 48}, {"k": "amp", "ty": "n", "eng": false, "opts": null, "def": 12}, {"k": "lw", "ty": "n", "eng": false, "opts": null, "def": 1.5}, {"k": "col", "ty": "u%", "eng": false, "opts": null, "def": 100}], "pre2": false}, "particles": {"st": "", "cat": "", "diff": 0, "par": [{"k": "den", "ty": "px", "eng": false, "opts": null, "def": 80}, {"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "sp2", "ty": "u%", "eng": false, "opts": null, "def": 30}], "pre2": false}, "pixspace": {"st": "", "cat": "", "diff": 0, "par": [{"k": "g", "ty": "px", "eng": false, "opts": null, "def": 16}, {"k": "h", "ty": "u%", "eng": false, "opts": null, "def": 40}], "pre2": false}, "pointgrid": {"st": "", "cat": "", "diff": 0, "par": [{"k": "g", "ty": "px", "eng": false, "opts": null, "def": 20}, {"k": "sz", "ty": "u%", "eng": false, "opts": null, "def": 90}, {"k": "tilt", "ty": "deg", "eng": false, "opts": null, "def": 30}, {"k": "lm", "ty": "u%", "eng": false, "opts": null, "def": 70}], "pre2": false}, "bendo": {"st": "", "cat": "", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 6}, {"k": "bend", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "sp", "ty": "n", "eng": false, "opts": null, "def": 0.3}], "pre2": false}, "n_particles": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "n", "eng": false, "opts": null, "def": 24}, {"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "sw", "ty": "u%", "eng": false, "opts": null, "def": 55}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#8fe3ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 130}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 72}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_fire": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "ht", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "tu", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffd36a"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ff3a0a"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "pal", "ty": "sel", "eng": false, "opts": ["bb", "own"], "def": "bb"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 65}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_fur": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "fl", "ty": "n", "eng": false, "opts": null, "def": 44}, {"k": "dn", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "wd", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "gr", "ty": "u%", "eng": false, "opts": null, "def": 25}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffd6f4"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 30}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_plexus": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "n", "eng": false, "opts": null, "def": 34}, {"k": "ln", "ty": "u%", "eng": false, "opts": null, "def": 65}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "pt", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "lw", "ty": "n", "eng": false, "opts": null, "def": 1.1}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#7cf0ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 110}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_smoke": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "ht", "ty": "u%", "eng": false, "opts": null, "def": 55}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "dn", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "wp", "ty": "u%", "eng": false, "opts": null, "def": 90}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#c9ced8"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_warp": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "ln", "ty": "u%", "eng": false, "opts": null, "def": 45}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "pu", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "cx", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "cy", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#bfe3ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 120}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_lightning": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "jg", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "th2", "ty": "n", "eng": false, "opts": null, "def": 1.6}, {"k": "rd", "ty": "n", "eng": false, "opts": null, "def": 60}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#7fb6ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 170}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 30}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_galaxy": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "tw", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "rad", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "st", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#fff1c9"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 110}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 20}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_metaballs": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 7}, {"k": "sz", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "rf", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "ed", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#22e3a8"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 90}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_synth": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "hz", "ty": "u%", "eng": false, "opts": null, "def": 45}, {"k": "dn", "ty": "px", "eng": false, "opts": null, "def": 12}, {"k": "gl", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ff2fd6"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 110}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_caustics": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "sc", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "rf", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#9ff3ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 70}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_dna": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "tw", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "th2", "ty": "n", "eng": false, "opts": null, "def": 9}, {"k": "am", "ty": "u%", "eng": false, "opts": null, "def": 35}, {"k": "rg", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#3ad2ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 120}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 30}], "pre2": false}, "n_dots": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 40}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "wl", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "wa", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "bg", "ty": "color", "eng": false, "opts": null, "def": "#000000"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 90}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_ribbons": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 5}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "am", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "th2", "ty": "n", "eng": false, "opts": null, "def": 10}, {"k": "gl", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#00e5ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 120}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 45}], "pre2": false}, "n_bokeh": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 12}, {"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 50}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "sf", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "bl", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 60}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 30}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_disint": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "bs", "ty": "n", "eng": false, "opts": null, "def": 10}, {"k": "pr", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "au", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "dir", "ty": "sel", "eng": false, "opts": ["r", "u", "d"], "def": "r"}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "jt", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "fd", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "e"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 60}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 30}], "pre2": false}, "n_burn": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "pr", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "au", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "sc", "ty": "u%", "eng": false, "opts": null, "def": 45}, {"k": "ew", "ty": "n", "eng": false, "opts": null, "def": 8}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 15}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffb02e"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ff2a00"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "e"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 120}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_shatter": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 12}, {"k": "pr", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "au", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "rt", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "gp", "ty": "n", "eng": false, "opts": null, "def": 1.5}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "e"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 60}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_explode": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "bs", "ty": "n", "eng": false, "opts": null, "def": 24}, {"k": "pr", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "au", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "gr", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "e"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 90}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 40}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_neon": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "w", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "hu", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "fl", "ty": "u%", "eng": false, "opts": null, "def": 15}, {"k": "fi", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ff2bd6"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#22e4ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "e"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 170}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_holo": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "ln", "ty": "px", "eng": false, "opts": null, "def": 300}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "ch", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "fl", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "gl", "ty": "u%", "eng": false, "opts": null, "def": 25}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 130}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#5fe8ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 80}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_aura": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "rad", "ty": "n", "eng": false, "opts": null, "def": 55}, {"k": "pu", "ty": "u%", "eng": false, "opts": null, "def": 35}, {"k": "ns", "ty": "u%", "eng": false, "opts": null, "def": 65}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#fff1a8"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ff5a1f"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 110}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_sparks": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "dn", "ty": "n", "eng": false, "opts": null, "def": 24}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 1.6}, {"k": "gr", "ty": "u%", "eng": false, "opts": null, "def": 90}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffb347"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 150}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 70}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_stardust": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "dn", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 14}, {"k": "tw", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 150}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 130}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 45}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_extrude": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "dp", "ty": "n", "eng": false, "opts": null, "def": 40}, {"k": "an", "ty": "deg", "eng": false, "opts": null, "def": 225}, {"k": "rs", "ty": "u%", "eng": false, "opts": null, "def": 0}, {"k": "sh", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#5a2a8a"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 30}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_shadow": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "ln", "ty": "n", "eng": false, "opts": null, "def": 160}, {"k": "an", "ty": "deg", "eng": false, "opts": null, "def": 315}, {"k": "fd", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "op", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#000000"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_scanner": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "pe", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "w", "ty": "n", "eng": false, "opts": null, "def": 6}, {"k": "gl", "ty": "u%", "eng": false, "opts": null, "def": 150}, {"k": "dir", "ty": "sel", "eng": false, "opts": ["d", "r"], "def": "d"}, {"k": "rv", "ty": "n", "eng": false, "opts": null, "def": 1}, {"k": "gd", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ff2a6d"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 120}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_rain": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 18}, {"k": "sz", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "bl", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "rf", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 20}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_matrix": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 90}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "tr", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "gm", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "bg", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#39ff7a"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 110}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_ripple": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "cx", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "cy", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "fr", "ty": "n", "eng": false, "opts": null, "def": 18}, {"k": "am", "ty": "n", "eng": false, "opts": null, "def": 10}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "dm", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "hl", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 25}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_hex": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "n", "ty": "n", "eng": false, "opts": null, "def": 28}, {"k": "gp", "ty": "u%", "eng": false, "opts": null, "def": 12}, {"k": "pu", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "ol", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "lz", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#3ad2ff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 50}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_tiles": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "n", "ty": "px", "eng": false, "opts": null, "def": 8}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "wv", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "gp", "ty": "u%", "eng": false, "opts": null, "def": 6}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#1a1d24"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 30}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_blocks": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "am", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "bs", "ty": "n", "eng": false, "opts": null, "def": 40}, {"k": "fr", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "rgb", "ty": "n", "eng": false, "opts": null, "def": 8}, {"k": "cv", "ty": "u%", "eng": false, "opts": null, "def": 35}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 30}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_thermal": {"st": "", "cat": "notch", "diff": 1, "par": [{"k": "cn", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "ns", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "sc", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "bl", "ty": "u%", "eng": false, "opts": null, "def": 20}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 20}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}], "pre2": false}, "n_flow": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "sc", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "ln", "ty": "px", "eng": false, "opts": null, "def": 60}, {"k": "w", "ty": "u%", "eng": false, "opts": null, "def": 35}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 130}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "e"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 90}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_topo": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "n", "ty": "n", "eng": false, "opts": null, "def": 18}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "w", "ty": "u%", "eng": false, "opts": null, "def": 25}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 140}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#2fd6ff"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ff2fd6"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 70}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_halftone": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 14}, {"k": "an", "ty": "n", "eng": false, "opts": null, "def": 45}, {"k": "pu", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_mosaic": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 24}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "dn", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 130}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#00e5ff"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ff3df2"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 40}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_ants": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "w", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "dl", "ty": "n", "eng": false, "opts": null, "def": 24}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "gl", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ff2f5e"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 80}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_echo": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "fr", "ty": "n", "eng": false, "opts": null, "def": 6}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "rd", "ty": "n", "eng": false, "opts": null, "def": 120}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 130}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#3c6bff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 110}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_glitchobj": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "am", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "sl", "ty": "n", "eng": false, "opts": null, "def": 24}, {"k": "cs", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_electric": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "w", "ty": "n", "eng": false, "opts": null, "def": 2.5}, {"k": "ns", "ty": "u%", "eng": false, "opts": null, "def": 80}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "gl", "ty": "u%", "eng": false, "opts": null, "def": 150}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#9fdcff"}, {"k": "c2", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 160}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_rainbow": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "sc", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "sat", "ty": "u%", "eng": false, "opts": null, "def": 85}, {"k": "kp", "ty": "u%", "eng": false, "opts": null, "def": 60}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_chrome": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "dp", "ty": "u%", "eng": false, "opts": null, "def": 120}, {"k": "sh", "ty": "u%", "eng": false, "opts": null, "def": 140}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 50}, {"k": "bl", "ty": "n", "eng": false, "opts": null, "def": 3}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#cfd8e6"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_glitter": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "dn", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "sz", "ty": "n", "eng": false, "opts": null, "def": 4}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 100}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 180}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#fff3c4"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 150}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_sweep": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "an", "ty": "n", "eng": false, "opts": null, "def": 30}, {"k": "w", "ty": "u%", "eng": false, "opts": null, "def": 18}, {"k": "sp", "ty": "u%", "eng": false, "opts": null, "def": 70}, {"k": "br", "ty": "u%", "eng": false, "opts": null, "def": 150}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "c1", "ty": "color", "eng": false, "opts": null, "def": "#ffffff"}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "a"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 90}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}, "n_mirror": {"st": "", "cat": "notch", "diff": 0, "par": [{"k": "fl", "ty": "u%", "eng": false, "opts": null, "def": 75}, {"k": "ln", "ty": "u%", "eng": false, "opts": null, "def": 40}, {"k": "bl", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "op", "ty": "u%", "eng": false, "opts": null, "def": 45}, {"k": "src", "ty": "sel", "eng": false, "opts": ["l", "a", "c"], "def": "l"}, {"k": "th", "ty": "u%", "eng": false, "opts": null, "def": 30}, {"k": "m", "ty": "sel", "eng": false, "opts": ["a", "o", "e"], "def": "o"}, {"k": "gw", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "tl", "ty": "u%", "eng": true, "opts": null, "def": 0}, {"k": "kc", "ty": "u%", "eng": true, "opts": null, "def": 100}], "pre2": false}})FX";
}}
