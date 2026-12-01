#include "tl_sw.h"
#include <math.h>

static Vec4 clampColor(const Vec4& c) {
    Vec4 r;
    r.x = clampf(c.x, 0.0f, 1.0f);
    r.y = clampf(c.y, 0.0f, 1.0f);
    r.z = clampf(c.z, 0.0f, 1.0f);
    r.w = clampf(c.w, 0.0f, 1.0f);
    return r;
}

Vec4 swLightVertex(const SWConfig& cfg, const Vec4& eyePos, const Vec3& eyeNormal, const Vec4& baseColor) {
    Vec3 N, V, H;
    Vec4 ambientSum, diffuseSum, specSum;
    int i;

    if (!cfg.lighting) return baseColor;

    N = v3norm(eyeNormal);
    if (cfg.localViewer) {
        V = v3norm(v3(-eyePos.x, -eyePos.y, -eyePos.z));
    } else {
        V = v3(0.0f, 0.0f, 1.0f);
    }
    if (cfg.twoSided && v3dot(N, V) < 0.0f) N = v3scale(N, -1.0f);

    ambientSum = v4mul(cfg.material.ambient, cfg.globalAmbient);
    diffuseSum = v4(0.0f, 0.0f, 0.0f, 0.0f);
    specSum = v4(0.0f, 0.0f, 0.0f, 0.0f);

    for (i = 0; i < cfg.lightCount && i < SW_MAX_LIGHTS; ++i) {
        const SWLight& L = cfg.lights[i];
        Vec3 ldir;
        float att, spot, ndl, factor;
        if (!L.enabled) continue;

        att = 1.0f;
        spot = 1.0f;
        if (L.position.w < 0.5f) {
            ldir = v3norm(v3(L.position.x, L.position.y, L.position.z));
        } else {
            Vec3 d = v3(L.position.x - eyePos.x, L.position.y - eyePos.y, L.position.z - eyePos.z);
            float dist = v3len(d);
            if (dist > 1e-8f) ldir = v3scale(d, 1.0f / dist);
            else ldir = v3(0.0f, 0.0f, 1.0f);
            {
                float denom = L.att0 + L.att1 * dist + L.att2 * dist * dist;
                if (denom > 1e-8f) att = 1.0f / denom;
                else att = 0.0f;
            }
        }

        if (L.spotCutoff < 180.0f && L.spotCutoff > 0.0f) {
            Vec3 sd = v3norm(v3(L.spotDir.x, L.spotDir.y, L.spotDir.z));
            float cosAngle = v3dot(v3scale(ldir, -1.0f), sd);
            float cosCut = (float)cos((double)(L.spotCutoff * M3D_DEG2RAD));
            if (cosAngle < cosCut) continue;
            spot = (float)pow((double)cosAngle, (double)L.spotExp);
        }

        ndl = v3dot(N, ldir);
        if (ndl < 0.0f) ndl = 0.0f;
        factor = att * spot;

        ambientSum = v4add(ambientSum, v4mul(cfg.material.ambient, L.ambient));
        diffuseSum = v4add(diffuseSum, v4scale(v4mul(cfg.material.diffuse, L.diffuse), ndl * factor));

        if (cfg.specular && ndl > 0.0f && cfg.material.shininess > 0.0f) {
            float ndh, spec;
            H = v3norm(v3add(ldir, V));
            ndh = v3dot(N, H);
            if (ndh < 0.0f) ndh = 0.0f;
            spec = (float)pow((double)ndh, (double)cfg.material.shininess);
            specSum = v4add(specSum, v4scale(v4mul(cfg.material.specular, L.specular), spec * factor));
        }
    }

    {
        Vec4 c = v4add(cfg.material.emission, v4add(ambientSum, v4add(diffuseSum, specSum)));
        c.w = 1.0f;
        return clampColor(c);
    }
}

