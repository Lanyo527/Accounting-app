#ifndef ACCOUNTING_H
#define ACCOUNTING_H
#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>

struct Date {
    int day;
    int month;
    int year;
};

struct bill {
    std::string name;
    double amount;
    Date date;
    std::string description;
};
class Account {
public:
    explicit Account(const char* name);

    void addRecord(double amount);
    double calculateTotal() const;
    double calculateTotalForMonth(int month, int year) const;
    void addBill(const std::string& name, double amount, const Date& date, const std::string& description);
    void newRecord(const std::string& name, double amount, const Date& date, const std::string& description);
private:
    std::string name_;
    std::vector<double> amounts_;
    std::string description_;
    std::vector<bill> bills_;
    FILE* recordFile_;
};

#endif
