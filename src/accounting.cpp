#include "../lib/accounting.h"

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
