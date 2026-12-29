#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "finance.h"
#include "db_manager.h"
#include "io_manager.h"

#define MAX_RECORDS 1000
#define DB_FILE "ledger.db"
#define CONFIG_FILE "config.json"
#define CSV_FILE "ledger_export.csv"

// ANSI 終端機顏色代碼
#define COLOR_RESET   "\033[0m"
#define COLOR_CYAN    "\033[1;36m"
#define COLOR_GREEN   "\033[1;32m"
#define COLOR_RED     "\033[1;31m"
#define COLOR_YELLOW  "\033[1;33m"

// 清除輸入緩衝區（避免輸入英文或亂碼造成無限迴圈）
void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

// 去除 fgets 讀進來的換行符號
void trim_newline(char *str) {
    size_t len = strlen(str);
    if (len > 0 && str[len - 1] == '\n') {
        str[len - 1] = '\0';
    }
}

void print_menu(double monthly_budget) {
    printf("\n%s========================================%s\n", COLOR_CYAN, COLOR_RESET);
    printf("%s     SmartLedger 個人智慧記帳系統       %s\n", COLOR_CYAN, COLOR_RESET);
    printf("%s========================================%s\n", COLOR_CYAN, COLOR_RESET);
    printf("目前設定每月預算：%.2f 元\n", monthly_budget);
    printf("----------------------------------------\n");
    printf("  1. 新增帳目\n");
    printf("  2. 查詢所有帳目\n");
    printf("  3. 刪除帳目 (依 ID)\n");
    printf("  4. 財務統計與預算提醒\n");
    printf("  5. 匯出報表為 CSV\n");
    printf("  6. 修改每月預算 (儲存至 JSON)\n");
    printf("  0. 離開系統\n");
    printf("----------------------------------------\n");
    printf("請輸入選項 (0-6): ");
}

