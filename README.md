# 收支記帳系統

「sss收支記帳系統sss」是以 C++ 和 Windows API 開發的課程期末專題，目標是記錄日常收入與支出，並查看個人收支狀況。

## 規劃功能

- 新增收入或支出紀錄，包含日期、金額、分類與備註
- 查詢、修改及刪除收支紀錄
- 依月份統計收入、支出與結餘
- 依分類查看支出，協助掌握花費去向
- 將紀錄儲存至檔案，並於下次啟動時載入

## 環境需求

- Windows
- 支援 C++17 的 `g++`（例如 MinGW-w64）

## 編譯與執行

在專案根目錄開啟 PowerShell：

```powershell
g++ -std=c++17 -g .\src\main.cpp .\src\windowsAPI.cpp -o .\build\main.exe
.\build\main.exe
```

在 Visual Studio Code 可按 `Ctrl+Shift+B` 建置，或按 `F5` 啟動偵錯。

## Windows API 介面控制項

Win32 視窗中的文字標籤和按鈕可用 `CreateWindowExA` 建立。建議在 `WndProc` 收到 `WM_CREATE` 時建立控制項，讓它們隨主視窗建立一次。控制項的座標和尺寸以主視窗左上角為原點，依序指定 `x`、`y`、寬度和高度。

例如，以下程式碼建立標籤與按鈕：

```cpp
#define ID_BUTTON_ADD 1001

case WM_CREATE:
    CreateWindowExA(
        0, "STATIC", "收支記帳系統",
        WS_CHILD | WS_VISIBLE,
        20, 20, 240, 30,
        hwnd, nullptr, GetModuleHandleA(nullptr), nullptr
    );

    CreateWindowExA(
        0, "BUTTON", "新增紀錄",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        20, 70, 120, 35,
        hwnd, (HMENU)ID_BUTTON_ADD,
        GetModuleHandleA(nullptr), nullptr
    );
    return 0;
```

按鈕被點擊時，視窗程序會收到 `WM_COMMAND`。透過按鈕 ID 判斷操作，再執行對應功能：

```cpp
case WM_COMMAND:
    if (LOWORD(wParam) == ID_BUTTON_ADD) {
        MessageBoxA(hwnd, "按鈕已按下", "訊息", MB_OK);
    }
    return 0;
```

`STATIC` 用來顯示文字，`BUTTON` 用來建立按鈕。每個按鈕應使用不同 ID；新增多個按鈕時，可在 `WM_COMMAND` 中依 ID 分別處理。上述程式碼是介面控制項的使用示例，目前尚未整合進專案程式。

## 專案檔案

- `src/main.cpp`：C++ 程式入口，呼叫視窗模組
- `src/windowsAPI.cpp`：Windows API 視窗建立與訊息處理
- `lib/windowsAPI.h`：視窗模組宣告
- `build/`：編譯後執行檔的輸出位置
- `.vscode/`：Visual Studio Code 的 C/C++ 編輯器、建置與偵錯設定
- `高階程式語言實習final project 規範.pdf`：期末專題規範
- `高階程式語言實習_期末評量表說明.pdf`、`高階語言實習_期末評量表.pdf`：評量表相關文件

## 開發進度

目前已建立 Win32 空白視窗程式骨架；收支功能與上述介面控制項仍待實作。
