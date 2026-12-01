#ifndef APP_H_INCLUDED
#define APP_H_INCLUDED

#include <windows.h>
#include <stdio.h>
#include "scene.h"
#include "render.h"

#define APP_W 800
#define APP_H 600
#define APP_CAPTURE_SIZE (APP_W * APP_H * 3)

struct CompareResult {
    bool valid;
    int a, b;
    double mean, maxv, pct8, pct32;
    int mismatch;
    char label[128];
};

struct App {
    HINSTANCE hInstance;
    HWND hwnd;
    HDC hdc;
    HGLRC hglrc;
    int width, height;
    bool running;
    bool paused;
    float time;
    float cameraAngle;
    float cameraRadius;
    float cameraHeight;
    int preset;
    RenderOptions opt;
    Scene scene;
    int gridSize;
    bool showGround;
    bool showClipTest;
    bool splitScreen;
    bool showHelp;
    bool showDiff;
    float texMatrixAngle;
    double fps;
    double frameMs;
    double fpsAccum;
    int fpsFrames;
    double frameTimes[120];
    int frameTimeCount;
    int frameTimeHead;
    unsigned int fontBase;
    bool fontReady;
    unsigned char* hwBuf;
    unsigned char* swBuf;
    unsigned char* diffBuf;
    bool diffValid;
    CompareResult lastCompare;
    int captureCounter;
    int benchPhase;
    DWORD benchStartTick;
    double benchElapsed;
    int benchFrames;
    double benchFpsCurrent;
    double benchFpsSW;
    int benchPreset;
    bool autoTest;
    int autoTestStep;
    bool autoTestRestorePaused;
    int autoTestSavedPreset;
    bool screenshotRequested;
    FILE* logFile;
    FILE* csvFile;
};

extern App g_app;

void appInit(HINSTANCE hInstance, HWND hwnd, HDC hdc, HGLRC hglrc, int w, int h);
void appShutdown();
void appBuildScene();
void appUpdate(double dt);
void appRender();
void appHandleKey(int vk, bool shift);
void appSetupFont();
void appDrawHUD();
void appLog(const char* fmt, ...);
void appCapturePair(int a, int b, const char* label, bool saveImages);
void appStartBenchmark();
void appStartAutoTest();
void appRequestScreenshot();
void appSaveScreenshot();

#endif
