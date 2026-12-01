#ifndef SCENE_H
#define SCENE_H

#include "math3d.h"

#define MAX_INSTANCES 512
#define MAX_LIGHTS 8

struct MeshVertex {
    Vec3 pos;
    Vec3 normal;
    float u, v;
};

struct Mesh {
    int vertexCount;
    int indexCount;
    const MeshVertex* vertices;
    const unsigned short* indices;
};

struct Instance {
    Mat4 model;
    Vec4 color;
    float shininess;
    bool textured;
    bool unlit;
    bool clipTest;
    bool ground;
};

struct Light {
    Vec4 position;   /* world space, w=0 directional, w=1 positional */
    Vec4 ambient;
    Vec4 diffuse;
    Vec4 specular;
    Vec4 spotDir;    /* world space */
    float spotExp;
    float spotCutoff;
    float att0, att1, att2;
    bool enabled;
};

struct Scene {
    Mesh cubeMesh;
    Mesh planeMesh;
    Mesh triMesh;
    Instance instances[MAX_INSTANCES];
    int instanceCount;
    Light lights[MAX_LIGHTS];
    int lightCount;
    Vec4 globalAmbient;
    Mat4 view;
    Mat4 proj;
    Vec3 eye;
    Vec3 center;
    Vec3 up;
    float fov;
    float aspect;
    float nearPlane, farPlane;
    Vec4 fogColor;
    int fogMode; /* 0 linear, 1 exp, 2 exp2 */
    float fogStart, fogEnd, fogDensity;
    Mat4 texMatrix;
    unsigned int textureId;
    int width, height;
    float time;
};

void sceneInit(Scene& scene, int width, int height);
void sceneBuild(Scene& scene, float time, int gridSize, bool showGround, bool showClipTest);
void sceneSetCamera(Scene& scene, float angle, float radius, float height);
void sceneSetTextureMatrix(Scene& scene, bool enabled, float angle);
unsigned int sceneCreateTexture();
void sceneDestroy(Scene& scene);

#endif
