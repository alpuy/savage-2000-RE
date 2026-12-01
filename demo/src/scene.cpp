#include "scene.h"
#include <windows.h>
#include <GL/gl.h>
#include <math.h>

static const MeshVertex cubeVerts[24] = {
    /* +Z */
    { { -0.5f, -0.5f,  0.5f }, { 0, 0, 1 }, 0, 0 },
    { {  0.5f, -0.5f,  0.5f }, { 0, 0, 1 }, 1, 0 },
    { {  0.5f,  0.5f,  0.5f }, { 0, 0, 1 }, 1, 1 },
    { { -0.5f,  0.5f,  0.5f }, { 0, 0, 1 }, 0, 1 },
    /* -Z */
    { {  0.5f, -0.5f, -0.5f }, { 0, 0, -1 }, 0, 0 },
    { { -0.5f, -0.5f, -0.5f }, { 0, 0, -1 }, 1, 0 },
    { { -0.5f,  0.5f, -0.5f }, { 0, 0, -1 }, 1, 1 },
    { {  0.5f,  0.5f, -0.5f }, { 0, 0, -1 }, 0, 1 },
    /* +X */
    { {  0.5f, -0.5f,  0.5f }, { 1, 0, 0 }, 0, 0 },
    { {  0.5f, -0.5f, -0.5f }, { 1, 0, 0 }, 1, 0 },
    { {  0.5f,  0.5f, -0.5f }, { 1, 0, 0 }, 1, 1 },
    { {  0.5f,  0.5f,  0.5f }, { 1, 0, 0 }, 0, 1 },
    /* -X */
    { { -0.5f, -0.5f, -0.5f }, { -1, 0, 0 }, 0, 0 },
    { { -0.5f, -0.5f,  0.5f }, { -1, 0, 0 }, 1, 0 },
    { { -0.5f,  0.5f,  0.5f }, { -1, 0, 0 }, 1, 1 },
    { { -0.5f,  0.5f, -0.5f }, { -1, 0, 0 }, 0, 1 },
    /* +Y */
    { { -0.5f,  0.5f,  0.5f }, { 0, 1, 0 }, 0, 0 },
    { {  0.5f,  0.5f,  0.5f }, { 0, 1, 0 }, 1, 0 },
    { {  0.5f,  0.5f, -0.5f }, { 0, 1, 0 }, 1, 1 },
    { { -0.5f,  0.5f, -0.5f }, { 0, 1, 0 }, 0, 1 },
    /* -Y */
    { { -0.5f, -0.5f, -0.5f }, { 0, -1, 0 }, 0, 0 },
    { {  0.5f, -0.5f, -0.5f }, { 0, -1, 0 }, 1, 0 },
    { {  0.5f, -0.5f,  0.5f }, { 0, -1, 0 }, 1, 1 },
    { { -0.5f, -0.5f,  0.5f }, { 0, -1, 0 }, 0, 1 }
};

static const unsigned short cubeIndices[36] = {
     0,  1,  2,   0,  2,  3,
     4,  5,  6,   4,  6,  7,
     8,  9, 10,   8, 10, 11,
    12, 13, 14,  12, 14, 15,
    16, 17, 18,  16, 18, 19,
    20, 21, 22,  20, 22, 23
};

static const MeshVertex planeVerts[4] = {
    { { -1.0f, 0.0f, -1.0f }, { 0, 1, 0 }, 0, 0 },
    { {  1.0f, 0.0f, -1.0f }, { 0, 1, 0 }, 4, 0 },
    { {  1.0f, 0.0f,  1.0f }, { 0, 1, 0 }, 4, 4 },
    { { -1.0f, 0.0f,  1.0f }, { 0, 1, 0 }, 0, 4 }
};

static const unsigned short planeIndices[6] = { 0, 2, 1, 0, 3, 2 };

static MeshVertex triVerts[3] = {
    { { -4.0f, 0.0f,  8.5f }, { 0, 0, 1 }, 0, 0 },
    { {  4.0f, 0.0f,  8.5f }, { 0, 0, 1 }, 0, 0 },
    { {  0.0f, 4.0f, 10.0f }, { 0, 0, 1 }, 0, 0 }
};

static const unsigned short triIndices[3] = { 0, 1, 2 };

static const Vec4 palette[8] = {
    { 0.90f, 0.35f, 0.30f, 1.0f },
    { 0.30f, 0.80f, 0.40f, 1.0f },
    { 0.30f, 0.50f, 0.95f, 1.0f },
    { 0.95f, 0.80f, 0.25f, 1.0f },
    { 0.85f, 0.35f, 0.85f, 1.0f },
    { 0.25f, 0.85f, 0.85f, 1.0f },
    { 0.95f, 0.55f, 0.20f, 1.0f },
    { 0.85f, 0.85f, 0.85f, 1.0f }
};

/* Triangle placed just in front of the camera so that it always crosses the near
   plane. A and B are in front; C is between the eye and the near plane. It is
   unlit, so clipping is easy to see in isolation. */
