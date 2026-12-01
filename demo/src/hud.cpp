#include "app.h"
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>


static void textOut(int x, int y, const char* s) {
    if (!g_app.fontReady || !s) return;
    glRasterPos2i(x, y);
    glListBase(g_app.fontBase - 32);
    glCallLists((GLsizei)strlen(s), GL_UNSIGNED_BYTE, s);
}

static bool savePPM(const char* name, int w, int h, const unsigned char* rgb) {
    FILE* f = fopen(name, "wb");
    int y;
    if (!f) return false;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (y = h - 1; y >= 0; --y) {
        fwrite(rgb + (size_t)y * (size_t)w * 3, 1, (size_t)w * 3, f);
    }
    fclose(f);
    return true;
}

void appSetupFont() {
    HFONT font;
    HGDIOBJ old;
    g_app.fontBase = glGenLists(96);
    if (g_app.fontBase == 0) {
        appLog("[FONT] glGenLists failed\n");
        return;
    }
    font = (HFONT)GetStockObject(ANSI_VAR_FONT);
    old = SelectObject(g_app.hdc, font);
    if (wglUseFontBitmapsA(g_app.hdc, 32, 96, g_app.fontBase)) {
        g_app.fontReady = true;
    } else {
        appLog("[FONT] wglUseFontBitmapsA failed; HUD text disabled\n");
    }
    SelectObject(g_app.hdc, old);
}

static void drawPanel(int x, int y, int w, int h, float alpha) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, alpha);
    glBegin(GL_QUADS);
    glVertex2i(x, y);
    glVertex2i(x + w, y);
    glVertex2i(x + w, y + h);
    glVertex2i(x, y + h);
    glEnd();
    glDisable(GL_BLEND);
}

static void drawFrameGraph(int x, int y, int w, int h) {
    double maxMs = 1.0;
    int i;
    if (g_app.frameTimeCount <= 1) return;
    for (i = 0; i < g_app.frameTimeCount; ++i) {
        int idx = (g_app.frameTimeHead - g_app.frameTimeCount + i + 1200) % 120;
        if (g_app.frameTimes[idx] > maxMs) maxMs = g_app.frameTimes[idx];
    }
    if (maxMs < 33.3) maxMs = 33.3;
    drawPanel(x, y, w, h, 0.55f);
    glColor3f(0.3f, 1.0f, 0.3f);
    glBegin(GL_LINE_STRIP);
    for (i = 0; i < g_app.frameTimeCount; ++i) {
        int idx = (g_app.frameTimeHead - g_app.frameTimeCount + i + 1200) % 120;
        float fx = (float)x + (float)w * (float)i / (float)(g_app.frameTimeCount - 1);
        float fy = (float)y + (float)h * (float)(g_app.frameTimes[idx] / maxMs);
        if (fy > (float)(y + h)) fy = (float)(y + h);
        glVertex2f(fx, fy);
    }
    glEnd();
    glColor3f(0.7f, 0.7f, 0.7f);
    textOut(x + 2, y + h + 2, "frame ms");
}