float swFogFactor(const SWConfig& cfg, const Vec4& eyePos) {
    float d, f;
    if (!cfg.fog || !cfg.fogParams.enabled) return 1.0f;
    d = ffabs(eyePos.z);
    if (cfg.fogParams.mode == 0) {
        float denom = cfg.fogParams.end - cfg.fogParams.start;
        if (ffabs(denom) < 1e-8f) return 1.0f;
        f = (cfg.fogParams.end - d) / denom;
    } else if (cfg.fogParams.mode == 1) {
        f = (float)exp((double)(-cfg.fogParams.density * d));
    } else {
        float x = cfg.fogParams.density * d;
        f = (float)exp((double)(-x * x));
    }
    return clampf(f, 0.0f, 1.0f);
}

Vec4 swApplyFog(const Vec4& color, float factor, const SWConfig& cfg) {
    Vec4 r;
    if (!cfg.fogSW) return color;
    r.x = color.x * factor + cfg.fogParams.color.x * (1.0f - factor);
    r.y = color.y * factor + cfg.fogParams.color.y * (1.0f - factor);
    r.z = color.z * factor + cfg.fogParams.color.z * (1.0f - factor);
    r.w = color.w;
    return r;
}

void swTexCoord(const SWConfig& cfg, float u, float v, float& outU, float& outV) {
    if (!cfg.texMatrixEnabled) {
        outU = u;
        outV = v;
        return;
    }
    {
        Vec4 tc = m4mulv4(cfg.texMatrix, v4(u, v, 0.0f, 1.0f));
        if (ffabs(tc.w) > 1e-8f) {
            outU = tc.x / tc.w;
            outV = tc.y / tc.w;
        } else {
            outU = tc.x;
            outV = tc.y;
        }
    }
}

void swGetClipPlanes(Vec4 planes[6]) {
    planes[0] = v4( 1.0f,  0.0f,  0.0f, 1.0f); /* x >= -w */
    planes[1] = v4(-1.0f,  0.0f,  0.0f, 1.0f); /* x <=  w */
    planes[2] = v4( 0.0f,  1.0f,  0.0f, 1.0f); /* y >= -w */
    planes[3] = v4( 0.0f, -1.0f,  0.0f, 1.0f); /* y <=  w */
    planes[4] = v4( 0.0f,  0.0f,  1.0f, 1.0f); /* z >= -w */
    planes[5] = v4( 0.0f,  0.0f, -1.0f, 1.0f); /* z <=  w */
}

void swTransformPlanes(const Mat4& m, const Vec4 in[6], Vec4 out[6]) {
    Mat4 t = m4transpose(m);
    int i;
    for (i = 0; i < 6; ++i) out[i] = m4mulv4(t, in[i]);
}

static SWClipVertex lerpClip(const SWClipVertex& a, const SWClipVertex& b, float t) {
    SWClipVertex r;
    r.pos = v4lerp(a.pos, b.pos, t);
    r.eye = v4lerp(a.eye, b.eye, t);
    r.normal = v3lerp(a.normal, b.normal, t);
    r.color = v4lerp(a.color, b.color, t);
    r.u = lerpf(a.u, b.u, t);
    r.v = lerpf(a.v, b.v, t);
    return r;
}

static int clipPoly(const SWClipVertex* in, int n, const Vec4& p, SWClipVertex* out) {
    int i, m = 0;
    for (i = 0; i < n; ++i) {
        const SWClipVertex& a = in[i];
        const SWClipVertex& b = in[(i + 1) % n];
        float da = v4dot(p, a.pos);
        float db = v4dot(p, b.pos);
        bool ina = (da >= 0.0f);
        bool inb = (db >= 0.0f);
        if (ina) out[m++] = a;
        if (ina != inb) {
            float denom = da - db;
            float t = (ffabs(denom) > 1e-20f) ? (da / denom) : 0.0f;
            out[m++] = lerpClip(a, b, t);
        }
    }
    return m;
}

int swClipTriangle(const SWClipVertex in[3], const Vec4 planes[6], SWClipVertex out[16]) {
    SWClipVertex bufA[16], bufB[16];
    int n = 3, i, j;
    for (i = 0; i < 3; ++i) bufA[i] = in[i];
    for (i = 0; i < 6; ++i) {
        int m;
        if (n < 3) break;
        m = clipPoly(bufA, n, planes[i], bufB);
        for (j = 0; j < m; ++j) bufA[j] = bufB[j];
        n = m;
    }
    for (i = 0; i < n; ++i) out[i] = bufA[i];
    return n;
}
