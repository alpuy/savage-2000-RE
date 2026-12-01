#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include "app.h"

static const char* kWndClass = "S3TLTestWnd";
static int g_pfIndex = 0;
static int g_pfColor = 0;
static int g_pfDepth = 0;
static int g_pfStencil = 0;

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        ValidateRect(hwnd, NULL);
        return 0;
    case WM_SETCURSOR:
        SetCursor(LoadCursor(NULL, IDC_ARROW));
        return TRUE;
    case WM_KEYDOWN:
        appHandleKey((int)wParam, shift);
        return 0;
    case WM_SYSKEYDOWN:
        if (wParam == VK_F10) {
            appHandleKey(VK_F10, shift);
            return 0;
        }
        break;
    case WM_CLOSE:
        /* Let the main loop release the GL context and buffers before the
           window is destroyed. */
        g_app.running = false;
        return 0;
    case WM_DESTROY:
        g_app.running = false;
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static bool setupPixelFormat(HDC hdc) {
    PIXELFORMATDESCRIPTOR pfd;
    int pf;
    ZeroMemory(&pfd, sizeof(pfd));
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;
    pf = ChoosePixelFormat(hdc, &pfd);
    if (pf == 0) {
        pfd.cColorBits = 16;
        pfd.cDepthBits = 16;
        pfd.cStencilBits = 0;
        pf = ChoosePixelFormat(hdc, &pfd);
    }
    if (pf == 0) return false;
    if (!SetPixelFormat(hdc, pf, &pfd)) return false;
    DescribePixelFormat(hdc, pf, sizeof(pfd), &pfd);
    g_pfIndex = pf;
    g_pfColor = (int)pfd.cColorBits;
    g_pfDepth = (int)pfd.cDepthBits;
    g_pfStencil = (int)pfd.cStencilBits;
    return true;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSA wc;
    RECT rc;
    DWORD style;
    HWND hwnd;
    HDC hdc;
    HGLRC hglrc;
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    LARGE_INTEGER freq, start, now;
    DWORD startTick;
    bool qpc;
    double lastTime = 0.0;
    bool done = false;

    (void)hPrevInstance;
    (void)lpCmdLine;

    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = kWndClass;
    if (!RegisterClassA(&wc)) return 0;

    style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    rc.left = 0;
    rc.top = 0;
    rc.right = APP_W;
    rc.bottom = APP_H;
    AdjustWindowRect(&rc, style, FALSE);

    hwnd = CreateWindowExA(0, kWndClass, "Savage 2000 S3TL test",
                           style, CW_USEDEFAULT, CW_USEDEFAULT,
                           rc.right - rc.left, rc.bottom - rc.top,
                           NULL, NULL, hInstance, NULL);
    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    hdc = GetDC(hwnd);
    if (!hdc) {
        DestroyWindow(hwnd);
        return 0;
    }
    if (!setupPixelFormat(hdc)) {
        MessageBoxA(hwnd, "No suitable OpenGL pixel format.", "S3TL test", MB_OK | MB_ICONERROR);
        ReleaseDC(hwnd, hdc);
        DestroyWindow(hwnd);
        return 0;
    }
    hglrc = wglCreateContext(hdc);
    if (!hglrc) {
        MessageBoxA(hwnd, "wglCreateContext failed. Is the OpenGL ICD installed?", "S3TL test", MB_OK | MB_ICONERROR);
        ReleaseDC(hwnd, hdc);
        DestroyWindow(hwnd);
        return 0;
    }
    if (!wglMakeCurrent(hdc, hglrc)) {
        MessageBoxA(hwnd, "wglMakeCurrent failed.", "S3TL test", MB_OK | MB_ICONERROR);
        wglDeleteContext(hglrc);
        ReleaseDC(hwnd, hdc);
        DestroyWindow(hwnd);
        return 0;
    }

    appInit(hInstance, hwnd, hdc, hglrc, APP_W, APP_H);
    appLog("[PIXELFORMAT] index=%d color=%d depth=%d stencil=%d\n",
           g_pfIndex, g_pfColor, g_pfDepth, g_pfStencil);

    qpc = (QueryPerformanceFrequency(&freq) && freq.QuadPart > 0 && QueryPerformanceCounter(&start)) ? true : false;
    startTick = GetTickCount();

    while (!done) {
        double t, dt;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                done = true;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (done || !g_app.running) break;

        if (qpc) {
            QueryPerformanceCounter(&now);
            t = (double)(now.QuadPart - start.QuadPart) / (double)freq.QuadPart;
        } else {
            DWORD tick = GetTickCount();
            t = (double)(tick - startTick) / 1000.0;
        }
        dt = t - lastTime;
        lastTime = t;

        appUpdate(dt);
        appRender();

        if (g_app.benchPhase == 1 || g_app.benchPhase == 2) {
            if ((g_app.benchFrames % 30) == 1) glFlush();
        } else {
            SwapBuffers(hdc);
        }
    }

    appShutdown();
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hglrc);
    ReleaseDC(hwnd, hdc);
    DestroyWindow(hwnd);
    UnregisterClassA(kWndClass, hInstance);
    return (int)msg.wParam;
}
