 

static float fx_sin(float x);
static float fx_cos(float x) { return fx_sin(x + 1.5707963f); }
static float fx_sin(float x) {       
    float y; const float tp = 6.2831853f;
    x -= tp * (float)(int)(x / tp); if (x > 3.1415926f) x -= tp; if (x < -3.1415926f) x += tp;
    y = 1.2732395f * x - 0.4052847f * x * (x < 0.f ? -x : x);
    return 0.225f * (y * (y < 0.f ? -y : y) - y) + y;
}
#define MAX_HAZE 4u

#define HZ_MAX_CLOUD 24u
typedef struct { U32 sys; float at, stopAt, killAt, rate; Vec3 p; int state; } HzCloud;       
typedef struct {
    int on; U32 t0, lastMs, rnd, nEmit; float T0, T1, S, H, R, life, due[5], windX, windY, tone; Vec3 c, emit[48];
    HzCloud cl[HZ_MAX_CLOUD]; U32 nCl;
} Haze;
static Haze g_haze[MAX_HAZE];
static U32 g_hazeParticles;       
static float hz_rnd(Haze* h) { h->rnd = h->rnd * 1664525u + 1013904223u; return (float)((h->rnd >> 8) & 0xFFFFu) / 65535.f; }
static void hz_puff(Haze* h, Vec3 p, Vec3 v, float shade, float alpha, float size, float life) {
    float rgba[4], k = (0.9f + 0.2f * hz_rnd(h)) * shade;
    rgba[0] = 0.60f * k * h->tone; rgba[1] = 0.57f * k; rgba[2] = 0.52f * k / h->tone; rgba[3] = alpha;
    if (rgba[0] > 1.f) rgba[0] = 1.f; if (rgba[2] > 1.f) rgba[2] = 1.f;
    if (size > 8.f) size = 8.f; if (life > 4.5f) life = 4.5f;       
    game_fx_smoke(&p, &v, rgba, size, life); g_hazeParticles++;
}
 
