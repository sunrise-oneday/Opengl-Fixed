// main.cpp - 完全修复版本
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <gl/glaux.h>
#include "BulkLight.h"
#include <iostream>

// 全局变量
BulkLight bulkLight;
HDC hDC = NULL;
HGLRC hRC = NULL;
HWND hWnd = NULL;
bool active = true;
bool fullscreen = false;
int windowWidth = 800;
int windowHeight = 600;

// 函数声明
bool InitGL(int Width, int Height);
bool CreateGLWindow(LPCWSTR title, int width, int height, bool fullscreenflag);
void Cleanup();
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// 初始化 OpenGL
bool InitGL(int Width, int Height) {
    glViewport(0, 0, Width, Height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (GLfloat)Width / (GLfloat)Height, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    bulkLight.init(Width, Height);
    return true;
}

// 创建 OpenGL 窗口 - 完全 Unicode 版本
bool CreateGLWindow(LPCWSTR title, int width, int height, bool fullscreenflag) {
    fullscreen = fullscreenflag;
    DWORD dwExStyle;
    DWORD dwStyle;

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = (WNDPROC)WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"OpenGLWinClass";
    wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);

    if (!RegisterClassExW(&wc)) {
        MessageBoxW(NULL, L"Failed To Register The Window Class.", L"ERROR", MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    if (fullscreen) {
        DEVMODEW dmScreenSettings = { 0 };
        dmScreenSettings.dmSize = sizeof(dmScreenSettings);
        dmScreenSettings.dmPelsWidth = width;
        dmScreenSettings.dmPelsHeight = height;
        dmScreenSettings.dmBitsPerPel = 32;
        dmScreenSettings.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;

        if (ChangeDisplaySettingsW(&dmScreenSettings, CDS_FULLSCREEN) != DISP_CHANGE_SUCCESSFUL) {
            if (MessageBoxW(NULL, L"The Requested Fullscreen Mode Is Not Supported!\nSwitch To Windowed Mode Instead?", L"NeHe GL", MB_YESNO | MB_ICONEXCLAMATION) == IDYES) {
                fullscreen = false;
            }
            else {
                MessageBoxW(NULL, L"Program Will Now Close.", L"ERROR", MB_OK | MB_ICONSTOP);
                return false;
            }
        }
    }

    if (fullscreen) {
        dwExStyle = WS_EX_APPWINDOW;
        dwStyle = WS_POPUP;
        ShowCursor(FALSE);
    }
    else {
        dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;
        dwStyle = WS_OVERLAPPEDWINDOW;
    }

    RECT WindowRect;
    WindowRect.left = 0;
    WindowRect.right = width;
    WindowRect.top = 0;
    WindowRect.bottom = height;

    AdjustWindowRectEx(&WindowRect, dwStyle, FALSE, dwExStyle);

    if (!(hWnd = CreateWindowExW(
        dwExStyle,
        L"OpenGLWinClass",
        title,
        WS_CLIPSIBLINGS | WS_CLIPCHILDREN | dwStyle,
        0, 0,
        WindowRect.right - WindowRect.left,
        WindowRect.bottom - WindowRect.top,
        NULL,
        NULL,
        GetModuleHandle(NULL),
        NULL))) {
        Cleanup();
        MessageBoxW(NULL, L"Window Creation Error.", L"ERROR", MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    static PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR),
        1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA,
        32,
        0, 0, 0, 0, 0, 0,
        0,
        0,
        0,
        0, 0, 0, 0,
        24,
        8,
        0,
        PFD_MAIN_PLANE,
        0,
        0, 0, 0
    };

    if (!(hDC = GetDC(hWnd))) {
        Cleanup();
        MessageBoxW(NULL, L"Can't Create A GL Device Context.", L"ERROR", MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    int PixelFormat;
    if (!(PixelFormat = ChoosePixelFormat(hDC, &pfd))) {
        Cleanup();
        MessageBoxW(NULL, L"Can't Find A Suitable PixelFormat.", L"ERROR", MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    if (!SetPixelFormat(hDC, PixelFormat, &pfd)) {
        Cleanup();
        MessageBoxW(NULL, L"Can't Set The PixelFormat.", L"ERROR", MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    if (!(hRC = wglCreateContext(hDC))) {
        Cleanup();
        MessageBoxW(NULL, L"Can't Create A GL Rendering Context.", L"ERROR", MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    if (!wglMakeCurrent(hDC, hRC)) {
        Cleanup();
        MessageBoxW(NULL, L"Can't Activate The GL Rendering Context.", L"ERROR", MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    ShowWindow(hWnd, SW_SHOW);
    SetForegroundWindow(hWnd);
    SetFocus(hWnd);
    InitGL(width, height);

    return true;
}

// 窗口消息处理函数
LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_ACTIVATE:
        active = !HIWORD(wParam);
        return 0;

    case WM_SYSCOMMAND:
        if ((wParam == SC_SCREENSAVE) || (wParam == SC_MONITORPOWER))
            return 0;
        break;

    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;

    case WM_KEYDOWN:
        switch (wParam) {
        case VK_ESCAPE:
            PostQuitMessage(0);
            return 0;
        case VK_F1:
            Cleanup();
            fullscreen = !fullscreen;
            if (!CreateGLWindow(L"BulkLight - Volume Lighting Demo", windowWidth, windowHeight, fullscreen)) {
                return 0;
            }
            break;
        }
        return 0;

    case WM_SIZE:
        windowWidth = LOWORD(lParam);
        windowHeight = HIWORD(lParam);
        if (hRC) {
            InitGL(windowWidth, windowHeight);
        }
        return 0;
    }

    return DefWindowProcW(hWnd, uMsg, wParam, lParam);
}

// 资源清理
void Cleanup() {
    bulkLight.CleanUp();

    if (hRC) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(hRC);
        hRC = NULL;
    }

    if (hDC && hWnd) {
        ReleaseDC(hWnd, hDC);
        hDC = NULL;
    }

    if (hWnd) {
        DestroyWindow(hWnd);
        hWnd = NULL;
    }

    UnregisterClassW(L"OpenGLWinClass", GetModuleHandle(NULL));

    if (fullscreen) {
        ChangeDisplaySettingsW(NULL, 0);
        ShowCursor(TRUE);
    }
}

// Windows 应用程序入口点
int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    MSG msg;
    bool done = false;

    // 询问是否全屏
    fullscreen = (MessageBoxW(NULL,
        L"Would You Like To Run In Fullscreen Mode?",
        L"Start FullScreen?",
        MB_YESNO | MB_ICONQUESTION) == IDYES);

    // 创建 OpenGL 窗口
    if (!CreateGLWindow(L"BulkLight - Volume Lighting Demo", 800, 600, fullscreen)) {
        return 0;
    }

    // 显示控制信息到调试输出
    OutputDebugStringW(L"BulkLight Volume Lighting Demo\n");
    OutputDebugStringW(L"Controls:\n");
    OutputDebugStringW(L"  LEFT/RIGHT Arrow - Rotate view\n");
    OutputDebugStringW(L"  Q/E - Decrease/Increase light samples\n");
    OutputDebugStringW(L"  A/D - Decrease/Increase light decay\n");
    OutputDebugStringW(L"  Z/C - Decrease/Increase light exposure\n");
    OutputDebugStringW(L"  ESC - Quit\n");
    OutputDebugStringW(L"  F1 - Toggle fullscreen\n");

    // 主消息循环
    while (!done) {
        if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                done = true;
            }
            else {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        else {
            if (active && !fullscreen) {
                // 窗口模式下，检查窗口是否最小化
                if (IsIconic(hWnd)) {
                    Sleep(100);
                }
                else {
                    bulkLight.Keyboardcontrol();
                    bulkLight.Render();
                    SwapBuffers(hDC);
                }
            }
            else {
                // 全屏模式
                bulkLight.Keyboardcontrol();
                bulkLight.Render();
                SwapBuffers(hDC);
            }
        }
    }

    // 清理资源
    Cleanup();
    return (int)msg.wParam;
}