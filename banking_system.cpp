<<<<<<< HEAD
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct Transaction {
    std::string transactionType;
    double amount;
    double balanceAfter;
    std::time_t timestamp;

    std::string toString() const {
        std::tm localTime{};
        std::tm* localTimePtr = std::localtime(&timestamp);
        if (localTimePtr != nullptr) {
            localTime = *localTimePtr;
        }

        std::ostringstream out;
        out << "[" << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S") << "] "
            << std::left << std::setw(22) << transactionType << " "
            << "Amount: " << std::right << std::setw(10) << std::fixed << std::setprecision(2)
            << amount << " | Balance: " << std::setw(10) << balanceAfter;
        return out.str();
    }
};

class Account {
public:
    Account(std::string accountNumber, std::string holderName, double openingBalance)
        : accountNumber_(std::move(accountNumber)),
          holderName_(std::move(holderName)),
          balance_(openingBalance) {
        if (openingBalance < 0) {
            throw std::invalid_argument("Opening balance cannot be negative.");
        }

        if (openingBalance > 0) {
            recordTransaction("Opening Balance", openingBalance);
        }
    }

    virtual ~Account() = default;

    void deposit(double amount) {
        if (amount <= 0) {
            throw std::invalid_argument("Deposit amount must be greater than 0.");
        }
        balance_ += amount;
        recordTransaction("Deposit", amount);
    }

    virtual void withdraw(double amount) = 0;
    virtual double calculateInterest() const = 0;

    double applyInterest() {
        double interest = calculateInterest();
        if (interest > 0) {
            balance_ += interest;
            recordTransaction("Interest Credited", interest);
        }
        return interest;
    }

    std::string miniStatement() const {
        std::ostringstream out;
        out << "\nAccount No.: " << accountNumber_ << "\n";
        out << "Holder    : " << holderName_ << "\n";
        out << "Type      : " << getTypeName() << "\n";
        out << "Balance   : " << std::fixed << std::setprecision(2) << balance_ << "\n";
        out << "Transactions:\n";

        if (transactions_.empty()) {
            out << "  No transactions yet.\n";
        } else {
            for (const auto& tx : transactions_) {
                out << "  " << tx.toString() << "\n";
            }
        }

        return out.str();
    }

protected:
    double balance_;

    void recordTransaction(const std::string& type, double amount) {
        transactions_.push_back(
            Transaction{type, amount, balance_, std::chrono::system_clock::to_time_t(std::chrono::system_clock::now())});
    }

private:
    std::string accountNumber_;
    std::string holderName_;
    std::vector<Transaction> transactions_;

    virtual std::string getTypeName() const = 0;
};

class SavingsAccount : public Account {
public:
    SavingsAccount(std::string accountNumber,
                   std::string holderName,
                   double openingBalance,
                   double interestRate = 0.04,
                   double minimumBalance = 500.0)
        : Account(std::move(accountNumber), std::move(holderName), openingBalance),
          interestRate_(interestRate),
          minimumBalance_(minimumBalance) {
        if (interestRate < 0) {
            throw std::invalid_argument("Interest rate cannot be negative.");
        }
        if (minimumBalance < 0) {
            throw std::invalid_argument("Minimum balance cannot be negative.");
        }
    }

    void withdraw(double amount) override {
        if (amount <= 0) {
            throw std::invalid_argument("Withdraw amount must be greater than 0.");
        }
        if (balance_ - amount < minimumBalance_) {
            throw std::runtime_error("Cannot withdraw. Savings account minimum balance rule violated.");
        }

        balance_ -= amount;
        recordTransaction("Withdraw", amount);
    }

    double calculateInterest() const override {
        return balance_ * interestRate_;
    }

private:
    double interestRate_;
    double minimumBalance_;

    std::string getTypeName() const override {
        return "SavingsAccount";
    }
};

class CurrentAccount : public Account {
public:
    CurrentAccount(std::string accountNumber,
                   std::string holderName,
                   double openingBalance,
                   double overdraftLimit = 1000.0)
        : Account(std::move(accountNumber), std::move(holderName), openingBalance),
          overdraftLimit_(overdraftLimit) {
        if (overdraftLimit < 0) {
            throw std::invalid_argument("Overdraft limit cannot be negative.");
        }
    }

    void withdraw(double amount) override {
        if (amount <= 0) {
            throw std::invalid_argument("Withdraw amount must be greater than 0.");
        }
        if (balance_ - amount < -overdraftLimit_) {
            throw std::runtime_error("Overdraft limit exceeded.");
        }

        balance_ -= amount;
        recordTransaction("Withdraw", amount);
    }

    double calculateInterest() const override {
        return 0.0;
    }

private:
    double overdraftLimit_;

    std::string getTypeName() const override {
        return "CurrentAccount";
    }
};

class BankingAccountManagementSystem {
public:
    void createSavingsAccount(const std::string& accountNumber,
                              const std::string& holderName,
                              double openingBalance,
                              double interestRate = 0.04,
                              double minimumBalance = 500.0) {
        ensureAccountDoesNotExist(accountNumber);
        accounts_[accountNumber] = std::make_unique<SavingsAccount>(
            accountNumber, holderName, openingBalance, interestRate, minimumBalance);
    }

