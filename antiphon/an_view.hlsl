// A nave at night, and two choirs that face each other across it. Every singer holds a light, and it burns as brightly as they sing: Evensong's candles on the left,
// Throng's on the right, embers for the men and blue for the women. Nothing else lights the stone, except a window at the far end that glows with all of them.
#include "../parts/throng/shared/layout.hlsli"
#define MOST 52
struct Lamp { float4 at, tint; };          // where (m), how loud; its colour, how big the flame is
cbuffer View : register (b0) { float4 eye, ahead, right, upward; float lens, time, frame; uint count; float all, turnE, turnT, spare; Lamp lamp[MOST]; };
RWStructuredBuffer<uint> canvas : register (u0);

float box (float3 p, float3 h) { const float3 q = abs (p) - h; return length (max (q, 0)) + min (max (q.x, max (q.y, q.z)), 0); }
// a pointed arch: two arcs that lean on each other. Below 0 inside. a: half the width, r: the arcs' radius
float arch (float2 p, float a, float r) { p.x = abs (p.x); return p.y < 0 ? p.x - a : length (p + float2 (r - a, 0)) - r; }
float near3 (float y, float every) { return y - every * round (y / every); }

float scene (float3 p)
{
    const float x = abs (p.x), bay = near3 (p.y - 1.6, 3.4); float d = p.z;                                             // the floor
    // pillars: a bundle of five shafts, on a foot, with a collar where the arch begins
    const float2 c = float2 (x - 3.7, bay); const float thick = 0.27 + 0.10 * smoothstep (0.55, 0.35, p.z) + 0.09 * exp (-pow ((p.z - 4.1) / 0.12, 2)); float shaft = length (c) - thick;
    const float2 s = abs (c); shaft = min (shaft, length (float2 (max (s.x, s.y), min (s.x, s.y)) - float2 (0.27, 0)) - thick * 0.42); d = min (d, shaft);
    // the wall above them, with an arch in every bay
    const float between = near3 (p.y + 0.1, 3.4), hole = arch (float2 (between, p.z - 4.1), 1.38, 2.3); d = min (d, max (abs (x - 3.7) - 0.24, max (-hole, 4.1 - p.z)));
    // a gallery of small ones higher up
    const float small = near3 (p.y, 0.85), open = arch (float2 (small, p.z - 7.9), 0.27, 0.42); d = max (d, -max (max (open, 7.1 - p.z), 3.62 - x) ) ;
    // the vault: ribs from pillar to pillar
    const float roof = -arch (float2 (p.x, p.z - 8.8), 3.62, 5.2); if (p.z > 8.8) { d = min (d, roof); d = min (d, max (roof - 0.16, abs (bay) - 0.10)); }
    d = min (d, 6.9 - x);                                                                                               // the outer walls of the aisles
    // the stalls, three steps of dark oak on either side
    const float along1 = abs (p.y - 5.0) - 4.6; d = min (d, max (along1, max (abs (x - 2.65) - 0.75, p.z - (0.32 + 0.26 * floor (clamp ((x - 1.9) / 0.5, 0, 2.99))))));
    d = min (d, max (along1, box (float3 (x - 1.86, 0, p.z - 0.55), float3 (0.05, 9, 0.42))));
    return min (d, 27 - p.y);
}
float3 slope (float3 p) { const float2 e = float2 (0.004, -0.004); return normalize (e.xyy * scene (p + e.xyy) + e.yyx * scene (p + e.yyx) + e.yxy * scene (p + e.yxy) + e.xxx * scene (p + e.xxx)); }

