class Transaction {
  constructor(type, amount, balanceAfter, timestamp = new Date().toISOString()) {
    this.type = type;
    this.amount = amount;
    this.balanceAfter = balanceAfter;
    this.timestamp = timestamp;
  }

  toString() {
    const ts = new Date(this.timestamp).toLocaleString();
    return `[${ts}] ${this.type.padEnd(20, " ")} Amount: ${this.amount.toFixed(2)} | Balance: ${this.balanceAfter.toFixed(2)}`;
  }
}

class Account {
  constructor(accountNumber, holderName, openingBalance = 0) {
    if (openingBalance < 0) {
      throw new Error("Opening balance cannot be negative.");
    }

    this.accountNumber = accountNumber;
    this.holderName = holderName;
    this.balance = openingBalance;
    this.transactions = [];
    this.lastInterestAppliedYear = null;

    if (openingBalance > 0) {
      this.recordTransaction("Opening Balance", openingBalance);
    }
  }

  recordTransaction(type, amount) {
    this.transactions.push(new Transaction(type, amount, this.balance));
  }

  deposit(amount) {
    if (amount <= 0) {
      throw new Error("Deposit amount must be greater than 0.");
    }
    this.balance += amount;
    this.recordTransaction("Deposit", amount);
  }

  withdraw() {
    throw new Error("withdraw must be overridden.");
  }

  calculateInterest() {
    throw new Error("calculateInterest must be overridden.");
  }

  applyInterest() {
    const currentYear = new Date().getFullYear();
    if (this.lastInterestAppliedYear === currentYear) {
      return { interest: 0, applied: false };
    }

    const interest = this.calculateInterest();
    if (interest > 0) {
      this.balance += interest;
      this.recordTransaction("Interest Credited", interest);
    }
    this.lastInterestAppliedYear = currentYear;
    return { interest, applied: true };
  }

  miniStatement() {
    const lines = [
      `Account No.: ${this.accountNumber}`,
      `Holder    : ${this.holderName}`,
      `Type      : ${this.constructor.name}`,
      `Balance   : ${this.balance.toFixed(2)}`,
      "Transactions:"
    ];

    if (this.transactions.length === 0) {
      lines.push("  No transactions yet.");
    } else {
      this.transactions.forEach((tx) => lines.push(`  ${tx.toString()}`));
    }

    return lines.join("\n");
  }
}

class SavingsAccount extends Account {
  constructor(accountNumber, holderName, openingBalance = 0, interestRate = 0.04, minimumBalance = 500) {
    super(accountNumber, holderName, openingBalance);
    if (interestRate < 0) {
      throw new Error("Interest rate cannot be negative.");
    }
    if (minimumBalance < 0) {
      throw new Error("Minimum balance cannot be negative.");
    }
    this.interestRate = interestRate;
    this.minimumBalance = minimumBalance;
  }

  withdraw(amount) {
    if (amount <= 0) {
      throw new Error("Withdraw amount must be greater than 0.");
    }
    if (this.balance - amount < this.minimumBalance) {
      throw new Error(`Cannot withdraw. Minimum balance ${this.minimumBalance.toFixed(2)} required.`);
    }
    this.balance -= amount;
    this.recordTransaction("Withdraw", amount);
  }

  calculateInterest() {
    return this.balance * this.interestRate;
  }
}

class CurrentAccount extends Account {
  constructor(accountNumber, holderName, openingBalance = 0, overdraftLimit = 1000) {
    super(accountNumber, holderName, openingBalance);
    if (overdraftLimit < 0) {
      throw new Error("Overdraft limit cannot be negative.");
    }
    this.overdraftLimit = overdraftLimit;
  }

  withdraw(amount) {
    if (amount <= 0) {
      throw new Error("Withdraw amount must be greater than 0.");
    }
    if (this.balance - amount < -this.overdraftLimit) {
      throw new Error(`Overdraft limit exceeded. Max overdraft ${this.overdraftLimit.toFixed(2)}.`);
    }
    this.balance -= amount;
    this.recordTransaction("Withdraw", amount);
  }

  calculateInterest() {
    return 0;
  }
}

class BankingAccountManagementSystem {
  constructor() {
    this.accounts = new Map();
  }

  normalizeAccountNumber(accountNumber) {
    const normalized = String(accountNumber ?? "").trim();
    if (!/^\d+$/.test(normalized)) {
      throw new Error("Account number must contain digits only.");
    }
    return normalized;
  }

  ensureNotExists(accountNumber) {
    accountNumber = this.normalizeAccountNumber(accountNumber);
    if (this.accounts.has(accountNumber)) {
      throw new Error(`Account ${accountNumber} already exists.`);
    }
    return accountNumber;
  }

  getAccount(accountNumber) {
    accountNumber = this.normalizeAccountNumber(accountNumber);
    if (!this.accounts.has(accountNumber)) {
      throw new Error(`Account ${accountNumber} not found.`);
    }
    return this.accounts.get(accountNumber);
  }

  createSavingsAccount(accountNumber, holderName, openingBalance, interestRate, minimumBalance) {
    accountNumber = this.ensureNotExists(accountNumber);
    this.accounts.set(accountNumber, new SavingsAccount(accountNumber, holderName, openingBalance, interestRate, minimumBalance));
  }

