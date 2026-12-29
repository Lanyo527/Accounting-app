#include "../lib/accounting.h"
#include <stdio.h>
//
Account::Account(const char* name) : name_(name) {}

void Account::addRecord(double amount) {
    amounts_.push_back(amount);
}

double Account::calculateTotal() const {
    double total = 0.0;
    for (double amount : amounts_) {
        total += amount;
    }
    return total;
}

double Account::calculateTotalForMonth(int month, int year) const {
    double total = 0.0;
    for (const bill& b : bills_) {
        if (b.date.month == month && b.date.year == year) {
            total += b.amount;
        }
    }
    return total;
}

void Account::addBill(const std::string& name, double amount, const Date& date, const std::string& description) {
    bills_.push_back({name, amount, date, description});
    
}

void Account::newRecord(const std::string& name, double amount, const Date& date, const std::string& description) {
    recordFile_ = fopen("save\\records.txt", "a");
    if (recordFile_) {
        fprintf(recordFile_, "Name: %s, Amount: %.2f, Date: %d/%d/%d, Description: %s\n", name.c_str(), amount, date.day, date.month, date.year, description.c_str());
        fclose(recordFile_);
    }
    else {
        // Handle file opening error
        fprintf(stderr, "Error opening records.txt for writing.\n");
    }
}
