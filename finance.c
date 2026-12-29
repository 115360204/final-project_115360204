#include "finance.h"

// 計算總收入
double calc_total_income(const Record *records, int count) {
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        if (records[i].type == 1) {
            sum += records[i].amount;
        }
    }
    return sum;
}

// 計算總支出
double calc_total_expense(const Record *records, int count) {
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        if (records[i].type == 2) {
            sum += records[i].amount;
        }
    }
    return sum;
}

// 計算結餘
double calc_balance(const Record *records, int count) {
    return calc_total_income(records, count) - calc_total_expense(records, count);
}

// 檢查支出是否超過預算 (1: 超支, 0: 未超支)
int check_budget_exceeded(double total_expense, double monthly_budget) {
    return (total_expense > monthly_budget) ? 1 : 0;
}