static Vec3 hz_rim(Haze* h, float* ox, float* oy) {
    Vec3 e = h->emit[(U32)(hz_rnd(h) * (float)h->nEmit) % h->nEmit]; float dx = e.x - h->c.x, dy = e.y - h->c.y, l = gm_sqrt(dx * dx + dy * dy);
    if (l < 0.5f) { float a = 6.2831853f * hz_rnd(h); dx = fx_cos(a); dy = fx_sin(a); l = 1.f; }
    *ox = dx / l; *oy = dy / l;
    return e;
}
static void hz_cloud(Haze* h, Vec3 p, float at, float feed, float rate) {
    HzCloud* c; if (h->nCl >= HZ_MAX_CLOUD) return;
    c = &h->cl[h->nCl++]; c->sys = 0; c->p = p; c->at = at; c->stopAt = at + feed; c->killAt = at + feed + 5.f; c->rate = rate > 4.5f ? 4.5f : (rate < 2.f ? 2.f : rate); c->state = 0;
}
static void hz_plan_clouds(Haze* h) {
    float S = h->S, T = h->T1; U32 n, i, k;
     
    n = (U32)(4.f + 3.f * S); if (n > 8u) n = 8u; if (n > h->nEmit) n = h->nEmit;
    for (i = 0; i < n; i++) { Vec3 p = h->emit[(i * h->nEmit) / n]; p.z += 0.8f; hz_cloud(h, p, 0.f, T + 3.f, 3.f + 0.5f * S); }
     
    if (h->H > 9.f) { n = (U32)(2.f + 2.f * S); if (n > 4u) n = 4u; for (i = 0; i < n; i++) { Vec3 p = h->emit[((2u * i + 1u) * h->nEmit) / (2u * n)]; p.x += 0.3f * (h->c.x - p.x); p.y += 0.3f * (h->c.y - p.y); p.z += 0.3f * h->H; hz_cloud(h, p, h->T0, T - h->T0 + 2.f, 3.f + 0.5f * S); } }
     
    for (k = 0; k < 2u; k++) { n = k ? 6u : 4u; for (i = 0; i < n; i++) {
        float a = 6.2831853f * ((float)i + 0.5f * (float)k) / (float)n, rr = h->R + (k ? 14.f + 6.f * S : 5.f); Vec3 p; p.x = h->c.x + rr * fx_cos(a); p.y = h->c.y + rr * fx_sin(a); p.z = h->c.z + 1.f;
        hz_cloud(h, p, T + 0.6f * (float)k, 2.5f + 1.5f * S, 4.5f); } }
     
    for (i = 0; i < 2u; i++) { Vec3 p = h->c; p.x += (i ? 0.4f : -0.4f) * h->R; p.z += 1.5f; hz_cloud(h, p, T + 4.f, h->life - T - 10.f, 2.f); }
}
static void hz_clouds_tick(Haze* h, float ts) {
    U32 i; for (i = 0; i < h->nCl; i++) { HzCloud* c = &h->cl[i];
        if (c->state == 0 && ts >= c->at) { c->sys = game_fx_cloud(&c->p, c->rate, 2.f); c->state = c->sys ? 1 : 3; }
        if (c->state == 1 && ts >= c->stopAt) { game_fx_cloud_rate(c->sys, 0.f); c->state = 2; }
        if ((c->state == 1 || c->state == 2) && ts >= c->killAt) { game_fx_cloud_kill(c->sys); c->state = 3; } }
}
static void hz_clouds_off(Haze* h) { U32 i; for (i = 0; i < h->nCl; i++) if (h->cl[i].state == 1 || h->cl[i].state == 2) { game_fx_cloud_kill(h->cl[i].sys); h->cl[i].state = 3; } h->nCl = 0; }
static void haze_start(const Anim* a, U32 now, U32 seed) {
    Haze* h = 0; U32 i;
    if (!a->nEmit) return;
    for (i = 0; i < MAX_HAZE && !h; i++) if (!g_haze[i].on) h = &g_haze[i];
    if (!h) { h = &g_haze[0]; for (i = 1; i < MAX_HAZE; i++) if (g_haze[i].t0 < h->t0) h = &g_haze[i]; }       
    hz_clouds_off(h);
    memset(h, 0, sizeof(*h));
    h->on = 1; h->t0 = h->lastMs = now; h->rnd = seed * 2654435761u + 12345u; h->S = a->size; h->H = a->height < 4.f ? 4.f : a->height; h->c = a->centre;
    h->T0 = COLLAPSE_HOLD; h->T1 = COLLAPSE_HOLD + gm_sqrt(2.f * (a->Dmax > 0.5f ? a->Dmax : 0.5f) / COLLAPSE_ACCEL);
    h->nEmit = a->nEmit; for (i = 0; i < a->nEmit; i++) h->emit[i] = a->emit[i];
    for (i = 0; i < a->nEmit; i++) { float dx = a->emit[i].x - h->c.x, dy = a->emit[i].y - h->c.y, d = gm_sqrt(dx * dx + dy * dy); if (d > h->R) h->R = d; }
    if (h->R < 4.f) h->R = 4.f;
    h->life = h->T1 + 25.f + 10.f * h->S; if (h->life > 75.f) h->life = 75.f;
    hz_plan_clouds(h);
    { float w = 6.2831853f * hz_rnd(h), sp = 0.4f + 0.6f * hz_rnd(h); h->windX = sp * fx_cos(w); h->windY = sp * fx_sin(w); }
    h->tone = 0.95f + 0.12f * hz_rnd(h);       
    for (i = 0; i < h->nEmit; i += 2u) {       
        float ox, oy; Vec3 p = hz_rim(h, &ox, &oy), v; p.z += 0.5f + hz_rnd(h);
        v.x = ox * (0.8f + hz_rnd(h)); v.y = oy * (0.8f + hz_rnd(h)); v.z = 0.3f + 0.4f * hz_rnd(h);
        hz_puff(h, p, v, 0.9f, 0.5f, 2.f + hz_rnd(h), 1.2f + 0.6f * hz_rnd(h)); }
}
 
