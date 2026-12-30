# 收支記帳系統

以 C++17 和 Windows API 製作的課程期末專題，用來輸入收支金額並顯示目前結餘。

## 程式架構

```text
main.cpp 啟動視窗  
→ windowsAPI.cpp 接收使用者輸入與按鈕事件
→ app.cpp 判斷狀態並呼叫 accounting.cpp
→ accounting.cpp 計算結餘並回傳數字
→ app.cpp 透過 callback 通知 windowsAPI.cpp 更新畫面 
```

## 模組分工

| 檔案 | 負責內容 |
| --- | --- |
| `src/main.cpp` | 程式入口，啟動視窗 |
| `src/windowsAPI.cpp` | 建立視窗、讀取金額輸入、接收儲存事件、更新結餘標籤 |
| `lib/windowsAPI.h` | 宣告視窗啟動函式 |
| `src/app.cpp` | 管理目前狀態、呼叫記帳功能、通知介面更新 |
| `lib/app.h` | 宣告狀態、事件與控制器介面 |
| `src/accounting.cpp` | 記錄金額並計算目前結餘 |
| `lib/accounting.h` | 宣告記帳資料與計算介面 |

## 組員分工

- **115360225 藍謙祐**：主流程、模組整合與錯誤修正
- **115360242 林榆豈**：記帳資料與計算功能
- **115360249 楊禮綱**：Windows API 視窗介面

## 目前功能與限制

- 可新增收支，輸入品項、金額與備註；正數為收入，負數為支出。
- 可查看紀錄列表，選取紀錄進入編輯頁修改日期、品項、金額和備註，也可刪除紀錄。
- 顯示本日與本月的收入、支出，以及目前結餘。
- 紀錄儲存在 `accounting_records.txt`；舊版資料格式仍可載入。

## 編譯與執行

需要 Windows、C++17 和 MinGW-w64 `g++`，且 `g++` 與 `gdb` 要加入系統 `PATH`。在專案根目錄開啟 PowerShell：

```powershell
g++ -std=c++17 -finput-charset=UTF-8 -g .\src\main.cpp .\src\windowsAPI.cpp .\src\app.cpp .\src\accounting.cpp -o .\build\main.exe
.\build\main.exe
```

在 Visual Studio Code 可按 `Ctrl+Shift+B` 建置，或按 `F5` 啟動偵錯。

## 專案文件

- `工作分配.md`：組員工作分配與 GitHub／Codex 操作方式
- `流程圖.png`：專題流程圖
- `規範與參考文件/`：期末專題規範與評量表
- `.vscode/`：Visual Studio Code 建置與偵錯設定