#include "../lib/app.h"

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
            } else if (event == AppEvent::ClickBack) {
                currentState_ = AppState::MainMenu;
            }
            break;
    }
}

AppState AppController::state() const {
    return currentState_;
}
