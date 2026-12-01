#include "app.h"
#include <windows.h>
#include <GL/gl.h>
#include <stdarg.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include "tl_sw.h"

App g_app;

static const char* safeStr(const GLubyte* s) {
    return s ? (const char*)s : "(null)";
}

void appLog(const char* fmt, ...) {
    va_list ap;
    if (!g_app.logFile) return;
    va_start(ap, fmt);
    vfprintf(g_app.logFile, fmt, ap);
    va_end(ap);
    fflush(g_app.logFile);
}

static void logState(const char* reason) {
    const PipelineConfig& p = g_pipelines[g_app.preset];
    const char* fog = !g_app.opt.fogEnabled ? "off" : (p.hwFog ? "HW" : "SW");
    const char* tex = g_app.opt.textureEnabled ? "on" : "off";
    const char* texm = !g_app.opt.texMatrixEnabled ? "off" : (p.hwTexMatrix ? "HW" : "SW");
    appLog("[STATE] %s preset=%d(%s) T=%s L=%s P=%s clip=%s fog=%s spec=%s tex=%s texmat=%s 2side=%s lview=%s lights=%d grid=%d ground=%d cliptri=%d\n",
           reason, g_app.preset, p.name,
           p.hwTransform ? "HW" : "SW",
           p.hwLighting ? "HW" : "SW",
           p.hwProjection ? "HW" : "SW",
           p.swClip ? "SW" : "HW",
           fog, g_app.opt.specular ? "on" : "off", tex, texm,
           g_app.opt.twoSided ? "on" : "off",
           g_app.opt.localViewer ? "on" : "off",
           g_app.opt.lightCount, g_app.gridSize,
           g_app.showGround ? 1 : 0, g_app.showClipTest ? 1 : 0);
}

void appInit(HINSTANCE hInstance, HWND hwnd, HDC hdc, HGLRC hglrc, int w, int h) {
    time_t now;
    struct tm* lt;
    long csvSize;
    const char* vendor;
    const char* renderer;
    const char* version;

    ZeroMemory(&g_app, sizeof(g_app));
    g_app.hInstance = hInstance;
    g_app.hwnd = hwnd;
    g_app.hdc = hdc;
    g_app.hglrc = hglrc;
    g_app.width = w;
    g_app.height = h;
    g_app.running = true;
    g_app.paused = false;
    g_app.time = 0.0f;
    g_app.cameraAngle = 0.55f;
    g_app.cameraRadius = 11.0f;
    g_app.cameraHeight = 3.0f;
    g_app.preset = 0;
    g_app.opt.fogEnabled = true;
    g_app.opt.specular = true;
    g_app.opt.textureEnabled = true;
    g_app.opt.texMatrixEnabled = true;
    g_app.opt.twoSided = false;
    g_app.opt.localViewer = false;
    g_app.opt.lightCount = 8;
    g_app.opt.wireframe = false;
    g_app.gridSize = 2;
    g_app.showGround = true;
    g_app.showClipTest = true;
    g_app.splitScreen = false;
    g_app.showHelp = false;
    g_app.showDiff = false;
    g_app.texMatrixAngle = 0.0f;
    g_app.fps = 0.0;
    g_app.frameMs = 0.0;
    g_app.fpsAccum = 0.0;
    g_app.fpsFrames = 0;
    g_app.frameTimeCount = 0;
    g_app.frameTimeHead = 0;
    g_app.diffValid = false;
    g_app.captureCounter = 0;
    g_app.benchPhase = 0;
    g_app.autoTest = false;
    g_app.autoTestStep = 0;
    g_app.screenshotRequested = false;

    g_app.hwBuf = (unsigned char*)malloc(APP_CAPTURE_SIZE);
    g_app.swBuf = (unsigned char*)malloc(APP_CAPTURE_SIZE);
    g_app.diffBuf = (unsigned char*)malloc(APP_CAPTURE_SIZE);

    g_app.logFile = fopen("tl_test.log", "a");
    g_app.csvFile = fopen("tl_test.csv", "a");
    if (g_app.csvFile) {
        fseek(g_app.csvFile, 0, SEEK_END);
        csvSize = ftell(g_app.csvFile);
        if (csvSize == 0) {
            fprintf(g_app.csvFile, "time,a,b,label,mean,max,pct8,pct32,mismatch,preset,flags\n");
            fflush(g_app.csvFile);
        }
    }

    now = time(NULL);
    lt = localtime(&now);
    appLog("\n=== Savage 2000 S3TL test demo ===\n");
    if (lt) {
        appLog("Date: %04d-%02d-%02d %02d:%02d:%02d\n",
               lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
               lt->tm_hour, lt->tm_min, lt->tm_sec);
    }
    vendor = safeStr(glGetString(GL_VENDOR));
    renderer = safeStr(glGetString(GL_RENDERER));
    version = safeStr(glGetString(GL_VERSION));
    appLog("GL_VENDOR: %s\n", vendor);
    appLog("GL_RENDERER: %s\n", renderer);
    appLog("GL_VERSION: %s\n", version);
    appLog("GL_EXTENSIONS: %s\n", safeStr(glGetString(GL_EXTENSIONS)));
    if (strstr(renderer, "GDI") || strstr(renderer, "Generic") || strstr(renderer, "Microsoft")) {
        appLog("WARNING: renderer does not look like the S3 ICD; S3TL is not being tested.\n");
    }
    appLog("Window: %dx%d\n", w, h);

    sceneInit(g_app.scene, w, h);
    g_app.scene.textureId = sceneCreateTexture();
    appLog("[TEXTURE] id=%u\n", g_app.scene.textureId);
    appSetupFont();
    appLog("[FONT] ready=%d base=%u\n", g_app.fontReady ? 1 : 0, g_app.fontBase);
    logState("init");
}