static void haze_rates(const Haze* h, float ts, float r[5]) {
    float S = h->S, u, fall = h->T1 - h->T0;
    r[0] = r[1] = r[2] = r[3] = r[4] = 0.f;
    if (ts < h->T0) { r[1] = 4.f + 4.f * S; return; }                          
    if (ts < h->T1) { u = (ts - h->T0) / (fall > 0.1f ? fall : 0.1f);
        r[0] = 14.f + 16.f * S;                                                 
        r[1] = (6.f + 10.f * S) * (0.3f + 0.7f * u);                            
        return; }
    u = ts - h->T1;
    if (u < 4.f) r[1] = (14.f + 18.f * S) * (1.f - u / 4.f);                  
    if (u < 8.f) r[3] = (3.f + 4.f * S) * (1.f - u / 8.f);                     
    r[4] = (2.f + 2.f * S) * (1.f - u / (h->life - h->T1));                     
}
static void haze_tick_one(Haze* h, U32 now) {
    float ts, dt, r[5], S = h->S, sc = 0.75f + 0.25f * S; U32 k, n;
    if (now < h->t0 || now + 300000u < h->t0) { hz_clouds_off(h); h->on = 0; return; }        
    ts = (float)(now - h->t0) / 1000.f; dt = (float)(now - h->lastMs) / 1000.f; h->lastMs = now;
    if (ts > h->life) { hz_clouds_off(h); h->on = 0; return; }
    hz_clouds_tick(h, ts);
    if (dt <= 0.f) return; if (dt > 0.25f) dt = 0.25f;
     
    if (ts >= h->T1 && ts - dt < h->T1) {
        n = (U32)(24.f + 22.f * S); if (n > 90u) n = 90u;
        for (k = 0; k < n; k++) { float ox, oy, sp; Vec3 p = hz_rim(h, &ox, &oy), v;
            float a = 6.2831853f * ((float)k + hz_rnd(h)) / (float)n, cx = fx_cos(a), cy = fx_sin(a);       
            ox = 0.5f * ox + 0.5f * cx; oy = 0.5f * oy + 0.5f * cy;
            sp = (6.f + 6.f * hz_rnd(h)) * sc;
            p.x = h->c.x + cx * h->R * (0.7f + 0.3f * hz_rnd(h)); p.y = h->c.y + cy * h->R * (0.7f + 0.3f * hz_rnd(h)); p.z = h->c.z + 0.8f + 2.f * hz_rnd(h);
            v.x = ox * sp; v.y = oy * sp; v.z = 0.3f + 0.8f * hz_rnd(h);
            hz_puff(h, p, v, 0.95f, 0.75f, (3.4f + 1.6f * hz_rnd(h)) * sc, 2.4f + 1.2f * hz_rnd(h)); }
        if (h->nEmit) for (k = 0; k < 10u; k++) { float ox, oy; Vec3 p = hz_rim(h, &ox, &oy); game_fx_debris(&p, 0xFF6E7378u, 0.07f + 0.02f * S, 6u + (U32)(3.f * S)); }
    }
    haze_rates(h, ts, r);
    for (k = 0; k < 5u; k++) {
        U32 i; h->due[k] += r[k] * dt; n = (U32)h->due[k]; h->due[k] -= (float)n; if (n > 12u) n = 12u;
        for (i = 0; i < n; i++) {
            float ox, oy, sp; Vec3 p = hz_rim(h, &ox, &oy), v;
            if (k == 0) {             
                float u = (ts - h->T0) / (h->T1 - h->T0 > 0.1f ? h->T1 - h->T0 : 0.1f), z = h->c.z + h->H * (1.f - u * u) * (0.85f + 0.15f * hz_rnd(h));
                sp = (3.f + 4.f * hz_rnd(h)) * sc; p.z = z; p.x += ox * 1.5f; p.y += oy * 1.5f;
                v.x = ox * sp + (hz_rnd(h) - 0.5f); v.y = oy * sp + (hz_rnd(h) - 0.5f); v.z = 0.5f + hz_rnd(h);
                hz_puff(h, p, v, 0.85f, 0.65f, (2.6f + 1.4f * hz_rnd(h)) * sc, 1.6f + 0.8f * hz_rnd(h));
            } else if (k == 1) {      
                sp = (ts < h->T0 ? 1.f : 3.f + 5.f * hz_rnd(h)) * sc; p.z += 0.6f + 1.5f * hz_rnd(h); p.x += ox; p.y += oy;
                v.x = ox * sp + (hz_rnd(h) - 0.5f); v.y = oy * sp + (hz_rnd(h) - 0.5f); v.z = 0.2f + 0.4f * hz_rnd(h);
                hz_puff(h, p, v, 0.95f, ts < h->T0 ? 0.45f : 0.7f, (ts < h->T0 ? 1.8f : 3.f + 1.5f * hz_rnd(h)) * sc, (ts < h->T0 ? 1.0f : 2.2f + 1.2f * hz_rnd(h)));
            } else if (k == 3) {      
                float a = 6.2831853f * hz_rnd(h), rr = h->R * gm_sqrt(hz_rnd(h));
                p.x = h->c.x + rr * fx_cos(a); p.y = h->c.y + rr * fx_sin(a); p.z = h->c.z + 1.f + 0.4f * h->H * hz_rnd(h);
                v.x = h->windX + (hz_rnd(h) - 0.5f); v.y = h->windY + (hz_rnd(h) - 0.5f); v.z = 1.2f + 1.5f * hz_rnd(h);
                hz_puff(h, p, v, 1.0f, 0.55f, (4.f + 2.f * hz_rnd(h)) * sc, 3.f + 1.5f * hz_rnd(h));
            } else if (k == 4) {      
                float a = 6.2831853f * hz_rnd(h), rr = (h->R + 10.f + 15.f * S) * gm_sqrt(hz_rnd(h)), fade = 1.f - (ts - h->T1) / (h->life - h->T1);
                p.x = h->c.x + rr * fx_cos(a); p.y = h->c.y + rr * fx_sin(a); p.z = h->c.z + 1.f + (3.f + 3.f * S) * hz_rnd(h);
                v.x = h->windX; v.y = h->windY; v.z = 0.1f + 0.2f * hz_rnd(h);
                hz_puff(h, p, v, 1.08f, 0.22f + 0.2f * fade, (5.f + 3.f * hz_rnd(h)) * sc, 3.5f + 1.5f * hz_rnd(h));
            }
        }
    }
}
static void haze_tick(U32 now) { U32 i; for (i = 0; i < MAX_HAZE; i++) if (g_haze[i].on) haze_tick_one(&g_haze[i], now); }
static void haze_reset(void) { U32 i; for (i = 0; i < MAX_HAZE; i++) hz_clouds_off(&g_haze[i]); memset(g_haze, 0, sizeof(g_haze)); }       
static int haze_any(void) { U32 i; for (i = 0; i < MAX_HAZE; i++) if (g_haze[i].on) return 1; return 0; }

