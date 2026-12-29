#ifndef APP_H
#define APP_H

#include "accounting.h"


enum class AppState {
    MainMenu,
    AddForm
};

enum class AppEvent {
    ClickAdd,
    SaveRecord,
    ClickBack
};

using BalanceChangedCallback = void (*)(double);

class AppController {
public:
    AppController(Account& account, BalanceChangedCallback redrawBalance);

    void handle(AppEvent event, double amount = 0.0);
    AppState state() const;

private:
    Account& account_;
    BalanceChangedCallback redrawBalance_;
    AppState currentState_ = AppState::AddForm;
};

#endif
