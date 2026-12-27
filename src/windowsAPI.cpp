#include "../lib/windowsAPI.h"

#include <cstring>
#define ID_BUTTON_ADD 1001
/* This is where all the input to the window goes to */
LRESULT CALLBACK WndProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam) {
    switch (Message) {
        case WM_CREATE://button and static text
            CreateWindowExA(
                0, "STATIC", "budget system",
                WS_CHILD | WS_VISIBLE,
                20, 20, 240, 30,
                hwnd, nullptr, GetModuleHandleA(nullptr), nullptr
            );

            CreateWindowExA(
                0, "BUTTON", "new recorder",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                20, 70, 120, 35,
                hwnd, (HMENU)ID_BUTTON_ADD,
                GetModuleHandleA(nullptr), nullptr
            );
            return 0;
        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BUTTON_ADD) {
                MessageBoxA(hwnd, "按鈕已按下", "訊息", MB_OK);
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProc(hwnd, Message, wParam, lParam);
    }
}

/* Create the window and process its messages. */
int runWindow() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASSEX wc;
    HWND hwnd;
    MSG msg;

    std::memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "WindowClass";
    wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wc.hIconSm = LoadIconA(NULL, IDI_APPLICATION);

    if (!RegisterClassExA(&wc)) {
        MessageBoxA(NULL, "Window Registration Failed!", "Error!",
                   MB_ICONEXCLAMATION | MB_OK);
        return 1;
    }

    hwnd = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        "WindowClass",
        "Accounting App",
        WS_VISIBLE | WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        600,
        800,
        NULL,
        NULL,
        hInstance,
        NULL);

    if (hwnd == NULL) {
        MessageBoxA(NULL, "Window Creation Failed!", "Error!",
                   MB_ICONEXCLAMATION | MB_OK);
        return 1;
    }

    int result;
    while ((result = GetMessage(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return result == -1 ? 1 : static_cast<int>(msg.wParam);
}