void appShutdown() {
    appLog("[EXIT]\n");
    if (g_app.fontBase != 0) {
        glDeleteLists(g_app.fontBase, 96);
        g_app.fontBase = 0;
        g_app.fontReady = false;
    }
    sceneDestroy(g_app.scene);
    if (g_app.hwBuf) { free(g_app.hwBuf); g_app.hwBuf = 0; }
    if (g_app.swBuf) { free(g_app.swBuf); g_app.swBuf = 0; }
    if (g_app.diffBuf) { free(g_app.diffBuf); g_app.diffBuf = 0; }
    if (g_app.logFile) { fclose(g_app.logFile); g_app.logFile = 0; }
    if (g_app.csvFile) { fclose(g_app.csvFile); g_app.csvFile = 0; }
}

void appBuildScene() {
    Scene& s = g_app.scene;
    s.width = g_app.width;
    s.height = g_app.height;
    sceneSetCamera(s, g_app.cameraAngle, g_app.cameraRadius, g_app.cameraHeight);
    sceneSetTextureMatrix(s, g_app.opt.texMatrixEnabled, g_app.texMatrixAngle);
    sceneBuild(s, g_app.time, g_app.gridSize, g_app.showGround, g_app.showClipTest);
}

static void runAutoTestStep() {
    static const struct { int a; int b; const char* label; } pairs[] = {
        { 0, 1, "HW clip" },
        { 1, 2, "HW projection" },
        { 2, 3, "HW fog" },
        { 3, 4, "HW lighting" },
        { 4, 5, "HW texture matrix" },
        { 5, 6, "HW transform" },
        { 6, 7, "SW clip (full-HW baseline)" },
        { 6, 8, "SW lighting (full-HW baseline)" },
        { 6, 9, "SW texture matrix (full-HW baseline)" },
        { 0, 6, "full HW vs full SW" }
    };
    int n = (int)(sizeof(pairs) / sizeof(pairs[0]));
    if (g_app.autoTestStep < n) {
        appCapturePair(pairs[g_app.autoTestStep].a, pairs[g_app.autoTestStep].b,
                       pairs[g_app.autoTestStep].label, false);
        g_app.autoTestStep++;
    } else {
        appLog("[AUTOTEST] done\n");
        g_app.autoTest = false;
        g_app.preset = g_app.autoTestSavedPreset;
        g_app.paused = g_app.autoTestRestorePaused;
        SetWindowTextA(g_app.hwnd, "Savage 2000 S3TL test");
    }
}

