#include "render.h"
#include <windows.h>
#include <GL/gl.h>
#include "tl_sw.h"

enum FeedSpace { FEED_OBJECT = 0, FEED_EYE = 1, FEED_CLIP = 2 };

const PipelineConfig g_pipelines[] = {
    { "SW ref (T:L:P=SW/SW/SW), clip SW",      false, false, false, true,  false, false },
    { "SW T&L, HW clip",                        false, false, false, false, false, false },
    { "SW T&L, HW proj+clip",                   false, false, true,  false, false, false },
    { "SW xform, HW proj+clip+fog",             false, false, true,  false, true,  false },
    { "SW xform, HW light+proj+clip+fog",       false, true,  true,  false, true,  false },
    { "SW xform, HW light+proj+clip+fog+texmat",false, true,  true,  false, true,  true  },
    { "HW full",                                true,  true,  true,  false, true,  true  },
    { "HW full, SW clip",                       true,  true,  true,  true,  true,  true  },
    { "HW xform, SW light, HW proj+clip+fog+texmat", true, false, true, false, true, true },
    { "HW full, SW texture matrix",             true,  true,  true,  false, true,  false }
};

const int g_pipelineCount = (int)(sizeof(g_pipelines) / sizeof(g_pipelines[0]));

struct FeedVertex {
    Vec4 pos;
    Vec4 eye;
    Vec3 normal;
    Vec4 color;
    float u, v;
};

static void setLightGL(const Scene& scene, int i, bool specular) {
    const Light& l = scene.lights[i];
    Vec4 pos = m4mulv4(scene.view, l.position);
    Vec4 dir = m4mulv4(scene.view, l.spotDir);
    Vec4 spec = specular ? l.specular : v4(0, 0, 0, 1);
    GLenum id = (GLenum)(GL_LIGHT0 + i);
    glLightfv(id, GL_POSITION, &pos.x);
    glLightfv(id, GL_AMBIENT, &l.ambient.x);
    glLightfv(id, GL_DIFFUSE, &l.diffuse.x);
    glLightfv(id, GL_SPECULAR, &spec.x);
    glLightfv(id, GL_SPOT_DIRECTION, &dir.x);
    glLightf(id, GL_SPOT_EXPONENT, l.spotExp);
    glLightf(id, GL_SPOT_CUTOFF, l.spotCutoff);
    glLightf(id, GL_CONSTANT_ATTENUATION, l.att0);
    glLightf(id, GL_LINEAR_ATTENUATION, l.att1);
    glLightf(id, GL_QUADRATIC_ATTENUATION, l.att2);
}

static void setMaterialGL(const Instance& inst, const RenderOptions& opt) {
    Vec4 black = v4(0, 0, 0, 1);
    Vec4 amb = inst.unlit ? black : v4(inst.color.x * 0.2f, inst.color.y * 0.2f, inst.color.z * 0.2f, 1.0f);
    Vec4 diff = inst.unlit ? black : inst.color;
    Vec4 spec = (opt.specular && !inst.unlit) ? v4(1, 1, 1, 1) : black;
    Vec4 emis = inst.unlit ? inst.color : black;
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, &amb.x);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, &diff.x);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, &spec.x);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, &emis.x);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, inst.shininess);
}

static void buildSWConfig(const Scene& scene, const RenderOptions& opt, const PipelineConfig& cfg,
                          const Instance& inst, SWConfig& sw) {
    int i;
    sw.lighting = !inst.unlit;
    sw.specular = opt.specular && !inst.unlit;
    sw.twoSided = opt.twoSided;
    sw.localViewer = opt.localViewer;
    sw.lightCount = opt.lightCount;
    sw.fog = opt.fogEnabled;
    sw.fogSW = opt.fogEnabled && !cfg.hwFog;
    sw.texture = opt.textureEnabled && inst.textured && (scene.textureId != 0);
    sw.texMatrixEnabled = opt.texMatrixEnabled && !cfg.hwTexMatrix;
    sw.texMatrix = scene.texMatrix;
    sw.globalAmbient = scene.globalAmbient;
    sw.material.ambient = v4(inst.color.x * 0.2f, inst.color.y * 0.2f, inst.color.z * 0.2f, 1.0f);
    sw.material.diffuse = inst.color;
    sw.material.specular = (opt.specular && !inst.unlit) ? v4(1, 1, 1, 1) : v4(0, 0, 0, 1);
    sw.material.emission = inst.unlit ? inst.color : v4(0, 0, 0, 1);
    sw.material.shininess = inst.shininess;
    sw.fogParams.enabled = opt.fogEnabled;
    sw.fogParams.mode = scene.fogMode;
    sw.fogParams.color = scene.fogColor;
    sw.fogParams.start = scene.fogStart;
    sw.fogParams.end = scene.fogEnd;
    sw.fogParams.density = scene.fogDensity;
    for (i = 0; i < SW_MAX_LIGHTS; ++i) {
        sw.lights[i].position = m4mulv4(scene.view, scene.lights[i].position);
        sw.lights[i].ambient = scene.lights[i].ambient;
        sw.lights[i].diffuse = scene.lights[i].diffuse;
        sw.lights[i].specular = scene.lights[i].specular;
        sw.lights[i].spotDir = m4mulv4(scene.view, scene.lights[i].spotDir);
        sw.lights[i].spotExp = scene.lights[i].spotExp;
        sw.lights[i].spotCutoff = scene.lights[i].spotCutoff;
        sw.lights[i].att0 = scene.lights[i].att0;
        sw.lights[i].att1 = scene.lights[i].att1;
        sw.lights[i].att2 = scene.lights[i].att2;
        sw.lights[i].enabled = scene.lights[i].enabled && (i < opt.lightCount);
    }
}