    void createCurrentAccount(const std::string& accountNumber,
                              const std::string& holderName,
                              double openingBalance,
                              double overdraftLimit = 1000.0) {
        ensureAccountDoesNotExist(accountNumber);
        accounts_[accountNumber] = std::make_unique<CurrentAccount>(
            accountNumber, holderName, openingBalance, overdraftLimit);
    }

    void deposit(const std::string& accountNumber, double amount) {
        getAccount(accountNumber).deposit(amount);
    }

    void withdraw(const std::string& accountNumber, double amount) {
        getAccount(accountNumber).withdraw(amount);
    }

    std::unordered_map<std::string, double> applyInterestToAllAccounts() {
        std::unordered_map<std::string, double> result;
        for (auto it = accounts_.begin(); it != accounts_.end(); ++it) {
            result[it->first] = it->second->applyInterest();
        }
        return result;
    }

    std::string showStatement(const std::string& accountNumber) {
        return getAccount(accountNumber).miniStatement();
    }

private:
    std::unordered_map<std::string, std::unique_ptr<Account>> accounts_;

    Account& getAccount(const std::string& accountNumber) {
        auto it = accounts_.find(accountNumber);
        if (it == accounts_.end()) {
            throw std::runtime_error("Account not found: " + accountNumber);
        }
        return *(it->second);
    }

    void ensureAccountDoesNotExist(const std::string& accountNumber) {
        if (accounts_.find(accountNumber) != accounts_.end()) {
            throw std::runtime_error("Account already exists: " + accountNumber);
        }
    }
};

