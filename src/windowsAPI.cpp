#include "../lib/windowsAPI.h"
#include "../lib/app.h"

#include <cwchar>
#include <cstring>
#include <exception>
#include <string>

namespace {
constexpr int ID_RECORD_LIST = 1001;
constexpr int ID_ADD_RECORD = 1002;
constexpr int ID_EDIT_RECORD = 1003;
constexpr int ID_DELETE_RECORD = 1004;
constexpr int ID_DATE_INPUT = 1005;
constexpr int ID_ITEM_INPUT = 1006;
constexpr int ID_AMOUNT_INPUT = 1007;
constexpr int ID_NOTE_INPUT = 1008;
constexpr int ID_SAVE_RECORD = 1009;
constexpr int ID_CANCEL_EDIT = 1010;

HWND balanceLabel = nullptr;
HWND todaySummaryLabel = nullptr;
HWND monthSummaryLabel = nullptr;
HWND recordList = nullptr;
HWND formTitle = nullptr;
HWND dateLabel = nullptr;
HWND itemLabel = nullptr;
HWND amountLabel = nullptr;
HWND noteLabel = nullptr;
HWND dateInput = nullptr;
HWND itemInput = nullptr;
HWND amountInput = nullptr;
HWND noteInput = nullptr;
HWND saveButton = nullptr;
HWND cancelButton = nullptr;
HWND addButton = nullptr;
HWND editButton = nullptr;
HWND deleteButton = nullptr;

std::wstring toWide(const std::string& value) {
    if (value.empty()) return L"";
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    if (size <= 0) return L"";
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, result.data(), size);
    result.pop_back();
    return result;
}

std::string toUtf8(const std::wstring& value) {
    if (value.empty()) return "";
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1,
                                         nullptr, 0, nullptr, nullptr);
    if (size <= 0) return "";
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1,
                        result.data(), size, nullptr, nullptr);
    result.pop_back();
    return result;
}

std::wstring controlText(HWND control) {
    const int length = GetWindowTextLengthW(control);
    std::wstring result(static_cast<std::size_t>(length) + 1, L'\0');
    GetWindowTextW(control, result.data(), length + 1);
    result.resize(static_cast<std::size_t>(length));
    return result;
}

void setText(HWND control, const std::wstring& value) {
    SetWindowTextW(control, value.c_str());
}

void showControl(HWND control, bool visible) {
    ShowWindow(control, visible ? SW_SHOW : SW_HIDE);
}


Account account("Personal");
void redrawApp();
AppController appController(account, redrawApp);

void redrawApp() {
    const PeriodTotals today = account.todayTotals();
    const PeriodTotals month = account.currentMonthTotals();
    wchar_t text[160];

    std::swprintf(text, sizeof(text) / sizeof(text[0]),
                  L"本日收入：$%.2f    本日支出：$%.2f",
                  today.income, today.expenses);
    setText(todaySummaryLabel, text);

    std::swprintf(text, sizeof(text) / sizeof(text[0]),
                  L"本月收入：$%.2f    本月支出：$%.2f",
                  month.income, month.expenses);
    setText(monthSummaryLabel, text);

    std::swprintf(text, sizeof(text) / sizeof(text[0]), L"目前結餘：$%.2f",
                  account.calculateTotal());
    setText(balanceLabel, text);

    SendMessageW(recordList, LB_RESETCONTENT, 0, 0);
    for (const AccountingRecord& record : account.records()) {
        wchar_t amount[48];
        std::swprintf(amount, sizeof(amount) / sizeof(amount[0]), L"%+.2f", record.amount);
        const std::wstring row = toWide(record.date) + L" |  品項: " + toWide(record.item) +
            L"  |  $ " + amount + L"  |  : " + toWide(record.note);
        SendMessageW(recordList, LB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(row.c_str()));
    }

    const bool listPage = appController.state() == AppState::RecordList;
    showControl(balanceLabel, listPage);
    showControl(todaySummaryLabel, listPage);
    showControl(monthSummaryLabel, listPage);
    showControl(recordList, listPage);
    showControl(addButton, listPage);
    showControl(editButton, listPage);
    showControl(deleteButton, listPage);

    showControl(formTitle, !listPage);
    showControl(dateLabel, !listPage);
    showControl(itemLabel, !listPage);
    showControl(amountLabel, !listPage);
    showControl(noteLabel, !listPage);
    showControl(dateInput, !listPage);
    showControl(itemInput, !listPage);
    showControl(amountInput, !listPage);
    showControl(noteInput, !listPage);
    showControl(saveButton, !listPage);
    showControl(cancelButton, !listPage);

    if (!listPage) {
        const AccountingRecord* selected = appController.selectedRecord();
        if (selected != nullptr) {
            setText(formTitle, L"編輯收支紀錄");
            setText(dateInput, toWide(selected->date));
            setText(itemInput, toWide(selected->item));
            std::swprintf(text, sizeof(text) / sizeof(text[0]), L"%.2f", selected->amount);
            setText(amountInput, text);
            setText(noteInput, toWide(selected->note));
        } else {
            setText(formTitle, L"新增收支紀錄");
            setText(dateInput, toWide(account.todayDate()));
            setText(itemInput, L"");
            setText(amountInput, L"");
            setText(noteInput, L"");
        }
    }
}