void appUpdate(double dt) {
    double animDt;
    if (dt < 0.0) dt = 0.0;
    animDt = dt;
    if (animDt > 0.25) animDt = 0.25;

    if (!g_app.paused) {
        g_app.time += (float)animDt;
        g_app.texMatrixAngle += (float)animDt * 0.7f;
    }

    g_app.fpsAccum += dt;
    g_app.fpsFrames++;
    if (g_app.fpsAccum >= 0.5) {
        g_app.fps = (double)g_app.fpsFrames / g_app.fpsAccum;
        g_app.frameMs = 1000.0 * g_app.fpsAccum / (double)g_app.fpsFrames;
        g_app.fpsAccum = 0.0;
        g_app.fpsFrames = 0;
    }

    g_app.frameTimes[g_app.frameTimeHead] = dt * 1000.0;
    g_app.frameTimeHead = (g_app.frameTimeHead + 1) % 120;
    if (g_app.frameTimeCount < 120) g_app.frameTimeCount++;

    if (g_app.benchPhase == 1 || g_app.benchPhase == 2) {
        char title[128];
        double seconds;
        g_app.benchElapsed = (double)(GetTickCount() - g_app.benchStartTick) / 1000.0;
        if ((g_app.benchFrames % 30) == 0 || g_app.benchFrames == 1) {
            sprintf(title, "TL benchmark: phase %d/2  %.1fs  frames=%d",
                    g_app.benchPhase, g_app.benchElapsed, g_app.benchFrames);
            SetWindowTextA(g_app.hwnd, title);
        }
        if (g_app.benchElapsed >= 3.0) {
            glFinish();
            seconds = (double)(GetTickCount() - g_app.benchStartTick) / 1000.0;
            if (seconds <= 0.0) seconds = 0.001;
            if (g_app.benchPhase == 1) {
                g_app.benchFpsCurrent = (double)g_app.benchFrames / seconds;
                g_app.benchPhase = 2;
            } else {
                g_app.benchFpsSW = (double)g_app.benchFrames / seconds;
                g_app.benchPhase = 3;
                appLog("[BENCH] preset=%d hw_fps=%.2f sw_fps=%.2f speedup=%.2fx lights=%d grid=%d fog=%d spec=%d tex=%d\n",
                       g_app.benchPreset, g_app.benchFpsCurrent, g_app.benchFpsSW,
                       (g_app.benchFpsSW > 0.0) ? (g_app.benchFpsCurrent / g_app.benchFpsSW) : 0.0,
                       g_app.opt.lightCount, g_app.gridSize,
                       g_app.opt.fogEnabled ? 1 : 0, g_app.opt.specular ? 1 : 0,
                       g_app.opt.textureEnabled ? 1 : 0);
            }
            g_app.benchStartTick = GetTickCount();
            g_app.benchElapsed = 0.0;
            g_app.benchFrames = 0;
            SetWindowTextA(g_app.hwnd, "Savage 2000 S3TL test");
        }
    } else if (g_app.benchPhase == 3) {
        g_app.benchElapsed = (double)(GetTickCount() - g_app.benchStartTick) / 1000.0;
        if (g_app.benchElapsed >= 5.0) {
            g_app.benchPhase = 0;
            g_app.benchElapsed = 0.0;
        }
    }

    if (g_app.autoTest && g_app.benchPhase == 0) {
        runAutoTestStep();
    }

}