  createCurrentAccount(accountNumber, holderName, openingBalance, overdraftLimit) {
    accountNumber = this.ensureNotExists(accountNumber);
    this.accounts.set(accountNumber, new CurrentAccount(accountNumber, holderName, openingBalance, overdraftLimit));
  }

  deposit(accountNumber, amount) {
    this.getAccount(accountNumber).deposit(amount);
  }

  withdraw(accountNumber, amount) {
    this.getAccount(accountNumber).withdraw(amount);
  }

  deleteAccount(accountNumber) {
    accountNumber = this.normalizeAccountNumber(accountNumber);
    if (!this.accounts.has(accountNumber)) {
      throw new Error(`Account ${accountNumber} not found.`);
    }
    this.accounts.delete(accountNumber);
  }

  applyInterestToAllAccounts() {
    const report = [];
    this.accounts.forEach((acc, accNo) => {
      const result = acc.applyInterest();
      report.push({
        accountNumber: accNo,
        accountType: acc.constructor.name,
        interest: result.interest,
        applied: result.applied
      });
    });
    return report;
  }

  statement(accountNumber) {
    return this.getAccount(accountNumber).miniStatement();
  }
}

const STORAGE_KEY = "banking_system_state_v1";

function serializeBank(bank) {
  const accounts = [];
  bank.accounts.forEach((acc) => {
    accounts.push({
      kind: acc.constructor.name,
      accountNumber: acc.accountNumber,
      holderName: acc.holderName,
      balance: acc.balance,
      interestRate: acc.interestRate,
      minimumBalance: acc.minimumBalance,
      overdraftLimit: acc.overdraftLimit,
      lastInterestAppliedYear: acc.lastInterestAppliedYear,
      transactions: acc.transactions.map((tx) => ({
        type: tx.type,
        amount: tx.amount,
        balanceAfter: tx.balanceAfter,
        timestamp: tx.timestamp
      }))
    });
  });
  return { accounts };
}

function restoreAccountTransactions(account, txList) {
  account.transactions = txList.map((tx) => new Transaction(tx.type, tx.amount, tx.balanceAfter, tx.timestamp));
}

function deserializeBank(data) {
  const bank = new BankingAccountManagementSystem();
  const accounts = Array.isArray(data?.accounts) ? data.accounts : [];

  accounts.forEach((a) => {
    let account;
    if (a.kind === "SavingsAccount") {
      account = new SavingsAccount(a.accountNumber, a.holderName, 0, Number(a.interestRate ?? 0.04), Number(a.minimumBalance ?? 500));
    } else {
      account = new CurrentAccount(a.accountNumber, a.holderName, 0, Number(a.overdraftLimit ?? 1000));
    }

    account.balance = Number(a.balance ?? 0);
    account.lastInterestAppliedYear = Number.isInteger(a.lastInterestAppliedYear) ? a.lastInterestAppliedYear : null;
    restoreAccountTransactions(account, Array.isArray(a.transactions) ? a.transactions : []);
    bank.accounts.set(account.accountNumber, account);
  });

  return bank;
}

function hasAccountForHolderByType(bank, holderName, typeName) {
  const normalizedHolderName = holderName.trim().toLowerCase();
  for (const acc of bank.accounts.values()) {
    if (acc.constructor.name === typeName && acc.holderName.trim().toLowerCase() === normalizedHolderName) {
      return true;
    }
  }
  return false;
}

function getNextAvailableAccountNumber(bank, startingNumber) {
  let current = Number(startingNumber);
  while (bank.accounts.has(String(current))) {
    current += 1;
  }
  return String(current);
}

function migrateBankData(bank) {
  let changed = false;
  const riyaAccountNumbers = [];

  bank.accounts.forEach((account, accNo) => {
    if (String(account.holderName ?? "").trim().toLowerCase() === "riya") {
      riyaAccountNumbers.push(accNo);
    }
  });

  riyaAccountNumbers.forEach((accNo) => {
    bank.accounts.delete(accNo);
    changed = true;
  });

  const holderName = "Shivam Kumar";
  if (!hasAccountForHolderByType(bank, holderName, "SavingsAccount")) {
    const savingsAccNo = getNextAvailableAccountNumber(bank, 3001);
    bank.createSavingsAccount(savingsAccNo, holderName, 10000, 0.05, 1000);
    changed = true;
  }

  if (!hasAccountForHolderByType(bank, holderName, "CurrentAccount")) {
    const currentAccNo = getNextAvailableAccountNumber(bank, 3002);
    bank.createCurrentAccount(currentAccNo, holderName, 5000, 2000);
    changed = true;
  }

  return changed;
}

function loadBank() {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (!raw) {
      return new BankingAccountManagementSystem();
    }
    const bank = deserializeBank(JSON.parse(raw));
    if (migrateBankData(bank)) {
      saveBank(bank);
    }
    return bank;
  } catch (err) {
    console.error("Failed to load bank state", err);
    return new BankingAccountManagementSystem();
  }
}

function saveBank(bank) {
  localStorage.setItem(STORAGE_KEY, JSON.stringify(serializeBank(bank)));
}

function seedDemoData(bank) {
  if (bank.accounts.size > 0) {
    return false;
  }

  bank.createSavingsAccount("3001", "Shivam Kumar", 10000, 0.05, 1000);
  bank.createCurrentAccount("3002", "Shivam Kumar", 5000, 2000);
  return true;
}

window.BankingCore = {
  BankingAccountManagementSystem,
  loadBank,
  saveBank,
  seedDemoData
};