static void emitVertex(const PipelineConfig& cfg, const RenderOptions& opt,
                       const SWConfig& sw, const Mat4& normalMat,
                       int feedSpace, const FeedVertex& v) {
    if (cfg.hwLighting) {
        glNormal3f(v.normal.x, v.normal.y, v.normal.z);
    } else {
        Vec3 n = v.normal;
        Vec4 lit;
        if (feedSpace == FEED_OBJECT) n = m4muldirection(normalMat, n);
        n = v3norm(n);
        lit = swLightVertex(sw, v.eye, n, v.color);
        if (opt.fogEnabled && !cfg.hwFog) {
            lit = swApplyFog(lit, swFogFactor(sw, v.eye), sw);
        }
        glColor4f(lit.x, lit.y, lit.z, lit.w);
    }

    if (sw.texture) {
        if (cfg.hwTexMatrix) {
            glTexCoord2f(v.u, v.v);
        } else {
            float tu, tv;
            swTexCoord(sw, v.u, v.v, tu, tv);
            glTexCoord2f(tu, tv);
        }
    }

    if (feedSpace == FEED_CLIP) {
        glVertex4f(v.pos.x, v.pos.y, v.pos.z, v.pos.w);
    } else {
        glVertex3f(v.pos.x, v.pos.y, v.pos.z);
    }
}

static void emitTriangle(const Scene& scene, const PipelineConfig& cfg, const RenderOptions& opt,
                         const SWConfig& sw, const Mat4& modelView, const Mat4& normalMat,
                         int feedSpace, const FeedVertex v[3]) {
    if (!cfg.swClip) {
        glBegin(GL_TRIANGLES);
        emitVertex(cfg, opt, sw, normalMat, feedSpace, v[0]);
        emitVertex(cfg, opt, sw, normalMat, feedSpace, v[1]);
        emitVertex(cfg, opt, sw, normalMat, feedSpace, v[2]);
        glEnd();
        return;
    }

    {
        Vec4 clipPlanes[6];
        Vec4 planes[6];
        SWClipVertex in[3], out[16];
        int i, n;
        swGetClipPlanes(clipPlanes);
        if (feedSpace == FEED_OBJECT) {
            Mat4 m = m4mul(scene.proj, modelView);
            swTransformPlanes(m, clipPlanes, planes);
        } else if (feedSpace == FEED_EYE) {
            swTransformPlanes(scene.proj, clipPlanes, planes);
        } else {
            for (i = 0; i < 6; ++i) planes[i] = clipPlanes[i];
        }
        for (i = 0; i < 3; ++i) {
            in[i].pos = v[i].pos;
            in[i].eye = v[i].eye;
            in[i].normal = v[i].normal;
            in[i].color = v[i].color;
            in[i].u = v[i].u;
            in[i].v = v[i].v;
        }
        n = swClipTriangle(in, planes, out);
        if (n >= 3) {
            glBegin(GL_TRIANGLES);
            for (i = 1; i + 1 < n; ++i) {
                FeedVertex a, b, c;
                a.pos = out[0].pos; a.eye = out[0].eye; a.normal = out[0].normal; a.color = out[0].color; a.u = out[0].u; a.v = out[0].v;
                b.pos = out[i].pos; b.eye = out[i].eye; b.normal = out[i].normal; b.color = out[i].color; b.u = out[i].u; b.v = out[i].v;
                c.pos = out[i+1].pos; c.eye = out[i+1].eye; c.normal = out[i+1].normal; c.color = out[i+1].color; c.u = out[i+1].u; c.v = out[i+1].v;
                emitVertex(cfg, opt, sw, normalMat, feedSpace, a);
                emitVertex(cfg, opt, sw, normalMat, feedSpace, b);
                emitVertex(cfg, opt, sw, normalMat, feedSpace, c);
            }
            glEnd();
        }
    }
}

