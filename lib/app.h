#ifndef APP_H
#define APP_H

#include "accounting.h"

#include <cstddef>
#include <string>
 
struct RecordInput {
    std::string date;
    std::string item;
    double amount = 0.0;
    std::string note; 
};

enum class AppState {
    RecordList,
    AddForm,
    EditForm
};

enum class AppEvent {
    OpenAdd,
    OpenEdit,
    DeleteRecord,
    SaveRecord,
    Cancel
};

using AppChangedCallback = void (*)();

class AppController {
public:
    AppController(Account& account, AppChangedCallback redrawApp);

    void handle(AppEvent event, std::size_t recordIndex = 0,
                const RecordInput& input = RecordInput{});
    AppState state() const;
    const Account& account() const;
    const AccountingRecord* selectedRecord() const;

private:
    Account& account_;
    AppChangedCallback redrawApp_;
    AppState currentState_ = AppState::RecordList;
    std::size_t selectedIndex_ = 0;
};

#endif
