# C++ 期末專題

本專案是「高階程式語言實習」期末專題的 C++ 開發目錄。目前程式入口位於 `src/main.cpp`，執行時會輸出 `Hello world`。

## 專案內容

- `src/main.cpp`：程式入口與目前的示範輸出。
- `build/`：編譯後執行檔的輸出位置；目前包含 `main.exe`。
- `.vscode/`：Visual Studio Code 的 C/C++ 編輯器、建置與偵錯設定。
- `高階程式語言實習final project 規範.pdf`：期末專題規範。
- `高階程式語言實習_期末評量表說明.pdf`、`高階語言實習_期末評量表.pdf`：評量表相關文件。

## 環境需求

- Windows
- 支援 C++17 的 `g++`（例如 MinGW-w64）

## 編譯與執行

在專案根目錄開啟 PowerShell：

```powershell
g++ -std=c++17 -g .\src\main.cpp -o .\build\main.exe
.\build\main.exe
```

預期輸出：

```text
Hello world
```

也可以在 Visual Studio Code 開啟專案資料夾，選取 C++ 檔案後執行預設建置工作；目前設定會將執行檔輸出至 `build` 資料夾。

## 目前狀態

目前 `src/main.cpp` 僅有簡單的 Hello World 範例，尚未實作期末專題功能。請依專案規範 PDF 補上題目需求、操作方式與功能說明。