int main(void) {
    // 1. 初始化 SQLite 資料庫
    if (db_init(DB_FILE) != 0) {
        fprintf(stderr, "%s[錯誤] 資料庫初始化失敗！%s\n", COLOR_RED, COLOR_RESET);
        return 1;
    }

    // 2. 載入 cJSON 預算設定（若無設定檔則預設 10000 元）
    double monthly_budget = load_budget_config(CONFIG_FILE, 10000.0);
    Record records[MAX_RECORDS];
    int choice = -1;

    do {
        print_menu(monthly_budget);
        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("%s[提醒] 請輸入數字 0 到 6！%s\n", COLOR_YELLOW, COLOR_RESET);
            continue;
        }
        clear_input_buffer();

        switch (choice) {
            case 1: { // 新增帳目
                Record r;
                r.id = 0;

                printf("請輸入日期 (例如 2026-12-29): ");
                fgets(r.date, sizeof(r.date), stdin);
                trim_newline(r.date);

                printf("請選擇類型 (1: 收入, 2: 支出): ");
                if (scanf("%d", &r.type) != 1 || (r.type != 1 && r.type != 2)) {
                    clear_input_buffer();
                    printf("%s[錯誤] 類型只能輸入 1 或 2！%s\n", COLOR_RED, COLOR_RESET);
                    break;
                }
                clear_input_buffer();

                printf("請輸入分類 (例如 飲食/交通/薪資): ");
                fgets(r.category, sizeof(r.category), stdin);
                trim_newline(r.category);

                printf("請輸入金額: ");
                if (scanf("%lf", &r.amount) != 1 || r.amount < 0) {
                    clear_input_buffer();
                    printf("%s[錯誤] 金額輸入無效！%s\n", COLOR_RED, COLOR_RESET);
                    break;
                }
                clear_input_buffer();

                printf("請輸入備註 (可留空): ");
                fgets(r.note, sizeof(r.note), stdin);
                trim_newline(r.note);

                if (db_insert_record(&r) == 0) {
                    printf("%s[成功] 帳目已新增至資料庫！%s\n", COLOR_GREEN, COLOR_RESET);
                } else {
                    printf("%s[錯誤] 新增失敗！%s\n", COLOR_RED, COLOR_RESET);
                }
                break;
            }

            case 2: { // 查詢所有帳目
                int count = db_get_all_records(records, MAX_RECORDS);
                if (count == 0) {
                    printf("%s[提示] 目前還沒有任何帳目紀錄。%s\n", COLOR_YELLOW, COLOR_RESET);
                    break;
                }

                printf("\n%-4s | %-12s | %-4s | %-10s | %10s | %s\n",
                       "ID", "日期", "類型", "分類", "金額", "備註");
                printf("----------------------------------------------------------------\n");
                for (int i = 0; i < count; i++) {
                    const char *type_str = (records[i].type == 1) ? "收入" : "支出";
                    printf("%-4d | %-12s | %-4s | %-10s | %10.2f | %s\n",
                           records[i].id, records[i].date, type_str,
                           records[i].category,
                           records[i].amount,
                           records[i].note);
                }
                break;
            }

            case 3: { // 刪除帳目 (依 ID)
                int id;
                printf("請輸入要刪除的帳目 ID: ");
                if (scanf("%d", &id) != 1) {
                    clear_input_buffer();
                    printf("%s[錯誤] ID 格式無效！%s\n", COLOR_RED, COLOR_RESET);
                    break;
                }
                clear_input_buffer();

                if (db_delete_record(id) == 0) {
                    printf("%s[成功] 帳目 ID %d 已刪除！%s\n", COLOR_GREEN, id, COLOR_RESET);
                } else {
                    printf("%s[錯誤] 刪除失敗或找不到該 ID！%s\n", COLOR_RED, COLOR_RESET);
                }
                break;
            }

            case 4: { // 財務統計與預算提醒
                int count = db_get_all_records(records, MAX_RECORDS);
                if (count == 0) {
                    printf("%s[提示] 目前沒有帳目紀錄可供統計。%s\n", COLOR_YELLOW, COLOR_RESET);
                    break;
                }
                double total_income = 0.0, total_expense = 0.0;
                for (int i = 0; i < count; i++) {
                    if (records[i].type == 1) {
                        total_income += records[i].amount;
                    } else if (records[i].type == 2) {
                        total_expense += records[i].amount;
                    }
                }
                printf("\n%s--- 財務統計與預算提醒 ---%s\n", COLOR_CYAN, COLOR_RESET);
                printf("總收入：%.2f 元\n", total_income);
                printf("總支出：%.2f 元\n", total_expense);
                printf("目前結餘：%.2f 元\n", total_income - total_expense);
                if (total_expense > monthly_budget) {
                    printf("%s[警告] 總支出已超過每月預算 (%.2f 元)，超支 %.2f 元！%s\n",
                           COLOR_RED, monthly_budget, total_expense - monthly_budget, COLOR_RESET);
                } else {
                    printf("%s[正常] 預算剩餘：%.2f 元%s\n",
                           COLOR_GREEN, monthly_budget - total_expense, COLOR_RESET);
                }
                break;
            }

            case 5: { // 匯出報表為 CSV
                int count = db_get_all_records(records, MAX_RECORDS);
                if (export_to_csv(CSV_FILE, records, count) == 0) {
                    printf("%s[成功] 報表已匯出至 %s！%s\n", COLOR_GREEN, CSV_FILE, COLOR_RESET);
                } else {
                    printf("%s[錯誤] 匯出 CSV 失敗！%s\n", COLOR_RED, COLOR_RESET);
                }
                break;
            }

            case 6: { // 修改每月預算 (儲存至 JSON)
                double new_budget;
                printf("請輸入新的每月預算: ");
                if (scanf("%lf", &new_budget) != 1 || new_budget < 0) {
                    clear_input_buffer();
                    printf("%s[錯誤] 預算金額無效！%s\n", COLOR_RED, COLOR_RESET);
                    break;
                }
                clear_input_buffer();

                if (save_budget_config(CONFIG_FILE, new_budget) == 0) {
                    monthly_budget = new_budget;
                    printf("%s[成功] 每月預算已更新為 %.2f 元並儲存至 %s！%s\n",
                           COLOR_GREEN, monthly_budget, CONFIG_FILE, COLOR_RESET);
                } else {
                    printf("%s[錯誤] 儲存預算設定失敗！%s\n", COLOR_RED, COLOR_RESET);
                }
                break;
            }

            case 0:
                printf("感謝使用 SmartLedger，再見！\n");
                break;

            default:
                printf("%s無效的選項，請重新輸入。%s\n", COLOR_YELLOW, COLOR_RESET);
                break;
        }
    } while (choice != 0);

    return 0;
}