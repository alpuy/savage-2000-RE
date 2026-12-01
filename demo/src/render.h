#ifndef RENDER_H
#define RENDER_H

#include "scene.h"

struct RenderOptions {
    bool fogEnabled;
    bool specular;
    bool textureEnabled;
    bool texMatrixEnabled;
    bool twoSided;
    bool localViewer;
    int lightCount;
    bool wireframe;
};

struct PipelineConfig {
    const char* name;
    bool hwTransform;
    bool hwLighting;
    bool hwProjection;
    bool swClip;
    bool hwFog;
    bool hwTexMatrix;
};

extern const PipelineConfig g_pipelines[];
extern const int g_pipelineCount;

void renderScene(const Scene& scene, const PipelineConfig& cfg, const RenderOptions& opt,
                 int vpX, int vpY, int vpW, int vpH);

#endif
