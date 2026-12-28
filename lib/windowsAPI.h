#ifndef WINDOWS_API_H
#define WINDOWS_API_H
#include <windows.h>

int runWindow();
LRESULT CALLBACK WndProc(HWND hwnd, UINT Message, WPARAM wParam, LPARAM lParam);

#endif
