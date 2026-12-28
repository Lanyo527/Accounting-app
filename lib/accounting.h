#ifndef ACCOUNTING_H
#define ACCOUNTING_H

#include <string>
#include <vector>

class Account {
public:
    explicit Account(const char* name);

    void addRecord(double amount);
    double calculateTotal() const;

private:
    std::string name_;
    std::vector<double> amounts_;
};

#endif
