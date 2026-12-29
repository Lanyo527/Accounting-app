#ifndef ACCOUNTING_H
#define ACCOUNTING_H

#include <string>
#include <vector>

struct AccountingRecord {
    std::string date;
    double amount;
};

class Account {
public:
    explicit Account(const char* name);

    void addRecord(double amount);
    double calculateTotal() const;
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