int main() {
    try {
        BankingAccountManagementSystem bank;

        bank.createSavingsAccount("S001", "Aman", 10000, 0.05, 1000);
        bank.createCurrentAccount("C001", "Riya", 5000, 2000);

        bank.deposit("S001", 1500);
        bank.withdraw("S001", 2000);

        bank.withdraw("C001", 6500);
        bank.deposit("C001", 2000);

        auto interestSummary = bank.applyInterestToAllAccounts();

        std::cout << "Interest Applied:\n";
        for (auto it = interestSummary.begin(); it != interestSummary.end(); ++it) {
            std::cout << "  " << it->first << ": " << std::fixed << std::setprecision(2) << it->second << "\n";
        }

        std::cout << bank.showStatement("S001");
        std::cout << bank.showStatement("C001");
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
=======
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct Transaction {
    std::string transactionType;
    double amount;
    double balanceAfter;
    std::time_t timestamp;

    std::string toString() const {
        std::tm localTime{};
        std::tm* localTimePtr = std::localtime(&timestamp);
        if (localTimePtr != nullptr) {
            localTime = *localTimePtr;
        }

        std::ostringstream out;
        out << "[" << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S") << "] "
            << std::left << std::setw(22) << transactionType << " "
            << "Amount: " << std::right << std::setw(10) << std::fixed << std::setprecision(2)
            << amount << " | Balance: " << std::setw(10) << balanceAfter;
        return out.str();
    }
};

class Account {
public:
    Account(std::string accountNumber, std::string holderName, double openingBalance)
        : accountNumber_(std::move(accountNumber)),
          holderName_(std::move(holderName)),
          balance_(openingBalance) {
        if (openingBalance < 0) {
            throw std::invalid_argument("Opening balance cannot be negative.");
        }

        if (openingBalance > 0) {
            recordTransaction("Opening Balance", openingBalance);
        }
    }

    virtual ~Account() = default;

    void deposit(double amount) {
        if (amount <= 0) {
            throw std::invalid_argument("Deposit amount must be greater than 0.");
        }
        balance_ += amount;
        recordTransaction("Deposit", amount);
    }

    virtual void withdraw(double amount) = 0;
    virtual double calculateInterest() const = 0;

    double applyInterest() {
        double interest = calculateInterest();
        if (interest > 0) {
            balance_ += interest;
            recordTransaction("Interest Credited", interest);
        }
        return interest;
    }

    std::string miniStatement() const {
        std::ostringstream out;
        out << "\nAccount No.: " << accountNumber_ << "\n";
        out << "Holder    : " << holderName_ << "\n";
        out << "Type      : " << getTypeName() << "\n";
        out << "Balance   : " << std::fixed << std::setprecision(2) << balance_ << "\n";
        out << "Transactions:\n";

        if (transactions_.empty()) {
            out << "  No transactions yet.\n";
        } else {
            for (const auto& tx : transactions_) {
                out << "  " << tx.toString() << "\n";
            }
        }

        return out.str();
    }

protected:
    double balance_;

    void recordTransaction(const std::string& type, double amount) {
        transactions_.push_back(
            Transaction{type, amount, balance_, std::chrono::system_clock::to_time_t(std::chrono::system_clock::now())});
    }

private:
    std::string accountNumber_;
    std::string holderName_;
    std::vector<Transaction> transactions_;

    virtual std::string getTypeName() const = 0;
};

class SavingsAccount : public Account {
public:
    SavingsAccount(std::string accountNumber,
                   std::string holderName,
                   double openingBalance,
                   double interestRate = 0.04,
                   double minimumBalance = 500.0)
        : Account(std::move(accountNumber), std::move(holderName), openingBalance),
          interestRate_(interestRate),
          minimumBalance_(minimumBalance) {
        if (interestRate < 0) {
            throw std::invalid_argument("Interest rate cannot be negative.");
        }
        if (minimumBalance < 0) {
            throw std::invalid_argument("Minimum balance cannot be negative.");
        }
    }

    void withdraw(double amount) override {
        if (amount <= 0) {
            throw std::invalid_argument("Withdraw amount must be greater than 0.");
        }
        if (balance_ - amount < minimumBalance_) {
            throw std::runtime_error("Cannot withdraw. Savings account minimum balance rule violated.");
        }

        balance_ -= amount;
        recordTransaction("Withdraw", amount);
    }

    double calculateInterest() const override {
        return balance_ * interestRate_;
    }

private:
    double interestRate_;
    double minimumBalance_;

    std::string getTypeName() const override {
        return "SavingsAccount";
    }
};

class CurrentAccount : public Account {
public:
    CurrentAccount(std::string accountNumber,
                   std::string holderName,
                   double openingBalance,
                   double overdraftLimit = 1000.0)
        : Account(std::move(accountNumber), std::move(holderName), openingBalance),
          overdraftLimit_(overdraftLimit) {
        if (overdraftLimit < 0) {
            throw std::invalid_argument("Overdraft limit cannot be negative.");
        }
    }

    void withdraw(double amount) override {
        if (amount <= 0) {
            throw std::invalid_argument("Withdraw amount must be greater than 0.");
        }
        if (balance_ - amount < -overdraftLimit_) {
            throw std::runtime_error("Overdraft limit exceeded.");
        }

        balance_ -= amount;
        recordTransaction("Withdraw", amount);
    }

    double calculateInterest() const override {
        return 0.0;
    }

private:
    double overdraftLimit_;

    std::string getTypeName() const override {
        return "CurrentAccount";
    }
};

class BankingAccountManagementSystem {
public:
    void createSavingsAccount(const std::string& accountNumber,
                              const std::string& holderName,
                              double openingBalance,
                              double interestRate = 0.04,
                              double minimumBalance = 500.0) {
        ensureAccountDoesNotExist(accountNumber);
        accounts_[accountNumber] = std::make_unique<SavingsAccount>(
            accountNumber, holderName, openingBalance, interestRate, minimumBalance);
    }

    void createCurrentAccount(const std::string& accountNumber,
                              const std::string& holderName,
                              double openingBalance,
                              double overdraftLimit = 1000.0) {
        ensureAccountDoesNotExist(accountNumber);
        accounts_[accountNumber] = std::make_unique<CurrentAccount>(
            accountNumber, holderName, openingBalance, overdraftLimit);
    }

    void deposit(const std::string& accountNumber, double amount) {
        getAccount(accountNumber).deposit(amount);
    }

    void withdraw(const std::string& accountNumber, double amount) {
        getAccount(accountNumber).withdraw(amount);
    }

    std::unordered_map<std::string, double> applyInterestToAllAccounts() {
        std::unordered_map<std::string, double> result;
        for (auto it = accounts_.begin(); it != accounts_.end(); ++it) {
            result[it->first] = it->second->applyInterest();
        }
        return result;
    }

    std::string showStatement(const std::string& accountNumber) {
        return getAccount(accountNumber).miniStatement();
    }

private:
    std::unordered_map<std::string, std::unique_ptr<Account>> accounts_;

    Account& getAccount(const std::string& accountNumber) {
        auto it = accounts_.find(accountNumber);
        if (it == accounts_.end()) {
            throw std::runtime_error("Account not found: " + accountNumber);
        }
        return *(it->second);
    }

    void ensureAccountDoesNotExist(const std::string& accountNumber) {
        if (accounts_.find(accountNumber) != accounts_.end()) {
            throw std::runtime_error("Account already exists: " + accountNumber);
        }
    }
};

int main() {
    try {
        BankingAccountManagementSystem bank;

        bank.createSavingsAccount("S001", "Aman", 10000, 0.05, 1000);
        bank.createCurrentAccount("C001", "Riya", 5000, 2000);

        bank.deposit("S001", 1500);
        bank.withdraw("S001", 2000);

        bank.withdraw("C001", 6500);
        bank.deposit("C001", 2000);

        auto interestSummary = bank.applyInterestToAllAccounts();

        std::cout << "Interest Applied:\n";
        for (auto it = interestSummary.begin(); it != interestSummary.end(); ++it) {
            std::cout << "  " << it->first << ": " << std::fixed << std::setprecision(2) << it->second << "\n";
        }

        std::cout << bank.showStatement("S001");
        std::cout << bank.showStatement("C001");
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
>>>>>>> fdd239120743bac260e127cb685382d88df371fd