void appDrawHUD() {
    int w = g_app.width;
    int h = g_app.height;
    char buf[256];
    const PipelineConfig& p = g_pipelines[g_app.preset];
    const char* fog = !g_app.opt.fogEnabled ? "off" : (p.hwFog ? "HW" : "SW");
    const char* texm = !g_app.opt.texMatrixEnabled ? "off" : (p.hwTexMatrix ? "HW" : "SW");

    glViewport(0, 0, w, h);
    glDisable(GL_SCISSOR_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, (double)w, 0.0, (double)h, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);

    drawPanel(4, h - 112, 620, 108, 0.55f);

    glColor3f(1.0f, 1.0f, 0.4f);
    sprintf(buf, "FPS: %.1f  (%.1f ms)", g_app.fps, g_app.frameMs);
    textOut(10, h - 30, buf);

    glColor3f(1.0f, 1.0f, 1.0f);
    sprintf(buf, "Preset %d/%d: %s", g_app.preset, g_pipelineCount - 1, p.name);
    textOut(10, h - 48, buf);

    glColor3f(0.7f, 0.9f, 1.0f);
    sprintf(buf, "T:%s L:%s P:%s Clip:%s Fog:%s Tex:%s TexMat:%s Spec:%s",
            p.hwTransform ? "HW" : "SW", p.hwLighting ? "HW" : "SW",
            p.hwProjection ? "HW" : "SW", p.swClip ? "SW" : "HW",
            fog, g_app.opt.textureEnabled ? "on" : "off", texm,
            g_app.opt.specular ? "on" : "off");
    textOut(10, h - 66, buf);

    glColor3f(0.7f, 1.0f, 0.7f);
    sprintf(buf, "Lights:%d Grid:%d Ground:%s ClipTri:%s 2side:%s LView:%s",
            g_app.opt.lightCount, g_app.gridSize,
            g_app.showGround ? "on" : "off", g_app.showClipTest ? "on" : "off",
            g_app.opt.twoSided ? "on" : "off", g_app.opt.localViewer ? "on" : "off");
    textOut(10, h - 84, buf);

    glColor3f(0.8f, 0.8f, 0.8f);
    {
        const char* r = (const char*)glGetString(GL_RENDERER);
        if (!r) r = "(null)";
        sprintf(buf, "GL: %.90s", r);
    }
    textOut(10, h - 102, buf);

    if (g_app.paused) {
        glColor3f(1.0f, 0.4f, 0.4f);
        textOut(w - 80, h - 30, "PAUSED");
    }
    if (g_app.splitScreen) {
        glColor3f(1.0f, 1.0f, 0.5f);
        textOut(10, h - 128, "CURRENT");
        textOut(w / 2 + 10, h - 128, "SW REFERENCE");
    }

    if (g_app.lastCompare.valid) {
        glColor3f(1.0f, 0.7f, 0.3f);
        sprintf(buf, "Compare a=%d b=%d: mean=%.2f max=%d pct>8=%.1f%% pct>32=%.1f%%",
                g_app.lastCompare.a, g_app.lastCompare.b, g_app.lastCompare.mean,
                (int)g_app.lastCompare.maxv, g_app.lastCompare.pct8, g_app.lastCompare.pct32);
        textOut(10, 34, buf);
    }

    if (g_app.autoTest) {
        glColor3f(1.0f, 0.5f, 0.5f);
        sprintf(buf, "AUTO TEST running: step %d", g_app.autoTestStep);
        textOut(10, 54, buf);
    }
    if (g_app.benchPhase == 3) {
        glColor3f(0.4f, 1.0f, 1.0f);
        sprintf(buf, "BENCH preset %d: %.1f FPS vs SW %.1f FPS (%.2fx)",
                g_app.benchPreset, g_app.benchFpsCurrent, g_app.benchFpsSW,
                (g_app.benchFpsSW > 0.0) ? (g_app.benchFpsCurrent / g_app.benchFpsSW) : 0.0);
        textOut(10, 74, buf);
    }

    glColor3f(0.6f, 0.6f, 0.6f);
    textOut(10, 12, "F1 help  Tab/0-9 preset  C compare  D diff  P shot  F8 auto  F9 bench  Space pause");

    drawFrameGraph(w - 250, 40, 240, 60);

    if (g_app.showHelp) {
        drawPanel(60, 80, w - 120, h - 190, 0.80f);
        glColor3f(1.0f, 1.0f, 0.5f);
        textOut(80, h - 120, "Savage 2000 S3TL test - keys");
        glColor3f(1.0f, 1.0f, 1.0f);
        textOut(80, h - 145, "F1 help      Tab / 0-9  change pipeline preset      Space pause");
        textOut(80, h - 163, "F fog        S specular        T texture        M texture matrix");
        textOut(80, h - 181, "B two-sided  V local viewer    L lights 1..8    G ground");
        textOut(80, h - 199, "K clip tri   +/- grid size     W wireframe");
        textOut(80, h - 217, "F10 split-screen (current left / SW reference right)");
        textOut(80, h - 235, "F11 full-screen      C capture + compare vs preset 0");
        textOut(80, h - 253, "D show diff image (x4)   P screenshot PPM   R reset");
        textOut(80, h - 271, "F8 auto-test: pairwise stage sweep, writes tl_test.log/csv");
        textOut(80, h - 289, "F9 benchmark: current preset vs SW reference (no vsync)");
        textOut(80, h - 307, "Esc quit");
        glColor3f(0.8f, 0.8f, 0.8f);
        textOut(80, h - 335, "Presets: 0 SW ref, 1 +HW clip, 2 +HW proj, 3 +HW fog,");
        textOut(80, h - 353, "4 +HW light, 5 +HW texmat, 6 HW full, 7 HW/SW clip,");
        textOut(80, h - 371, "8 HW/SW light, 9 HW/SW texmat. T=transform L=lighting P=projection.");
    }

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

static void computeCompare(const unsigned char* a, const unsigned char* b, int w, int h) {
    long i, n = (long)w * (long)h;
    double sum = 0.0;
    int maxd = 0;
    long count8 = 0, count32 = 0;
    long mismatch = 0;
    for (i = 0; i < n; ++i) {
        int dr = abs((int)a[i * 3 + 0] - (int)b[i * 3 + 0]);
        int dg = abs((int)a[i * 3 + 1] - (int)b[i * 3 + 1]);
        int db = abs((int)a[i * 3 + 2] - (int)b[i * 3 + 2]);
        int d = dr;
        if (dg > d) d = dg;
        if (db > d) d = db;
        sum += (double)(dr + dg + db);
        if (d > maxd) maxd = d;
        if (d > 8) { count8++; mismatch++; }
        if (d > 32) count32++;
        if (g_app.diffBuf) {
            g_app.diffBuf[i * 3 + 0] = (unsigned char)(dr * 4 > 255 ? 255 : dr * 4);
            g_app.diffBuf[i * 3 + 1] = (unsigned char)(dg * 4 > 255 ? 255 : dg * 4);
            g_app.diffBuf[i * 3 + 2] = (unsigned char)(db * 4 > 255 ? 255 : db * 4);
        }
    }
    g_app.lastCompare.valid = true;
    g_app.lastCompare.mean = sum / (double)(n * 3);
    g_app.lastCompare.maxv = (double)maxd;
    g_app.lastCompare.pct8 = 100.0 * (double)count8 / (double)n;
    g_app.lastCompare.pct32 = 100.0 * (double)count32 / (double)n;
    g_app.lastCompare.mismatch = (int)mismatch;
    g_app.diffValid = true;
}

void appCapturePair(int a, int b, const char* label, bool saveImages) {
    int w = g_app.width;
    int h = g_app.height;
    char flags[160];
    char name[96];
    time_t now;

    if (!g_app.hwBuf || !g_app.swBuf) return;
    if (a < 0 || a >= g_pipelineCount) a = 0;
    if (b < 0 || b >= g_pipelineCount) b = 0;

    appBuildScene();
    glViewport(0, 0, w, h);
    glDisable(GL_SCISSOR_TEST);

    renderScene(g_app.scene, g_pipelines[a], g_app.opt, 0, 0, w, h);
    glFinish();
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, g_app.hwBuf);

    renderScene(g_app.scene, g_pipelines[b], g_app.opt, 0, 0, w, h);
    glFinish();
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, g_app.swBuf);

    computeCompare(g_app.hwBuf, g_app.swBuf, w, h);
    g_app.lastCompare.a = a;
    g_app.lastCompare.b = b;
    strncpy(g_app.lastCompare.label, label ? label : "", sizeof(g_app.lastCompare.label) - 1);
    g_app.lastCompare.label[sizeof(g_app.lastCompare.label) - 1] = 0;

    if (saveImages) {
        sprintf(name, "capture_%04d_hw.ppm", g_app.captureCounter);
        savePPM(name, w, h, g_app.hwBuf);
        sprintf(name, "capture_%04d_sw.ppm", g_app.captureCounter);
        savePPM(name, w, h, g_app.swBuf);
        if (g_app.diffBuf) {
            sprintf(name, "capture_%04d_diff.ppm", g_app.captureCounter);
            savePPM(name, w, h, g_app.diffBuf);
        }
        g_app.captureCounter++;
    }

    appLog("[COMPARE] %s a=%d b=%d mean=%.3f max=%d pct8=%.2f pct32=%.2f mismatch=%d\n",
           label ? label : "", a, b, g_app.lastCompare.mean, (int)g_app.lastCompare.maxv,
           g_app.lastCompare.pct8, g_app.lastCompare.pct32, g_app.lastCompare.mismatch);

    sprintf(flags, "fog=%d;spec=%d;tex=%d;texmat=%d;2side=%d;lview=%d;lights=%d;grid=%d",
            g_app.opt.fogEnabled ? 1 : 0, g_app.opt.specular ? 1 : 0,
            g_app.opt.textureEnabled ? 1 : 0, g_app.opt.texMatrixEnabled ? 1 : 0,
            g_app.opt.twoSided ? 1 : 0, g_app.opt.localViewer ? 1 : 0,
            g_app.opt.lightCount, g_app.gridSize);
    if (g_app.csvFile) {
        now = time(NULL);
        fprintf(g_app.csvFile, "%ld,%d,%d,%s,%.3f,%d,%.2f,%.2f,%d,%d,%s\n",
                (long)now, a, b, label ? label : "", g_app.lastCompare.mean,
                (int)g_app.lastCompare.maxv, g_app.lastCompare.pct8,
                g_app.lastCompare.pct32, g_app.lastCompare.mismatch,
                g_app.preset, flags);
        fflush(g_app.csvFile);
    }
}

void appSaveScreenshot() {
    char name[96];
    int w = g_app.width;
    int h = g_app.height;
    if (!g_app.hwBuf) return;
    glFinish();
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, g_app.hwBuf);
    sprintf(name, "screenshot_%04d.ppm", g_app.captureCounter);
    if (savePPM(name, w, h, g_app.hwBuf)) {
        appLog("[SHOT] %s preset=%d\n", name, g_app.preset);
        g_app.captureCounter++;
    }
}
