#include "../lib/app.h"
#include <iostream>
#include <chrono>

int getday() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm* local_time = std::localtime(&now_time);
    return local_time->tm_mday;
}
int getmonth() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm* local_time = std::localtime(&now_time);
    return local_time->tm_mon + 1; // tm_mon is zero-based
}
int getyear() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm* local_time = std::localtime(&now_time);
    return local_time->tm_year + 1900; // tm_year is years since 1900
}

AppController::AppController(Account& account, BalanceChangedCallback redrawBalance)
    : account_(account), redrawBalance_(redrawBalance) {}

void AppController::handle(AppEvent event, double amount) {
    switch (currentState_) {
        case AppState::MainMenu:
            if (event == AppEvent::ClickAdd) {
                currentState_ = AppState::AddForm;
            }
            break;

        case AppState::AddForm:
            if (event == AppEvent::SaveRecord) {

                account_.addRecord(amount);
                redrawBalance_(account_.calculateTotal());
                account_.newRecord("Record", amount, {getday(), getmonth(), getyear()}, "Added from AddForm");
            } else if (event == AppEvent::ClickBack) {
                currentState_ = AppState::MainMenu;
            }
            break;
    }
}

AppState AppController::state() const {
    return currentState_;
}