static float shake_at(float S, float ts, float T0, float T1, float dist) {
    float reach = 35.f + 35.f * S, peak = 0.35f + 0.25f * S, f, e;
    if (peak > 1.2f) peak = 1.2f;
    if (dist >= reach) return 0.f;
    f = 1.f - dist / reach; f = f * f;
    if (ts < T0) e = 0.25f;
    else if (ts < T1) e = 0.55f + 0.35f * (ts - T0) / (T1 - T0 > 0.1f ? T1 - T0 : 0.1f);
    else if (ts < T1 + 0.4f) e = 1.3f;
    else if (ts < T1 + 3.f) e = 0.6f * (1.f - (ts - T1 - 0.4f) / 2.6f);
    else e = 0.f;
    return peak * e * f;
}

#define SND_RATE 22050u
#define SND_MAX_GRAIN 28u
typedef struct { U32 at, len; float amp, f, q, lp, bp, decay, env, panL, panR; } Grain;
typedef struct {
    int on; U32 idx, len, delay, rnd, nSnap; float T0, T1, S, gain, panL, panR, air;
    float rumbleA, br, r1, r2, rumbleAmp, grainRate, grainLo, grainHi, boomHz, boomPh, tail, groan, groanHz, groanPh, snapAt[6], due, oL, oR, hp;
    Grain g[SND_MAX_GRAIN];
} Voice;
static float snd_rnd(Voice* v) { v->rnd = v->rnd * 1664525u + 1013904223u; return (float)((v->rnd >> 8) & 0xFFFFu) / 65535.f; }
static float snd_exp(float x) {       
    float y; int k = 0;
    if (x < -30.f) return 0.f;
    while (x < -1.f) { x += 1.f; k++; }
    y = 1.f + x * (1.f + x * (0.5f + x * (0.16666667f + x * (0.041666667f + x * 0.0083333333f))));
    while (k--) y *= 0.36787944f;
    return y;
}
 