static void updateClipTestTriangle(const Scene& scene) {
    Vec3 s = v3(scene.view.m[0], scene.view.m[4], scene.view.m[8]);
    Vec3 u = v3(scene.view.m[1], scene.view.m[5], scene.view.m[9]);
    Vec3 f = v3(-scene.view.m[2], -scene.view.m[6], -scene.view.m[10]);
    Vec3 a = v3add(scene.eye, v3add(v3scale(f, 3.5f), v3add(v3scale(s, -0.80f), v3scale(u, -0.60f))));
    Vec3 b = v3add(scene.eye, v3add(v3scale(f, 3.5f), v3add(v3scale(s,  0.80f), v3scale(u, -0.60f))));
    /* C is between the eye and the near plane. The near-plane intersection is
       a small visible tip, not a huge red sheet covering the cube. */
    Vec3 c = v3add(scene.eye, v3scale(f, 0.05f));
    Vec3 n = v3norm(v3cross(v3sub(b, a), v3sub(c, a)));
    if (v3dot(n, n) < 1e-8f) n = v3(0, 0, 1);
    triVerts[0].pos = a; triVerts[0].normal = n; triVerts[0].u = 0; triVerts[0].v = 0;
    triVerts[1].pos = b; triVerts[1].normal = n; triVerts[1].u = 0; triVerts[1].v = 0;
    triVerts[2].pos = c; triVerts[2].normal = n; triVerts[2].u = 0; triVerts[2].v = 0;
}

static void addInstance(Scene& scene, const Mat4& model, const Vec4& color, float shininess,
                        bool textured, bool unlit, bool clipTest, bool ground) {
    if (scene.instanceCount >= MAX_INSTANCES) return;
    Instance& inst = scene.instances[scene.instanceCount++];
    inst.model = model;
    inst.color = color;
    inst.shininess = shininess;
    inst.textured = textured;
    inst.unlit = unlit;
    inst.clipTest = clipTest;
    inst.ground = ground;
}

void sceneInit(Scene& scene, int width, int height) {
    int i;
    scene.cubeMesh.vertexCount = 24;
    scene.cubeMesh.indexCount = 36;
    scene.cubeMesh.vertices = cubeVerts;
    scene.cubeMesh.indices = cubeIndices;
    scene.planeMesh.vertexCount = 4;
    scene.planeMesh.indexCount = 6;
    scene.planeMesh.vertices = planeVerts;
    scene.planeMesh.indices = planeIndices;
    scene.triMesh.vertexCount = 3;
    scene.triMesh.indexCount = 3;
    scene.triMesh.vertices = triVerts;
    scene.triMesh.indices = triIndices;
    scene.instanceCount = 0;
    scene.width = width;
    scene.height = height;
    scene.fov = 60.0f;
    scene.aspect = (height > 0) ? ((float)width / (float)height) : 1.0f;
    scene.nearPlane = 0.1f;
    scene.farPlane = 120.0f;
    scene.center = v3(0, 0, 0);
    scene.up = v3(0, 1, 0);
    scene.eye = v3(0, 3.0f, 11.0f);
    scene.view = m4lookat(scene.eye, scene.center, scene.up);
    scene.proj = m4perspective(scene.fov, scene.aspect, scene.nearPlane, scene.farPlane);
    updateClipTestTriangle(scene);
    scene.globalAmbient = v4(0.15f, 0.15f, 0.18f, 1.0f);
    scene.fogColor = v4(0.08f, 0.08f, 0.16f, 1.0f);
    scene.fogMode = 0;
    scene.fogStart = 4.0f;
    scene.fogEnd = 20.0f;
    scene.fogDensity = 0.06f;
    scene.texMatrix = m4identity();
    scene.textureId = 0;
    scene.time = 0.0f;
    scene.lightCount = MAX_LIGHTS;

    scene.lights[0].position = v4(0.45f, 0.80f, 0.65f, 0.0f);
    scene.lights[0].ambient = v4(0.0f, 0.0f, 0.0f, 1.0f);
    scene.lights[0].diffuse = v4(0.85f, 0.85f, 0.85f, 1.0f);
    scene.lights[0].specular = v4(1.0f, 1.0f, 1.0f, 1.0f);
    scene.lights[0].spotDir = v4(0, -1, 0, 0);
    scene.lights[0].spotExp = 0.0f;
    scene.lights[0].spotCutoff = 180.0f;
    scene.lights[0].att0 = 1.0f;
    scene.lights[0].att1 = 0.0f;
    scene.lights[0].att2 = 0.0f;
    scene.lights[0].enabled = true;

    for (i = 1; i < MAX_LIGHTS; ++i) {
        Vec4 c = palette[i % 8];
        scene.lights[i].position = v4(3.0f, 1.5f, 0.0f, 1.0f);
        scene.lights[i].ambient = v4(c.x * 0.05f, c.y * 0.05f, c.z * 0.05f, 1.0f);
        scene.lights[i].diffuse = v4(c.x * 0.75f, c.y * 0.75f, c.z * 0.75f, 1.0f);
        scene.lights[i].specular = v4(c.x * 0.8f, c.y * 0.8f, c.z * 0.8f, 1.0f);
        scene.lights[i].spotDir = v4(0, -1, 0, 0);
        scene.lights[i].spotExp = 8.0f;
        scene.lights[i].spotCutoff = 180.0f;
        scene.lights[i].att0 = 1.0f;
        scene.lights[i].att1 = 0.15f;
        scene.lights[i].att2 = 0.04f;
        scene.lights[i].enabled = true;
    }
}