// the window at the far end: a rose, and three tall lights under it
float3 glass (float2 p)
{
    const float2 q = p - float2 (0, 8.0); const float r = length (q), a = atan2 (q.y, q.x); float3 col = 0; const float breath = 0.35 + 0.9 * all;
    if (r < 2.5)
    {
        const float n = r < 0.55 ? 6 : r < 1.5 ? 12 : 24, k = (a / TAU + 0.5) * n, f = abs (frac (k) - 0.5) * 2; const uint id = (uint) floor (k) + (r < 0.55 ? 0 : r < 1.5 ? 40 : 90);
        const float edge = min (min (abs (r - 0.55), abs (r - 1.5)), 2.5 - r), lead = smoothstep (0.02, 0.07, edge) * smoothstep (0.02, 0.07, (1 - f) * r * TAU / n * 0.5); const float petal = r < 1.5 ? 1 : smoothstep (0.0, 0.05, 0.36 - length (float2 ((frac (k) - 0.5) * r * TAU / n, r - 1.98)));
        const float3 tint = rnd (id) < 0.4 ? float3 (0.12, 0.25, 0.95) : rnd (id + 7) < 0.45 ? float3 (0.95, 0.16, 0.12) : rnd (id + 9) < 0.5 ? float3 (1, 0.62, 0.16) : float3 (0.12, 0.6, 0.5);
        col = tint * lead * petal * (0.65 + 0.35 * sin (time * 0.7 + (float) id * 1.9)) * breath;
    }
    [unroll] for (int k = -1; k <= 1; ++k)
    {
        const float in1 = -arch (float2 (p.x - 1.35 * (float) k, p.y - 4.2), 0.5, 0.9); if (p.y > 1.7 && in1 > 0)
        {
            const float2 g = float2 ((p.x - 1.35 * (float) k) * 4, p.y * 3.1); const uint id = hash ((uint) (int) floor (g.x + 40) * 97 + (uint) floor (g.y) * 31 + (uint) (k + 2)); const float2 f = abs (frac (g) - 0.5); const float lead = smoothstep (0.5, 0.42, max (f.x, f.y)) * smoothstep (0, 0.05, in1);
            col += lead * lerp (float3 (0.08, 0.16, 0.6), rnd (id) < 0.5 ? float3 (0.5, 0.08, 0.2) : float3 (0.6, 0.42, 0.12), rnd (id + 3) * 0.8) * breath * 0.8;
        }
    }
    return col;
}

// what the lights themselves look like along a line of sight, up to `far`
float3 flames (float3 from, float3 u, float far, float soft)
{
    float3 sum = 0;
    [loop] for (uint k = 0; k < count; ++k)
    {
        const Lamp l = lamp[k]; const float flick = 1 + 0.10 * sin (time * 11 + (float) k * 2.4) * sin (time * 7.3 + (float) k), tall = l.tint.w * (0.55 + 0.75 * l.at.w) * flick;
        const float t = dot (l.at.xyz - from, u); if (t < 0.05 || t > far + 0.05) continue; float3 o = from + u * t - l.at.xyz; const float r2 = dot (o, o) + soft * t * t;
        const float side1 = dot (o.xy, o.xy), up = o.z / tall; const float width = 0.017 * l.tint.w * 10 * (1 - 0.55 * saturate (up)); const float body = exp (-(side1 / (width * width + soft * t * t) + up * up * 1.6));
        sum += lerp (l.tint.xyz, float3 (1, 0.9, 0.72), 0.55) * body * (0.35 + 2.4 * l.at.w) + l.tint.xyz * l.at.w * 0.0035 / (r2 + 0.0022);
        // the candle under it
        const float top = l.at.z - tall * 0.9, v2 = 1 - u.z * u.z, s1 = dot (l.at.xy - from.xy, u.xy) / max (v2, 1e-4); const float3 q = from + u * s1; if (s1 > 0.05 && s1 < far + 0.05 && q.z < top && q.z > top - 0.24) { const float dist = length (q.xy - l.at.xy), wax = smoothstep (0.016, 0.011, dist); sum += wax * float3 (0.62, 0.55, 0.42) * (0.02 + 0.5 * l.at.w * exp (-(top - q.z) * 9)); }
    }
    return sum;
}
float3 lit (float3 p, float3 n)
{
    float3 sum = 0; [loop] for (uint k = 0; k < count; ++k) { const Lamp l = lamp[k]; const float3 o = l.at.xyz + float3 (0, 0, 0.04) - p; const float d2 = dot (o, o) + 0.05; sum += l.tint.xyz * l.at.w * (0.25 + 0.75 * saturate (dot (n, o) / sqrt (d2))) / d2; }
    return sum;
}

