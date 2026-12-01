#ifndef TL_SW_H
#define TL_SW_H

#include "math3d.h"

#define SW_MAX_LIGHTS 8

struct SWLight {
    Vec4 position;   /* eye space, w=0 directional, w=1 positional */
    Vec4 ambient;
    Vec4 diffuse;
    Vec4 specular;
    Vec4 spotDir;    /* eye space, normalized xyz */
    float spotExp;
    float spotCutoff; /* degrees, 180 = no spot */
    float att0, att1, att2;
    bool enabled;
};

struct SWMaterial {
    Vec4 ambient;
    Vec4 diffuse;
    Vec4 specular;
    Vec4 emission;
    float shininess;
};

struct SWFog {
    bool enabled;
    int mode;        /* 0 linear, 1 exp, 2 exp2 */
    Vec4 color;
    float start, end, density;
};

struct SWConfig {
    bool lighting;
    bool specular;
    bool twoSided;
    bool localViewer;
    int lightCount;
    bool fog;        /* fog enabled overall */
    bool fogSW;      /* true: blend fog into vertex color; false: leave to GL */
    bool texture;
    bool texMatrixEnabled;
    SWMaterial material;
    SWLight lights[SW_MAX_LIGHTS];
    SWFog fogParams;
    Mat4 texMatrix;
    Vec4 globalAmbient;
};

struct SWClipVertex {
    Vec4 pos;        /* position in the clipping space (object, eye or clip) */
    Vec4 eye;        /* eye-space position */
    Vec3 normal;     /* normal in the clipping space (object or eye) */
    Vec4 color;      /* lit or base color */
    float u, v;
};

Vec4 swLightVertex(const SWConfig& cfg, const Vec4& eyePos, const Vec3& eyeNormal, const Vec4& baseColor);
float swFogFactor(const SWConfig& cfg, const Vec4& eyePos);
Vec4 swApplyFog(const Vec4& color, float factor, const SWConfig& cfg);
void swTexCoord(const SWConfig& cfg, float u, float v, float& outU, float& outV);

void swGetClipPlanes(Vec4 planes[6]);
void swTransformPlanes(const Mat4& m, const Vec4 in[6], Vec4 out[6]);
int swClipTriangle(const SWClipVertex in[3], const Vec4 planes[6], SWClipVertex out[16]);

#endif
