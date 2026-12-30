#include "../lib/accounting.h"
#include <stdio.h>
//
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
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

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '/' || date[7] != '/') {
        return false;
    }
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) {
            return false;
        }
    }

    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (month < 1 || month > 12) {
        return false;
    }

    const bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    const int daysInMonth[] = {31, leapYear ? 29 : 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};
    return day >= 1 && day <= daysInMonth[month - 1];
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

bool parseLegacyNamedRecord(const std::string& line, AccountingRecord& record) {
    constexpr const char* namePrefix = "Name: ";
    constexpr const char* amountMarker = ", Amount: ";
    constexpr const char* dateMarker = ", Date: ";
    constexpr const char* noteMarker = ", Description: ";
    if (line.compare(0, std::char_traits<char>::length(namePrefix), namePrefix) != 0) {
        return false;
    }

    const std::size_t amountAt = line.find(amountMarker);
    const std::size_t dateAt = amountAt == std::string::npos
        ? std::string::npos : line.find(dateMarker, amountAt + std::char_traits<char>::length(amountMarker));
    const std::size_t noteAt = dateAt == std::string::npos
        ? std::string::npos : line.find(noteMarker, dateAt + std::char_traits<char>::length(dateMarker));
    if (amountAt == std::string::npos || dateAt == std::string::npos || noteAt == std::string::npos) {
        return false;
    }

    const std::string item = line.substr(std::char_traits<char>::length(namePrefix),
                                         amountAt - std::char_traits<char>::length(namePrefix));
    const std::string amountText = line.substr(amountAt + std::char_traits<char>::length(amountMarker),
                                               dateAt - amountAt - std::char_traits<char>::length(amountMarker));
    const std::string dateText = line.substr(dateAt + std::char_traits<char>::length(dateMarker),
                                             noteAt - dateAt - std::char_traits<char>::length(dateMarker));
    const std::string note = line.substr(noteAt + std::char_traits<char>::length(noteMarker));

    try {
        std::size_t parsedCharacters = 0;
        const double amount = std::stod(amountText, &parsedCharacters);
        if (parsedCharacters != amountText.size() || !std::isfinite(amount)) return false;

        int day = 0;
        int month = 0;
        int year = 0;
        char extra = '\0';
        if (std::sscanf(dateText.c_str(), "%d/%d/%d%c", &day, &month, &year, &extra) != 3) {
            return false;
        }

        std::ostringstream normalizedDate;
        normalizedDate << std::setw(4) << std::setfill('0') << year << '/'
                       << std::setw(2) << std::setfill('0') << month << '/'
                       << std::setw(2) << std::setfill('0') << day;
        record = {normalizedDate.str(), item.empty() ? "未命名項目" : item, amount, note};
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

double normalizedAmount(double amount) {
    if (!std::isfinite(amount)) {
        throw std::invalid_argument("Amount must be a finite number.");
    }
    const double cents = amount * 100.0;
    if (!std::isfinite(cents)) {
        throw std::invalid_argument("Amount is too large.");
    }
    return std::round(cents) / 100.0;
}

void addToTotals(PeriodTotals& totals, double amount) {
    if (amount >= 0.0) {
        totals.income += amount;
    } else {
        totals.expenses += -amount;
    }
}
}

Account::Account(const char* name) : name_(name), storagePath_(kStoragePath) {
    storageReady_ = loadRecords();
}

void Account::addRecord(double amount, const std::string& item, const std::string& note) {
    if (!storageReady_) {
        throw std::runtime_error("Unable to read accounting records.");
    }
    if (item.empty()) {
        throw std::invalid_argument("Item name cannot be empty.");
    }

    AccountingRecord record{currentDate(), item, normalizedAmount(amount), note};
    records_.insert(records_.begin(), std::move(record));
    if (!saveRecords()) {
        records_.erase(records_.begin());
        throw std::runtime_error("Unable to save accounting record.");
    }
}

void Account::updateRecord(std::size_t index, const std::string& date, double amount,
                           const std::string& item, const std::string& note) {
    if (!storageReady_) {
        throw std::runtime_error("Unable to read accounting records.");
    }
    if (index >= records_.size()) {
        throw std::out_of_range("Selected record does not exist.");
    }
    if (!isValidDate(date) || item.empty()) {
        throw std::invalid_argument("Date and item are required.");
    }

    const AccountingRecord previous = records_[index];
    records_[index] = {date, item, normalizedAmount(amount), note};
    if (!saveRecords()) {
        records_[index] = previous;
        throw std::runtime_error("Unable to save accounting record.");
    }
}

void Account::deleteRecord(std::size_t index) {
    if (!storageReady_) {
        throw std::runtime_error("Unable to read accounting records.");
    }
    if (index >= records_.size()) {
        throw std::out_of_range("Selected record does not exist.");
    }

    const AccountingRecord removed = records_[index];
    records_.erase(records_.begin() + static_cast<std::ptrdiff_t>(index));
    if (!saveRecords()) {
        records_.insert(records_.begin() + static_cast<std::ptrdiff_t>(index), removed);
        throw std::runtime_error("Unable to save accounting records.");
    }
}

double Account::calculateTotal() const {
    double total = 0.0;
    for (const AccountingRecord& record : records_) {
        total += record.amount;
    }
    return total;
}

PeriodTotals Account::todayTotals() const {
    const std::string date = currentDate();
    PeriodTotals totals;
    for (const AccountingRecord& record : records_) {
        if (record.date == date) {
            addToTotals(totals, record.amount);
        }
    }
    return totals;
}

PeriodTotals Account::currentMonthTotals() const {
    const std::string month = currentDate().substr(0, 7);
    PeriodTotals totals;
    for (const AccountingRecord& record : records_) {
        if (record.date.compare(0, 7, month) == 0) {
            addToTotals(totals, record.amount);
        }
    }
    return totals;
}

std::string Account::todayDate() const {
    return currentDate();
}

const std::vector<AccountingRecord>& Account::records() const {
    return records_;
}

bool Account::loadRecords() {
    std::ifstream input(storagePath_);
    if (!input) {
        std::error_code error;
        const bool fileExists = std::filesystem::exists(storagePath_, error);
        return !error && !fileExists;
    }

    std::vector<AccountingRecord> loadedRecords;
    bool hasLegacyAmountOnlyRecords = false;
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        AccountingRecord oldRecord;
        if (parseLegacyNamedRecord(line, oldRecord)) {
            loadedRecords.push_back(std::move(oldRecord));
            continue;
        }

        std::istringstream row(line);
        std::string date;
        std::string amountToken;
        std::string item;
        std::string note;
        std::string extra;
        double amount = 0.0;

        if (row >> date >> amountToken) {
            if (!parseAmountToken(amountToken, amount)) {
                return false;
            }
            row >> std::ws;
            if (!row.eof()) {
                if (!(row >> std::quoted(item) >> std::quoted(note))) {
                    return false;
                }
                row >> std::ws;
                if (!row.eof()) {
                    return false;
                }
            }
            if (item.empty()) item = "未命名項目";
            loadedRecords.push_back({date, item, amount, note});
            continue;
        }

        std::istringstream legacyRow(line);
        if (!(legacyRow >> amount) || (legacyRow >> extra) || !std::isfinite(amount)) {
            return false;
        }
        hasLegacyAmountOnlyRecords = true;
        loadedRecords.push_back({"日期未記錄", "未命名項目", amount, ""});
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
               << std::setprecision(2) << record.amount << ' '
               << std::quoted(record.item) << ' ' << std::quoted(record.note) << '\n';
        if (!output) {
            return false;
        }
    }
    return true;
}