static void snd_voice_init(Voice* v, float S, float T0, float T1, float dist, float side, U32 seed) {
    float near_ = 25.f + 15.f * S;
    memset(v, 0, sizeof(*v));
    v->on = 1; v->rnd = seed * 747796405u + 2891336453u; v->S = S; v->T0 = T0; v->T1 = T1;
    v->tail = 2.f + 1.2f * S + 1.5f * snd_rnd(v);
    v->len = (U32)((T1 + 2.5f * v->tail) * (float)SND_RATE); if (v->len > 30u * SND_RATE) v->len = 30u * SND_RATE;
    v->delay = (U32)(dist / 340.f * (float)SND_RATE); if (v->delay > 2u * SND_RATE) v->delay = 2u * SND_RATE;
    v->gain = 1.f / (1.f + gm_sqrt(dist / near_) * dist / near_);       
    if (side < -1.f) side = -1.f; if (side > 1.f) side = 1.f;
    v->panL = gm_sqrt(0.5f * (1.f - 0.7f * side)); v->panR = gm_sqrt(0.5f * (1.f + 0.7f * side));
    { float fc = 7000.f / (1.f + dist / 120.f); v->air = 6.2831853f * fc / (float)SND_RATE; if (v->air > 1.f) v->air = 1.f; }       
     
    { float hz = (70.f + 50.f * snd_rnd(v)) / (0.8f + 0.2f * S); v->rumbleA = 6.2831853f * hz / (float)SND_RATE; }
    v->rumbleAmp = 2.4f + 1.2f * snd_rnd(v);
    v->grainRate = (18.f + 22.f * snd_rnd(v)) * (0.7f + 0.3f * S);
    v->grainLo = (180.f + 200.f * snd_rnd(v)) / (0.8f + 0.2f * S); v->grainHi = v->grainLo * (3.f + 4.f * snd_rnd(v));
    v->boomHz = 38.f + 22.f * snd_rnd(v) - 4.f * S; if (v->boomHz < 26.f) v->boomHz = 26.f;
    v->groan = snd_rnd(v) < 0.55f ? 0.10f + 0.10f * snd_rnd(v) : 0.f; v->groanHz = 70.f + 90.f * snd_rnd(v);
    v->nSnap = 2u + (U32)(4.f * snd_rnd(v)); if (v->nSnap > 6u) v->nSnap = 6u;
    { U32 i; for (i = 0; i < v->nSnap; i++) v->snapAt[i] = (T0 + 0.25f) * snd_rnd(v); }
}
static void snd_grain(Voice* v, U32 at, float amp, float lo, float hi, float ms) {
    U32 i; Grain* g = 0; float f, pan;
    for (i = 0; i < SND_MAX_GRAIN && !g; i++) if (!v->g[i].len) g = &v->g[i];
    if (!g) return;
    f = lo + (hi - lo) * snd_rnd(v) * snd_rnd(v);
    if (f > 2600.f) f = 2600.f;       
    g->at = at; g->len = (U32)(ms * 0.001f * (float)SND_RATE * (0.6f + 0.8f * snd_rnd(v))) + 8u; g->amp = amp;
    g->f = 2.f * fx_sin(3.1415926f * f / (float)SND_RATE); g->q = 0.35f + 0.5f * snd_rnd(v); g->lp = g->bp = 0.f;
    g->decay = snd_exp(-5.f / (float)g->len); g->env = 1.f;
    pan = (snd_rnd(v) - 0.5f) * 0.6f; g->panL = 1.f - pan; g->panR = 1.f + pan;
}
 
