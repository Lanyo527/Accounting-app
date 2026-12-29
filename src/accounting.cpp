#include "../lib/accounting.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <ctime>
#include <utility>

namespace {
constexpr const char* kStoragePath = "accounting_records.txt";

std::string currentDate() {
    const std::time_t now = std::time(nullptr);
    const std::tm* localTime = std::localtime(&now);
    if (localTime == nullptr) {
        throw std::runtime_error("Unable to determine the current date.");
    }

    char date[11] = {};
    if (std::strftime(date, sizeof(date), "%Y/%m/%d", localTime) == 0) {
        throw std::runtime_error("Unable to format the current date.");
    }
    return date;
}

bool parseAmountToken(const std::string& token, double& amount) {
    if (token.size() < 2 || token.front() != '$') {
        return false;
    }

    try {
        std::size_t parsedCharacters = 0;
        amount = std::stod(token.substr(1), &parsedCharacters);
        return parsedCharacters == token.size() - 1 && std::isfinite(amount);
    } catch (const std::exception&) {
        return false;
    }
}
}

Account::Account(const char* name) : name_(name), storagePath_(kStoragePath) {
    storageReady_ = loadRecords();
}

void Account::addRecord(double amount) {
    if (!std::isfinite(amount)) {
        throw std::invalid_argument("Record amount must be a finite number.");
    }

    const double cents = amount * 100.0;
    if (!std::isfinite(cents)) {
        throw std::invalid_argument("Record amount is too large.");
    }
    amount = std::round(cents) / 100.0;
    if (amount == 0.0) {
        amount = 0.0; // Normalize negative zero for consistent display and storage.
    }

    AccountingRecord record{currentDate(), amount};
    if (!storageReady_) {
        throw std::runtime_error("Unable to save accounting record.");
    }
    records_.insert(records_.begin(), std::move(record));
    if (!saveRecords()) {
        records_.erase(records_.begin());
        throw std::runtime_error("Unable to save accounting record.");
    }
}

double Account::calculateTotal() const {
    double total = 0.0;
    for (const AccountingRecord& record : records_) {
        total += record.amount;
    }
    return total;
}

const std::vector<AccountingRecord>& Account::records() const {
    return records_;
}

bool Account::loadRecords() {
    std::ifstream input(storagePath_);
    if (!input) {
        std::error_code error;
        const bool fileExists = std::filesystem::exists(storagePath_, error);
        return !error && !fileExists; // Only a missing file means a new account.
    }

    std::vector<AccountingRecord> loadedRecords;
    bool hasLegacyAmountOnlyRecords = false;
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        std::istringstream row(line);
        std::string date;
        std::string amountToken;
        std::string extra;
        double amount = 0.0;
        if (row >> date >> amountToken) {
            if ((row >> extra) || !parseAmountToken(amountToken, amount)) {
                return false;
            }
            loadedRecords.push_back({date, amount});
            continue;
        }

        // Keep amount-only records created by earlier versions of the app.
        std::istringstream legacyRow(line);
        if (!(legacyRow >> amount) || (legacyRow >> extra) || !std::isfinite(amount)) {
            return false;
        }
        hasLegacyAmountOnlyRecords = true;
        loadedRecords.push_back({"日期未記錄", amount});
    }
    if (!input.eof()) {
        return false;
    }

    if (hasLegacyAmountOnlyRecords) {
        std::reverse(loadedRecords.begin(), loadedRecords.end());
    }
    records_ = std::move(loadedRecords);
    return true;
}

bool Account::saveRecords() const {
    const std::string temporaryPath = storagePath_ + ".tmp";
    if (!writeRecords(temporaryPath)) {
        std::error_code ignored;
        std::filesystem::remove(temporaryPath, ignored);
        return false;
    }

    std::error_code error;
    std::filesystem::rename(temporaryPath, storagePath_, error);
    if (!error) {
        return true;
    }

    const std::string backupPath = storagePath_ + ".bak";
    error.clear();
    std::filesystem::remove(backupPath, error);
    error.clear();
    std::filesystem::rename(storagePath_, backupPath, error);
    if (error) {
        std::error_code ignored;
        std::filesystem::remove(temporaryPath, ignored);
        return false;
    }

    error.clear();
    std::filesystem::rename(temporaryPath, storagePath_, error);
    if (error) {
        std::error_code restoreError;
        std::filesystem::rename(backupPath, storagePath_, restoreError);
        std::error_code ignored;
        std::filesystem::remove(temporaryPath, ignored);
        return false;
    }

    std::error_code ignored;
    std::filesystem::remove(backupPath, ignored);
    return true;
}

bool Account::writeRecords(const std::string& path) const {
    std::ofstream output(path, std::ios::trunc);
    if (!output) {
        return false;
    }

    for (const AccountingRecord& record : records_) {
        output << record.date << "  $" << std::showpos << std::fixed
               << std::setprecision(2) << record.amount << '\n';
        if (!output) {
            return false;
        }
    }
    return true;
}