static void renderInstance(const Scene& scene, const PipelineConfig& cfg, const RenderOptions& opt,
                           const Instance& inst) {
    const Mesh* mesh = &scene.cubeMesh;
    Mat4 modelView = m4mul(scene.view, inst.model);
    Mat4 normalMat;
    SWConfig sw;
    int feedSpace, t;
    bool needEye, needNormalMat;

    if (inst.ground) mesh = &scene.planeMesh;
    if (inst.clipTest) mesh = &scene.triMesh;

    if (cfg.hwTransform) {
        glMatrixMode(GL_MODELVIEW);
        glLoadMatrixf(modelView.m);
        feedSpace = FEED_OBJECT;
    } else {
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        feedSpace = cfg.hwProjection ? FEED_EYE : FEED_CLIP;
    }

    /* Do not spend CPU time computing eye-space data that only the hardware
       path needs. This matters for the full-HW preset and for the benchmark. */
    needEye = (feedSpace != FEED_OBJECT) ||
              (!cfg.hwLighting && !inst.unlit) ||
              (opt.fogEnabled && !cfg.hwFog);
    needNormalMat = (feedSpace != FEED_OBJECT) || !cfg.hwLighting;
    if (needNormalMat) normalMat = m4normalmatrix(modelView);
    else normalMat = m4identity();

    if (cfg.hwLighting) setMaterialGL(inst, opt);
    buildSWConfig(scene, opt, cfg, inst, sw);
    if (opt.textureEnabled && scene.textureId != 0) {
        if (inst.textured) glEnable(GL_TEXTURE_2D);
        else glDisable(GL_TEXTURE_2D);
    }

    for (t = 0; t + 2 < mesh->indexCount; t += 3) {
        FeedVertex fv[3];
        int k;
        for (k = 0; k < 3; ++k) {
            const MeshVertex& mv = mesh->vertices[mesh->indices[t + k]];
            Vec4 local = v4(mv.pos.x, mv.pos.y, mv.pos.z, 1.0f);
            Vec4 eye;
            Vec3 eyeNormal;
            if (feedSpace == FEED_OBJECT) {
                if (needEye) eye = m4mulv4(modelView, local);
                else eye = v4(0, 0, 0, 0);
                fv[k].pos = local;
                fv[k].normal = mv.normal;
            } else {
                eye = m4mulv4(modelView, local);
                eyeNormal = v3norm(m4muldirection(normalMat, mv.normal));
                fv[k].pos = (feedSpace == FEED_EYE) ? eye : m4mulv4(scene.proj, eye);
                fv[k].normal = eyeNormal;
            }
            fv[k].eye = eye;
            fv[k].color = inst.color;
            fv[k].u = mv.u;
            fv[k].v = mv.v;
        }
        emitTriangle(scene, cfg, opt, sw, modelView, normalMat, feedSpace, fv);
    }
}

void renderScene(const Scene& scene, const PipelineConfig& cfg, const RenderOptions& opt,
                 int vpX, int vpY, int vpW, int vpH) {
    Mat4 identity = m4identity();
    int i;

    glViewport(vpX, vpY, vpW, vpH);
    glEnable(GL_SCISSOR_TEST);
    glScissor(vpX, vpY, vpW, vpH);
    glClearColor(scene.fogColor.x, scene.fogColor.y, scene.fogColor.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glShadeModel(GL_SMOOTH);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, opt.wireframe ? GL_LINE : GL_FILL);

    glMatrixMode(GL_PROJECTION);
    if (cfg.hwProjection) glLoadMatrixf(scene.proj.m);
    else glLoadIdentity();

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (cfg.hwLighting) {
        glEnable(GL_LIGHTING);
        /* Object-space normals go through the GL normal matrix. The models
           use non-unit scales, so ask GL to normalize after transforming. */
        glEnable(GL_NORMALIZE);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, &scene.globalAmbient.x);
        glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, opt.localViewer ? GL_TRUE : GL_FALSE);
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, opt.twoSided ? GL_TRUE : GL_FALSE);
        for (i = 0; i < MAX_LIGHTS; ++i) {
            if (i < opt.lightCount) {
                setLightGL(scene, i, opt.specular);
                glEnable((GLenum)(GL_LIGHT0 + i));
            } else {
                glDisable((GLenum)(GL_LIGHT0 + i));
            }
        }
    } else {
        glDisable(GL_LIGHTING);
    }

    if (opt.fogEnabled && cfg.hwFog) {
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, scene.fogMode == 0 ? GL_LINEAR : (scene.fogMode == 1 ? GL_EXP : GL_EXP2));
        glFogfv(GL_FOG_COLOR, &scene.fogColor.x);
        glFogf(GL_FOG_START, scene.fogStart);
        glFogf(GL_FOG_END, scene.fogEnd);
        glFogf(GL_FOG_DENSITY, scene.fogDensity);
    } else {
        glDisable(GL_FOG);
    }

    if (opt.textureEnabled && scene.textureId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, (GLuint)scene.textureId);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    glMatrixMode(GL_TEXTURE);
    if (opt.texMatrixEnabled && cfg.hwTexMatrix) glLoadMatrixf(scene.texMatrix.m);
    else glLoadMatrixf(identity.m);
    glMatrixMode(GL_MODELVIEW);

    for (i = 0; i < scene.instanceCount; ++i) {
        renderInstance(scene, cfg, opt, scene.instances[i]);
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_SCISSOR_TEST);
}