static U32 snd_render(Voice* v, short* out, U32 n, float master) {
    U32 k, i, made = 0;
    for (k = 0; k < n; k++) {
        float L = 0.f, R = 0.f, w, t, e, x, rr, sum;
        if (v->idx >= v->delay + v->len) break;
        made++;
        if (v->idx < v->delay) { out[2 * k] = out[2 * k + 1] = 0; v->idx++; continue; }
        t = (float)(v->idx - v->delay) / (float)SND_RATE;
        w = 2.f * snd_rnd(v) - 1.f;
         
        if (((v->idx - v->delay) & 63u) == 0u) {
            float dt = 64.f / (float)SND_RATE, rate, a;
            if (t < v->T0) rate = 3.f;
            else if (t < v->T1) rate = v->grainRate * (0.35f + 0.65f * (t - v->T0) / (v->T1 - v->T0 > 0.1f ? v->T1 - v->T0 : 0.1f));
            else rate = v->grainRate * 1.6f * snd_exp(-(t - v->T1) / (0.5f * v->tail)) + 6.f * snd_exp(-(t - v->T1) / (1.5f * v->tail));
            v->due += rate * dt;
            while (v->due >= 1.f) { v->due -= 1.f; a = (0.25f + 0.75f * snd_rnd(v)) * (t > v->T1 + 0.5f ? 0.6f : 1.f);
                snd_grain(v, v->idx + (U32)(64.f * snd_rnd(v)), a, v->grainLo, v->grainHi, 40.f + 140.f * snd_rnd(v)); }
            for (i = 0; i < v->nSnap; i++) if (v->snapAt[i] >= 0.f && t >= v->snapAt[i]) { v->snapAt[i] = -1.f; snd_grain(v, v->idx, 1.4f, 1800.f, 5000.f, 12.f); snd_grain(v, v->idx + 30u, 0.8f, 400.f, 1200.f, 60.f); }
        }
         
        v->br = 0.996f * v->br + 0.06f * w;
        v->r1 += v->rumbleA * (v->br - v->r1); v->r2 += v->rumbleA * (v->r1 - v->r2);
        if (t < v->T0) e = 0.2f * t / (v->T0 > 0.05f ? v->T0 : 0.05f);
        else if (t < v->T1) { float u = (t - v->T0) / (v->T1 - v->T0 > 0.1f ? v->T1 - v->T0 : 0.1f); e = 0.3f + 0.7f * u; }
        else e = 1.25f * snd_exp(-(t - v->T1) / v->tail);
        rr = v->r2 * v->rumbleAmp * e;
         
        if (t >= v->T1 && t < v->T1 + 2.5f) { float u = t - v->T1, hz = v->boomHz * (1.f - 0.45f * u / 2.5f);
            v->boomPh += 6.2831853f * hz / (float)SND_RATE; if (v->boomPh > 6.2831853f) v->boomPh -= 6.2831853f;
            rr += 0.9f * fx_sin(v->boomPh) * snd_exp(-u / 0.45f) * (u < 0.02f ? u / 0.02f : 1.f); }
         
        if (v->groan > 0.f && t < v->T1) { float u = t / v->T1;
            v->groanPh += 6.2831853f * v->groanHz * (1.f + 0.03f * fx_sin(17.f * t) - 0.25f * u) / (float)SND_RATE; if (v->groanPh > 6.2831853f) v->groanPh -= 6.2831853f;
            x = fx_sin(v->groanPh); x = x * x * x;
            rr += v->groan * x * fx_sin(3.1415926f * u) * (0.6f + 0.4f * snd_rnd(v)); }
        L = rr; R = rr;
         
        for (i = 0; i < SND_MAX_GRAIN; i++) { Grain* g = &v->g[i]; float hp;
            if (!g->len || v->idx < g->at) continue;
            if (v->idx >= g->at + g->len) { g->len = 0; continue; }
            g->lp += g->f * g->bp; hp = w - g->lp - g->q * g->bp; g->bp += g->f * hp;
            if (!(g->bp > -50.f && g->bp < 50.f) || !(g->lp > -50.f && g->lp < 50.f)) { g->len = 0; continue; }       
            x = g->bp * g->amp * g->env; g->env *= g->decay;
            L += x * g->panL; R += x * g->panR; }
         
        v->oL += v->air * (L - v->oL); v->oR += v->air * (R - v->oR);
        sum = master * v->gain;
        L = v->oL * sum * v->panL; R = v->oR * sum * v->panR;
        if (!(L > -1e6f && L < 1e6f) || !(R > -1e6f && R < 1e6f)) {       
            v->idx = v->delay + v->len; for (i = k; i < n; i++) { out[2 * i] = out[2 * i + 1] = 0; } return made > 0u ? made : 1u; }
        L = L / (1.f + (L < 0.f ? -L : L)); R = R / (1.f + (R < 0.f ? -R : R));       
        out[2 * k] = (short)(L * 30000.f); out[2 * k + 1] = (short)(R * 30000.f);
        v->idx++;
    }
    if (v->idx >= v->delay + v->len) v->on = 0;
    return made;
}