bool selectedRecordIndex(std::size_t& index) {
    const LRESULT selection = SendMessageW(recordList, LB_GETCURSEL, 0, 0);
    if (selection == LB_ERR) {
        MessageBoxW(nullptr, L"請先選擇一筆紀錄。", L"提醒", MB_OK | MB_ICONINFORMATION);
        return false;
    }
    index = static_cast<std::size_t>(selection);
    return true;
}

bool readForm(RecordInput& input) {
    input.date = toUtf8(controlText(dateInput));
    input.item = toUtf8(controlText(itemInput));
    input.note = toUtf8(controlText(noteInput));

    const std::wstring amountText = controlText(amountInput);
    wchar_t* end = nullptr;
    input.amount = std::wcstod(amountText.c_str(), &end);
    if (amountText.empty() || end == amountText.c_str() || *end != L'\0') {
        MessageBoxW(nullptr, L"請輸入有效金額。", L"輸入錯誤", MB_OK | MB_ICONWARNING);
        return false;
    }
    if (input.item.empty()) {
        MessageBoxW(nullptr, L"請輸入品項。", L"輸入錯誤", MB_OK | MB_ICONWARNING);
        return false;
    }
    return true;
}
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            balanceLabel = CreateWindowExW(
                0, L"STATIC", L"目前結餘：0.00", WS_CHILD | WS_VISIBLE,
                20, 20, 300, 28, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            todaySummaryLabel = CreateWindowExW(
                0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                20, 55, 520, 25, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            monthSummaryLabel = CreateWindowExW(
                0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                20, 85, 520, 25, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            recordList = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                20, 120, 700, 430, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RECORD_LIST)),
                GetModuleHandleW(nullptr), nullptr);
            addButton = CreateWindowExW(
                0, L"BUTTON", L"新增紀錄", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                20, 565, 110, 32, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ADD_RECORD)),
                GetModuleHandleW(nullptr), nullptr);
            editButton = CreateWindowExW(
                0, L"BUTTON", L"編輯選取", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                140, 565, 110, 32, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT_RECORD)),
                GetModuleHandleW(nullptr), nullptr);
            deleteButton = CreateWindowExW(
                0, L"BUTTON", L"刪除選取", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                260, 565, 110, 32, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DELETE_RECORD)),
                GetModuleHandleW(nullptr), nullptr);

            formTitle = CreateWindowExW(
                0, L"STATIC", L"", WS_CHILD,
                20, 20, 300, 28, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            dateLabel = CreateWindowExW(0, L"STATIC", L"日期\n（YYYY/MM/DD）", WS_CHILD,
                20, 65, 150, 48, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            dateInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | ES_AUTOHSCROLL, 180, 65, 360, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DATE_INPUT)),
                GetModuleHandleW(nullptr), nullptr);
            itemLabel = CreateWindowExW(0, L"STATIC", L"品項", WS_CHILD,
                20, 120, 150, 24, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            itemInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | ES_AUTOHSCROLL, 180, 120 , 360, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ITEM_INPUT)),
                GetModuleHandleW(nullptr), nullptr);
            amountLabel = CreateWindowExW(0, L"STATIC", L"金額\n支出請輸入負數", WS_CHILD,
                20, 150, 150, 48, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            amountInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | ES_AUTOHSCROLL, 180, 150, 360, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_AMOUNT_INPUT)),
                GetModuleHandleW(nullptr), nullptr);
            noteLabel = CreateWindowExW(0, L"STATIC", L"備註", WS_CHILD,
                20, 200, 150, 24, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            noteInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | ES_AUTOHSCROLL, 180, 200, 360, 28, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_NOTE_INPUT)),
                GetModuleHandleW(nullptr), nullptr);
            saveButton = CreateWindowExW(0, L"BUTTON", L"儲存", WS_CHILD | BS_PUSHBUTTON,
                180, 230, 100, 32, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SAVE_RECORD)),
                GetModuleHandleW(nullptr), nullptr);
            cancelButton = CreateWindowExW(0, L"BUTTON", L"取消", WS_CHILD | BS_PUSHBUTTON,
                295, 230, 100, 32, hwnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_CANCEL_EDIT)),
                GetModuleHandleW(nullptr), nullptr);

            redrawApp();
            return 0;

        case WM_COMMAND:
            try {
                if (LOWORD(wParam) == ID_ADD_RECORD && HIWORD(wParam) == BN_CLICKED) {
                    appController.handle(AppEvent::OpenAdd);
                } else if (LOWORD(wParam) == ID_EDIT_RECORD && HIWORD(wParam) == BN_CLICKED) {
                    std::size_t index = 0;
                    if (selectedRecordIndex(index)) appController.handle(AppEvent::OpenEdit, index);
                } else if (LOWORD(wParam) == ID_DELETE_RECORD && HIWORD(wParam) == BN_CLICKED) {
                    std::size_t index = 0;
                    if (selectedRecordIndex(index) &&
                        MessageBoxW(hwnd, L"確定刪除選取的紀錄？", L"確認刪除",
                                    MB_YESNO | MB_ICONWARNING) == IDYES) {
                        appController.handle(AppEvent::DeleteRecord, index);
                    }
                } else if (LOWORD(wParam) == ID_SAVE_RECORD && HIWORD(wParam) == BN_CLICKED) {
                    RecordInput input;
                    if (readForm(input)) appController.handle(AppEvent::SaveRecord, 0, input);
                } else if (LOWORD(wParam) == ID_CANCEL_EDIT && HIWORD(wParam) == BN_CLICKED) {
                    appController.handle(AppEvent::Cancel);
                } else if (LOWORD(wParam) == ID_RECORD_LIST && HIWORD(wParam) == LBN_DBLCLK) {
                    std::size_t index = 0;
                    if (selectedRecordIndex(index)) appController.handle(AppEvent::OpenEdit, index);
                }
            } catch (const std::exception&) {
                MessageBoxW(hwnd, L"紀錄讀取或儲存失敗，請檢查資料檔與資料夾權限。",
                            L"操作失敗", MB_OK | MB_ICONERROR);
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
    windowClass.lpszClassName = L"AccountingWindowClass";
    windowClass.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hIconSm = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));

    if (!RegisterClassExW(&windowClass)) {
        MessageBoxW(nullptr, L"視窗註冊失敗。", L"錯誤", MB_ICONEXCLAMATION | MB_OK);
        return 1;
    }

    HWND hwnd = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"AccountingWindowClass",
        L"收支記帳系統",
        WS_VISIBLE | WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        780,
        680,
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
