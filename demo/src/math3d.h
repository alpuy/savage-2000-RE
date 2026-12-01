#ifndef MATH3D_H
#define MATH3D_H

#include <math.h>

#define M3D_PI 3.14159265358979323846f
#define M3D_DEG2RAD (M3D_PI / 180.0f)

struct Vec3 { float x, y, z; };
struct Vec4 { float x, y, z, w; };
struct Mat4 { float m[16]; }; /* column-major, like OpenGL */

inline Vec3 v3(float x, float y, float z) { Vec3 r; r.x = x; r.y = y; r.z = z; return r; }
inline Vec4 v4(float x, float y, float z, float w) { Vec4 r; r.x = x; r.y = y; r.z = z; r.w = w; return r; }

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float ffabs(float v) { return (float)fabs((double)v); }
inline float fsqrt(float v) { return (float)sqrt((double)v); }

inline Vec3 v3add(const Vec3& a, const Vec3& b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline Vec3 v3sub(const Vec3& a, const Vec3& b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline Vec3 v3scale(const Vec3& a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
inline float v3dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 v3cross(const Vec3& a, const Vec3& b) {
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline float v3len(const Vec3& a) { return fsqrt(v3dot(a, a)); }
inline Vec3 v3norm(const Vec3& a) {
    float l = v3len(a);
    if (l > 1e-8f) return v3scale(a, 1.0f / l);
    return v3(0, 0, 0);
}
inline Vec3 v3lerp(const Vec3& a, const Vec3& b, float t) {
    return v3(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t));
}

inline Vec4 v4add(const Vec4& a, const Vec4& b) { return v4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
inline Vec4 v4sub(const Vec4& a, const Vec4& b) { return v4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
inline Vec4 v4scale(const Vec4& a, float s) { return v4(a.x * s, a.y * s, a.z * s, a.w * s); }
inline Vec4 v4mul(const Vec4& a, const Vec4& b) { return v4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }
inline float v4dot(const Vec4& a, const Vec4& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
inline Vec4 v4lerp(const Vec4& a, const Vec4& b, float t) {
    return v4(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t), lerpf(a.w, b.w, t));
}

inline Mat4 m4identity() {
    Mat4 r;
    int i;
    for (i = 0; i < 16; ++i) r.m[i] = 0.0f;
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

inline Mat4 m4mul(const Mat4& a, const Mat4& b) {
    Mat4 r;
    int c, row, k;
    for (c = 0; c < 4; ++c) {
        for (row = 0; row < 4; ++row) {
            float s = 0.0f;
            for (k = 0; k < 4; ++k) s += a.m[k * 4 + row] * b.m[c * 4 + k];
            r.m[c * 4 + row] = s;
        }
    }
    return r;
}

inline Mat4 m4transpose(const Mat4& a) {
    Mat4 r;
    int c, row;
    for (c = 0; c < 4; ++c)
        for (row = 0; row < 4; ++row)
            r.m[c * 4 + row] = a.m[row * 4 + c];
    return r;
}

inline Mat4 m4inverse(const Mat4& mat) {
    const float* m = mat.m;
    float inv[16];
    float det;
    Mat4 r;
    int i;

    inv[0] = m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
    inv[4] = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
    inv[8] = m[4]*m[9]*m[15] - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
    inv[12] = -m[4]*m[9]*m[14] + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
    inv[1] = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
    inv[5] = m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
    inv[9] = -m[0]*m[9]*m[15] + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
    inv[13] = m[0]*m[9]*m[14] - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
    inv[2] = m[1]*m[6]*m[15] - m[1]*m[7]*m[14] - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7] - m[13]*m[3]*m[6];
    inv[6] = -m[0]*m[6]*m[15] + m[0]*m[7]*m[14] + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7] + m[12]*m[3]*m[6];
    inv[10] = m[0]*m[5]*m[15] - m[0]*m[7]*m[13] - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7] - m[12]*m[3]*m[5];
    inv[14] = -m[0]*m[5]*m[14] + m[0]*m[6]*m[13] + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6] + m[12]*m[2]*m[5];
    inv[3] = -m[1]*m[6]*m[11] + m[1]*m[7]*m[10] + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7] + m[9]*m[3]*m[6];
    inv[7] = m[0]*m[6]*m[11] - m[0]*m[7]*m[10] - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7] - m[8]*m[3]*m[6];
    inv[11] = -m[0]*m[5]*m[11] + m[0]*m[7]*m[9] + m[4]*m[1]*m[11] - m[4]*m[3]*m[9] - m[8]*m[1]*m[7] + m[8]*m[3]*m[5];
    inv[15] = m[0]*m[5]*m[10] - m[0]*m[6]*m[9] - m[4]*m[1]*m[10] + m[4]*m[2]*m[9] + m[8]*m[1]*m[6] - m[8]*m[2]*m[5];

    det = m[0]*inv[0] + m[1]*inv[4] + m[2]*inv[8] + m[3]*inv[12];
    if (ffabs(det) < 1e-20f) return m4identity();
    det = 1.0f / det;
    for (i = 0; i < 16; ++i) r.m[i] = inv[i] * det;
    return r;
}

