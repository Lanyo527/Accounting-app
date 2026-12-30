#ifndef ACCOUNTING_H
#define ACCOUNTING_H
#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>

struct AccountingRecord {
    std::string date;
    std::string item;
    double amount;
    std::string note;
};

struct PeriodTotals {
    double income = 0.0;
    double expenses = 0.0;
};

class Account {
public:
    explicit Account(const char* name);

    void addRecord(double amount, const std::string& item, const std::string& note);
    void updateRecord(std::size_t index, const std::string& date, double amount,
                      const std::string& item, const std::string& note);
    void deleteRecord(std::size_t index);

    double calculateTotal() const;
    PeriodTotals todayTotals() const;
    PeriodTotals currentMonthTotals() const;
    std::string todayDate() const;
    const std::vector<AccountingRecord>& records() const;

private:
    bool loadRecords();
    bool saveRecords() const;
    bool writeRecords(const std::string& path) const;

    std::string name_;
    std::vector<AccountingRecord> records_;
    std::string storagePath_;
    bool storageReady_ = true;
};

#endif