static void drawDiffView() {
    int w = g_app.width;
    int h = g_app.height;
    glViewport(0, 0, w, h);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)w, 0.0, (double)h, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRasterPos2i(0, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glDrawPixels(w, h, GL_RGB, GL_UNSIGNED_BYTE, g_app.diffBuf);
}

static void drawSplitDivider() {
    int w = g_app.width;
    int h = g_app.height;
    glViewport(0, 0, w, h);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)w, 0.0, (double)h, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_LINES);
    glVertex2f((float)(w / 2), 0.0f);
    glVertex2f((float)(w / 2), (float)h);
    glEnd();
}

void appRender() {
    int w = g_app.width;
    int h = g_app.height;
    appBuildScene();

    if (g_app.benchPhase == 1 || g_app.benchPhase == 2) {
        int p = (g_app.benchPhase == 1) ? g_app.benchPreset : 0;
        renderScene(g_app.scene, g_pipelines[p], g_app.opt, 0, 0, w, h);
        g_app.benchFrames++;
        return;
    }

    if (g_app.showDiff && g_app.diffValid && g_app.diffBuf) {
        drawDiffView();
    } else if (g_app.splitScreen) {
        Scene splitScene = g_app.scene;
        int halfW = w / 2;
        splitScene.width = halfW;
        splitScene.height = h;
        splitScene.aspect = (h > 0) ? ((float)halfW / (float)h) : 1.0f;
        splitScene.proj = m4perspective(splitScene.fov, splitScene.aspect, splitScene.nearPlane, splitScene.farPlane);
        renderScene(splitScene, g_pipelines[g_app.preset], g_app.opt, 0, 0, halfW, h);
        renderScene(splitScene, g_pipelines[0], g_app.opt, halfW, 0, w - halfW, h);
        drawSplitDivider();
    } else {
        renderScene(g_app.scene, g_pipelines[g_app.preset], g_app.opt, 0, 0, w, h);
    }

    appDrawHUD();

    if (g_app.screenshotRequested) {
        appSaveScreenshot();
        g_app.screenshotRequested = false;
    }
}

void appStartBenchmark() {
    g_app.autoTest = false;
    g_app.benchPreset = g_app.preset;
    g_app.benchPhase = 1;
    g_app.benchStartTick = GetTickCount();
    g_app.benchElapsed = 0.0;
    g_app.benchFrames = 0;
    g_app.benchFpsCurrent = 0.0;
    g_app.benchFpsSW = 0.0;
    g_app.splitScreen = false;
    g_app.showDiff = false;
    g_app.paused = true;
    appLog("[BENCH] start preset=%d lights=%d grid=%d fog=%d spec=%d tex=%d texmat=%d\n",
           g_app.benchPreset, g_app.opt.lightCount, g_app.gridSize,
           g_app.opt.fogEnabled ? 1 : 0, g_app.opt.specular ? 1 : 0,
           g_app.opt.textureEnabled ? 1 : 0, g_app.opt.texMatrixEnabled ? 1 : 0);
}

void appStartAutoTest() {
    g_app.benchPhase = 0;
    g_app.benchElapsed = 0.0;
    g_app.autoTest = true;
    g_app.autoTestStep = 0;
    g_app.autoTestSavedPreset = g_app.preset;
    g_app.autoTestRestorePaused = g_app.paused;
    g_app.splitScreen = false;
    g_app.showDiff = false;
    g_app.paused = true;
    appLog("[AUTOTEST] start lights=%d grid=%d fog=%d spec=%d tex=%d texmat=%d\n",
           g_app.opt.lightCount, g_app.gridSize,
           g_app.opt.fogEnabled ? 1 : 0, g_app.opt.specular ? 1 : 0,
           g_app.opt.textureEnabled ? 1 : 0, g_app.opt.texMatrixEnabled ? 1 : 0);
}