inline Vec4 m4mulv4(const Mat4& a, const Vec4& v) {
    Vec4 r;
    r.x = a.m[0]*v.x + a.m[4]*v.y + a.m[8]*v.z + a.m[12]*v.w;
    r.y = a.m[1]*v.x + a.m[5]*v.y + a.m[9]*v.z + a.m[13]*v.w;
    r.z = a.m[2]*v.x + a.m[6]*v.y + a.m[10]*v.z + a.m[14]*v.w;
    r.w = a.m[3]*v.x + a.m[7]*v.y + a.m[11]*v.z + a.m[15]*v.w;
    return r;
}

inline Vec3 m4mulpoint(const Mat4& a, const Vec3& p) {
    Vec4 v = m4mulv4(a, v4(p.x, p.y, p.z, 1.0f));
    if (ffabs(v.w) > 1e-20f) return v3(v.x / v.w, v.y / v.w, v.z / v.w);
    return v3(v.x, v.y, v.z);
}

inline Vec3 m4muldirection(const Mat4& a, const Vec3& p) {
    Vec4 v = m4mulv4(a, v4(p.x, p.y, p.z, 0.0f));
    return v3(v.x, v.y, v.z);
}

/* inverse-transpose, for normals */
inline Mat4 m4normalmatrix(const Mat4& a) {
    return m4transpose(m4inverse(a));
}

inline Mat4 m4translate(float x, float y, float z) {
    Mat4 r = m4identity();
    r.m[12] = x;
    r.m[13] = y;
    r.m[14] = z;
    return r;
}

inline Mat4 m4scale(float x, float y, float z) {
    Mat4 r = m4identity();
    r.m[0] = x;
    r.m[5] = y;
    r.m[10] = z;
    return r;
}

inline Mat4 m4rotatex(float a) {
    Mat4 r = m4identity();
    float s = (float)sin((double)a), c = (float)cos((double)a);
    r.m[5] = c;  r.m[6] = s;
    r.m[9] = -s; r.m[10] = c;
    return r;
}

inline Mat4 m4rotatey(float a) {
    Mat4 r = m4identity();
    float s = (float)sin((double)a), c = (float)cos((double)a);
    r.m[0] = c; r.m[2] = -s;
    r.m[8] = s; r.m[10] = c;
    return r;
}

inline Mat4 m4rotatez(float a) {
    Mat4 r = m4identity();
    float s = (float)sin((double)a), c = (float)cos((double)a);
    r.m[0] = c;  r.m[1] = s;
    r.m[4] = -s; r.m[5] = c;
    return r;
}

inline Mat4 m4perspective(float fovyDeg, float aspect, float znear, float zfar) {
    Mat4 r;
    float f = 1.0f / (float)tan((double)(fovyDeg * 0.5f * M3D_DEG2RAD));
    int i;
    for (i = 0; i < 16; ++i) r.m[i] = 0.0f;
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (zfar + znear) / (znear - zfar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zfar * znear) / (znear - zfar);
    return r;
}

inline Mat4 m4lookat(const Vec3& eye, const Vec3& center, const Vec3& up) {
    Vec3 f = v3norm(v3sub(center, eye));
    Vec3 s = v3norm(v3cross(f, up));
    Vec3 u = v3cross(s, f);
    Mat4 r = m4identity();
    r.m[0] = s.x; r.m[4] = s.y; r.m[8]  = s.z;
    r.m[1] = u.x; r.m[5] = u.y; r.m[9]  = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -v3dot(s, eye);
    r.m[13] = -v3dot(u, eye);
    r.m[14] = v3dot(f, eye);
    return r;
}

#endif