void sceneBuild(Scene& scene, float time, int gridSize, bool showGround, bool showClipTest) {
    int x, z, n;
    scene.instanceCount = 0;
    scene.time = time;

    {
        Mat4 model = m4mul(m4rotatey(time * 0.70f),
                     m4mul(m4rotatex(time * 0.45f),
                           m4scale(1.5f, 1.5f, 1.5f)));
        addInstance(scene, model, v4(1, 1, 1, 1), 48.0f, true, false, false, false);
    }

    n = gridSize;
    if (n < 0) n = 0;
    if (n > 9) n = 9;
    for (x = -n; x <= n; ++x) {
        for (z = -n; z <= n; ++z) {
            Mat4 model;
            Vec4 col;
            if (x == 0 && z == 0) continue;
            model = m4mul(m4translate((float)x * 1.9f, 0.0f, (float)z * 1.9f),
                    m4mul(m4rotatey(time * 0.5f + (float)x * 0.7f + (float)z * 1.1f),
                          m4scale(0.65f, 0.65f, 0.65f)));
            col = palette[(x * 3 + z * 5 + 80) & 7];
            addInstance(scene, model, col, 24.0f, false, false, false, false);
        }
    }

    if (showGround) {
        Mat4 model = m4mul(m4translate(0.0f, -1.8f, 0.0f), m4scale(4.5f, 1.0f, 4.5f));
        addInstance(scene, model, v4(1, 1, 1, 1), 8.0f, true, false, false, true);
    }

    if (showClipTest) {
        addInstance(scene, m4identity(), v4(1.0f, 0.15f, 0.15f, 1.0f), 0.0f, false, true, true, false);
    }

    for (x = 1; x < MAX_LIGHTS; ++x) {
        float a = time * 0.35f + (float)x * (2.0f * M3D_PI / 7.0f);
        scene.lights[x].position = v4((float)cos((double)a) * 3.6f,
                                      1.2f + (float)(x % 3) * 0.7f,
                                      (float)sin((double)a) * 3.6f,
                                      1.0f);
    }
}

void sceneSetCamera(Scene& scene, float angle, float radius, float height) {
    scene.eye = v3((float)sin((double)angle) * radius, height, (float)cos((double)angle) * radius);
    scene.center = v3(0, 0, 0);
    scene.up = v3(0, 1, 0);
    scene.view = m4lookat(scene.eye, scene.center, scene.up);
    scene.aspect = (scene.height > 0) ? ((float)scene.width / (float)scene.height) : 1.0f;
    scene.proj = m4perspective(scene.fov, scene.aspect, scene.nearPlane, scene.farPlane);
    updateClipTestTriangle(scene);
}

void sceneSetTextureMatrix(Scene& scene, bool enabled, float angle) {
    if (!enabled) {
        scene.texMatrix = m4identity();
        return;
    }
    scene.texMatrix = m4mul(m4translate(0.5f, 0.5f, 0.0f),
                     m4mul(m4rotatez(angle),
                     m4mul(m4translate(-0.5f, -0.5f, 0.0f),
                           m4scale(1.5f, 1.5f, 1.0f))));
}

unsigned int sceneCreateTexture() {
    unsigned char data[64 * 64 * 3];
    GLuint id = 0;
    int x, y;
    for (y = 0; y < 64; ++y) {
        for (x = 0; x < 64; ++x) {
            int cx = x / 8;
            int cy = y / 8;
            int base = ((cx + cy) & 1) ? 90 : 175;
            int r = base, g = base, b = base;
            if (x < 16 && y < 16) { r = 225; g = 45; b = 45; }
            else if (x >= 48 && y < 16) { r = 45; g = 220; b = 55; }
            else if (x < 16 && y >= 48) { r = 45; g = 55; b = 225; }
            else if (x >= 48 && y >= 48) { r = 225; g = 220; b = 45; }
            if ((x % 8) == 0 || (y % 8) == 0) {
                r = r / 3 + 30;
                g = g / 3 + 30;
                b = b / 3 + 30;
            }
            data[(y * 64 + x) * 3 + 0] = (unsigned char)r;
            data[(y * 64 + x) * 3 + 1] = (unsigned char)g;
            data[(y * 64 + x) * 3 + 2] = (unsigned char)b;
        }
    }
    glGenTextures(1, &id);
    if (id == 0) return 0;
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    return (unsigned int)id;
}

void sceneDestroy(Scene& scene) {
    if (scene.textureId != 0) {
        GLuint id = (GLuint)scene.textureId;
        glDeleteTextures(1, &id);
        scene.textureId = 0;
    }
}