[numthreads (8, 8, 1)]
void main (uint3 id : SV_DispatchThreadID)
{
    const uint2 px = uint2 (id.x, id.y + n0); if (px.x >= n2 || id.y >= n1) return;
    const float2 uv = (float2 (px) + 0.5 - 0.5 * float2 (n2, n3)) / n3; const float3 u = normalize (ahead.xyz * lens + right.xyz * uv.x - upward.xyz * uv.y), e = eye.xyz; const float dither = rnd (px.x + px.y * 4099 + (uint) frame * 77711);
    float t = 0.05; [loop] for (int i = 0; i < 90; ++i) { const float d = scene (e + u * t); if (d < 0.0012 * t || t > 40) break; t += d * 0.92; }
    const float3 p = e + u * t, n = slope (p); float3 col = 0;
    const bool pane = p.y > 26.9; if (pane) col = glass (float2 (p.x, p.z)) * 1.5;
    float3 stone = float3 (0.42, 0.39, 0.36); const bool floor1 = p.z < 0.01, oak = ! floor1 && abs (p.y - 5.0) < 4.62 && abs (p.x) < 3.42 && p.z < 1.0;
    if (floor1) { const float2 g = p.xy * 1.25; const uint2 q = (uint2) (int2) floor (g + 100); const float2 f = abs (frac (g) - 0.5); stone = ((q.x + q.y) & 1 ? float3 (0.30, 0.28, 0.27) : float3 (0.13, 0.125, 0.135)) * (0.8 + 0.4 * rnd (q.x * 131 + q.y)) * smoothstep (0.5, 0.485, max (f.x, f.y)); }
    else if (oak) stone = float3 (0.20, 0.11, 0.055) * (0.8 + 0.2 * sin (p.z * 90 + 3 * sin (p.y * 5)));
    else { const float2 g = float2 (abs (n.y) > 0.6 ? p.x : p.y, p.z * 2.2); const float row = floor (g.y); const float2 q = float2 (g.x * 1.1 + 0.5 * fmod (row, 2), g.y), f = abs (frac (q) - 0.5); stone *= (0.86 + 0.22 * rnd ((uint) (int) floor (q.x + 200) * 57 + (uint) (row + 50))) * lerp (0.72, 1, smoothstep (0.5, 0.47, max (f.x, f.y))); }
    const float fade = exp (-t * 0.035), close1 = saturate (scene (p + n * 0.25) * 4);          // corners stay dark
    if (! pane) col += stone * (lit (p, n) * 0.95 + float3 (0.020, 0.028, 0.055) * (0.35 + 0.65 * saturate (n.z * 0.5 + 0.5)) + float3 (0.06, 0.07, 0.16) * (0.15 + all) * saturate (n.y * -1 + 0.25) * saturate (1 - (27 - p.y) / 24)) * (0.35 + 0.65 * close1);
    if (floor1)          // worn smooth by a few hundred years of feet
    {
        const float3 v = reflect (u, float3 (0, 0, 1)); const float shine = 0.10 + 0.55 * pow (1 - saturate (-u.z), 4); const float s = v.y > 0.01 ? (27 - p.y) / v.y : 1e3; const float3 w = p + v * s; const float wob = 0.0016;
        col += shine * (flames (p, v, 30, wob) + (abs (w.x) < 3.4 && s < 60 ? glass (float2 (w.x, w.z) + 0.03 * sin (p.xy * float2 (31, 17))) : 0));
    }
    // air: thick with smoke, and light hangs in it
    col = col * fade + (1 - fade) * float3 (0.007, 0.009, 0.022) * (1 + 1.2 * all); col += flames (e, u, t, 0.0000006);
    { const float2 o = uv - float2 (0, -0.10); col += float3 (0.10, 0.10, 0.22) * all * 0.11 * exp (-dot (o, o) * 20); }
    col *= 1 - 0.55 * dot (uv * float2 (0.8, 1.1), uv * float2 (0.8, 1.1)); col = 1 - exp (-col * 1.7); col = pow (saturate (col), 1 / 2.2) + (dither - 0.5) / 255;
    const uint3 q = (uint3) (saturate (col) * 255 + 0.5); canvas[px.y * n2 + px.x] = 0xff000000u | q.x << 16 | q.y << 8 | q.z;
}
