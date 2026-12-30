#include "../lib/app.h"

#include <stdexcept>

AppController::AppController(Account& account, AppChangedCallback redrawApp)
    : account_(account), redrawApp_(redrawApp) {}

void AppController::handle(AppEvent event, std::size_t recordIndex,
                           const RecordInput& input) {
    switch (event) {
        case AppEvent::OpenAdd:
            currentState_ = AppState::AddForm;
            if (redrawApp_ != nullptr) redrawApp_();
            return;

        case AppEvent::OpenEdit:
            if (recordIndex >= account_.records().size()) {
                throw std::out_of_range("Select a record to edit.");
            }
            selectedIndex_ = recordIndex;
            currentState_ = AppState::EditForm;
            if (redrawApp_ != nullptr) redrawApp_();
            return;

        case AppEvent::DeleteRecord:
            account_.deleteRecord(recordIndex);
            currentState_ = AppState::RecordList;
            if (redrawApp_ != nullptr) redrawApp_();
            return;

        case AppEvent::SaveRecord:
            if (currentState_ == AppState::AddForm) {
                account_.addRecord(input.amount, input.item, input.note);
            } else if (currentState_ == AppState::EditForm) {
                account_.updateRecord(selectedIndex_, input.date, input.amount,
                                      input.item, input.note);
            } else {
                throw std::logic_error("There is no open record form.");
            }
            currentState_ = AppState::RecordList;
            if (redrawApp_ != nullptr) redrawApp_();
            return;

        case AppEvent::Cancel:
            currentState_ = AppState::RecordList;
            if (redrawApp_ != nullptr) redrawApp_();
            return;
    }
}

AppState AppController::state() const {
    return currentState_;
}

const Account& AppController::account() const {
    return account_;
}

const AccountingRecord* AppController::selectedRecord() const {
    if (currentState_ != AppState::EditForm || selectedIndex_ >= account_.records().size()) {
        return nullptr;
    }
    return &account_.records()[selectedIndex_];
}
