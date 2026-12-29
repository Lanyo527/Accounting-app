#include "../lib/windowsAPI.h"
#include "../lib/app.h"

#include <cwchar>
#include <cstring>
#include <exception>

namespace {
constexpr int ID_AMOUNT_INPUT = 1001; 
constexpr int ID_SAVE_RECORD = 1002;
constexpr int ID_RECORD_LIST = 1003;

HWND amountInput = nullptr;
HWND balanceLabel = nullptr;
HWND recordList = nullptr;

void redrawBalance(double total) {
    if (balanceLabel == nullptr) {
        return;
    }

    wchar_t text[80];
    std::swprintf(text, sizeof(text) / sizeof(text[0]), L"目前結餘：%.2f", total);
    SetWindowTextW(balanceLabel, text);
}

Account account("Personal");
AppController appController(account, redrawBalance);

void appendRecordRow(const AccountingRecord& record) {
    if (recordList == nullptr) {
        return;
    }

    const int dateLength = MultiByteToWideChar(
        CP_UTF8, 0, record.date.c_str(), -1, nullptr, 0);
    if (dateLength <= 0) {
        return;
    }

    std::wstring date(static_cast<std::size_t>(dateLength), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, record.date.c_str(), -1, date.data(), dateLength);
    date.pop_back(); // Remove the null terminator included by the conversion call.

    wchar_t amountText[64] = {};
    std::swprintf(amountText, sizeof(amountText) / sizeof(amountText[0]),
                  L"  $%+.2f", record.amount);
    const std::wstring row = date + amountText;
    const LRESULT index = SendMessageW(
        recordList, LB_INSERTSTRING, 0, reinterpret_cast<LPARAM>(row.c_str()));
    if (index != LB_ERR && index != LB_ERRSPACE) {
        SendMessageW(recordList, LB_SETTOPINDEX, 0, 0);
    }
}

void redrawRecordHistory() {
    const auto& records = account.records();
    for (auto record = records.rbegin(); record != records.rend(); ++record) {
        appendRecordRow(*record);
    }
}
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            CreateWindowExW(
                0, L"STATIC", L"收支記帳系統",
                WS_CHILD | WS_VISIBLE,
                20, 20, 240, 30,
                hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);

            balanceLabel = CreateWindowExW(
                0, L"STATIC", L"目前結餘：0.00",
                WS_CHILD | WS_VISIBLE,
                20, 60, 240, 30,
                hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            
            //CreateWindowExW( //新增收支
            CreateWindowExW(
                0, L"STATIC", L"金額：收入輸入正數，支出輸入負數",
                WS_CHILD | WS_VISIBLE,
                20, 105, 300, 25,
                hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);

            amountInput = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                20, 135, 180, 28,
                hwnd, reinterpret_cast<HMENU>(ID_AMOUNT_INPUT),
                GetModuleHandleW(nullptr), nullptr);

            CreateWindowExW(
                0, L"BUTTON", L"儲存收支",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                215, 135, 110, 28,
                hwnd, reinterpret_cast<HMENU>(ID_SAVE_RECORD),
                GetModuleHandleW(nullptr), nullptr);

            CreateWindowExW(
                0, L"STATIC", L"收支紀錄",
                WS_CHILD | WS_VISIBLE,
                20, 175, 200, 25,
                hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);

            recordList = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                20, 200, 520, 520,
                hwnd, reinterpret_cast<HMENU>(ID_RECORD_LIST),
                GetModuleHandleW(nullptr), nullptr);

            redrawBalance(account.calculateTotal());
            redrawRecordHistory();
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_SAVE_RECORD && HIWORD(wParam) == BN_CLICKED) {
                wchar_t amountText[64] = {};
                GetWindowTextW(amountInput, amountText, 64);

                wchar_t* end = nullptr;
                double amount = std::wcstod(amountText, &end);
                if (end == amountText || *end != L'\0') {
                    MessageBoxW(hwnd, L"請輸入有效金額。", L"輸入錯誤", MB_OK | MB_ICONWARNING);
                    return 0;
                }

                try {
                    appController.handle(AppEvent::SaveRecord, amount);
                    appendRecordRow(account.records().front());
                    SetWindowTextW(amountInput, L"");
                } catch (const std::exception&) {
                    MessageBoxW(hwnd, L"記帳資料無法讀取或儲存，請檢查資料檔與程式資料夾權限。",
                                L"儲存失敗", MB_OK | MB_ICONERROR);
                }
            }
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

int runWindow() {
    HINSTANCE hInstance = GetModuleHandleW(nullptr);
    WNDCLASSEXW windowClass;
    MSG message;

    std::memset(&windowClass, 0, sizeof(windowClass));
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = WndProc;
    windowClass.hInstance = hInstance;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = L"WindowClass";
    windowClass.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hIconSm = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));

    if (!RegisterClassExW(&windowClass)) {
        MessageBoxW(nullptr, L"視窗註冊失敗。", L"錯誤", MB_ICONEXCLAMATION | MB_OK);
        return 1;
    }

    HWND hwnd = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"WindowClass",
        L"Accounting App",
        WS_VISIBLE | WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        600,
        800,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (hwnd == nullptr) {
        MessageBoxW(nullptr, L"視窗建立失敗。", L"錯誤", MB_ICONEXCLAMATION | MB_OK);
        return 1;
    }

    int result;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return result == -1 ? 1 : static_cast<int>(message.wParam);
}
