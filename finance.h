#ifndef FINANCE_H
#define FINANCE_H

typedef struct {
    int id;
    char date[16];      // YYYY-MM-DD
    int type;           // 1: 收入, 2: 支出
    char category[32];  // 分類
    double amount;      // 金額
    char note[64];      // 備註
} Record;

double calc_total_income(const Record *records, int count);
double calc_total_expense(const Record *records, int count);
double calc_balance(const Record *records, int count);
int check_budget_exceeded(double total_expense, double monthly_budget);

#endif