void appRequestScreenshot() {
    g_app.screenshotRequested = true;
}

void appHandleKey(int vk, bool shift) {
    if (vk == VK_ESCAPE) {
        g_app.running = false;
        return;
    }

    if (vk == VK_TAB) {
        int n = g_pipelineCount;
        g_app.preset = (g_app.preset + (shift ? n - 1 : 1)) % n;
        logState("tab");
        return;
    }
    if (vk >= '0' && vk <= '9') {
        int p = vk - '0';
        if (p < g_pipelineCount) {
            g_app.preset = p;
            logState("number");
        }
        return;
    }

    switch (vk) {
    case 'F':
        g_app.opt.fogEnabled = !g_app.opt.fogEnabled;
        break;
    case 'S':
        g_app.opt.specular = !g_app.opt.specular;
        break;
    case 'T':
        g_app.opt.textureEnabled = !g_app.opt.textureEnabled;
        break;
    case 'M':
        g_app.opt.texMatrixEnabled = !g_app.opt.texMatrixEnabled;
        break;
    case 'B':
        g_app.opt.twoSided = !g_app.opt.twoSided;
        break;
    case 'V':
        g_app.opt.localViewer = !g_app.opt.localViewer;
        break;
    case 'L':
        g_app.opt.lightCount++;
        if (g_app.opt.lightCount > 8) g_app.opt.lightCount = 1;
        break;
    case 'G':
        g_app.showGround = !g_app.showGround;
        break;
    case 'K':
        g_app.showClipTest = !g_app.showClipTest;
        break;
    case VK_ADD:
    case VK_OEM_PLUS:
    case '=':
        if (g_app.gridSize < 9) g_app.gridSize++;
        break;
    case VK_SUBTRACT:
    case VK_OEM_MINUS:
    case '-':
        if (g_app.gridSize > 0) g_app.gridSize--;
        break;
    case VK_F1:
        g_app.showHelp = !g_app.showHelp;
        return;
    case VK_F8:
        appStartAutoTest();
        return;
    case VK_F9:
        appStartBenchmark();
        return;
    case VK_F10:
        g_app.splitScreen = !g_app.splitScreen;
        g_app.showDiff = false;
        break;
    case VK_F11:
        g_app.splitScreen = false;
        g_app.showDiff = false;
        break;
    case 'C':
        appCapturePair(g_app.preset, 0, "manual", true);
        return;
    case 'D':
        if (g_app.diffValid) g_app.showDiff = !g_app.showDiff;
        else appLog("[USER] no diff image yet\n");
        return;
    case 'P':
        appRequestScreenshot();
        return;
    case 'W':
        g_app.opt.wireframe = !g_app.opt.wireframe;
        break;
    case 'R':
        g_app.autoTest = false;
        g_app.benchPhase = 0;
        g_app.benchElapsed = 0.0;
        g_app.preset = 0;
        g_app.opt.fogEnabled = true;
        g_app.opt.specular = true;
        g_app.opt.textureEnabled = true;
        g_app.opt.texMatrixEnabled = true;
        g_app.opt.twoSided = false;
        g_app.opt.localViewer = false;
        g_app.opt.lightCount = 8;
        g_app.opt.wireframe = false;
        g_app.gridSize = 2;
        g_app.showGround = true;
        g_app.showClipTest = true;
        g_app.splitScreen = false;
        g_app.showHelp = false;
        g_app.showDiff = false;
        g_app.diffValid = false;
        g_app.lastCompare.valid = false;
        g_app.texMatrixAngle = 0.0f;
        g_app.paused = false;
        g_app.cameraAngle = 0.55f;
        g_app.cameraRadius = 11.0f;
        g_app.cameraHeight = 3.0f;
        g_app.time = 0.0f;
        logState("reset");
        return;
    case VK_SPACE:
        g_app.paused = !g_app.paused;
        logState("pause");
        return;
    default:
        return;
    }
    logState("key");
}
