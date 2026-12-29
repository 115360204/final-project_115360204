#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "io_manager.h"

// 課堂技術：檔案讀寫 (匯出 CSV 報表)
int export_to_csv(const char *filename, const Record *records, int count) {
    FILE *fp = fopen(filename, "w");
    if (!fp) return -1;

    // 寫入 UTF-8 BOM，讓 Excel 開啟中文不亂碼
    fprintf(fp, "\xEF\xBB\xBF");
    fprintf(fp, "ID,日期,類型,分類,金額,備註\n");
    for (int i = 0; i < count; i++) {
        const char *type_str = (records[i].type == 1) ? "收入" : "支出";
        fprintf(fp, "%d,%s,%s,%s,%.2f,%s\n",
                records[i].id, records[i].date, type_str,
                records[i].category, records[i].amount, records[i].note);
    }
    fclose(fp);
    return 0;
}

// 課外技術二：cJSON 讀取設定檔
double load_budget_config(const char *filename, double default_budget) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return default_budget;

    fseek(fp, 0, SEEK_END);
    long len = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *data = (char *)malloc(len + 1);
    if (!data) {
        fclose(fp);
        return default_budget;
    }
    fread(data, 1, len, fp);
    data[len] = '\0';
    fclose(fp);

    cJSON *json = cJSON_Parse(data);
    free(data);
    if (!json) return default_budget;

    cJSON *budget_item = cJSON_GetObjectItemCaseSensitive(json, "monthly_budget");
    double result = default_budget;
    if (cJSON_IsNumber(budget_item)) {
        result = budget_item->valuedouble;
    }
    cJSON_Delete(json);
    return result;
}

// 課外技術二：cJSON 寫入設定檔
int save_budget_config(const char *filename, double budget) {
    cJSON *json = cJSON_CreateObject();
    if (!json) return -1;

    cJSON_AddNumberToObject(json, "monthly_budget", budget);
    char *printed = cJSON_Print(json);
    cJSON_Delete(json);

    if (!printed) return -1;

    FILE *fp = fopen(filename, "w");
    if (!fp) {
        free(printed);
        return -1;
    }
    fprintf(fp, "%s\n", printed);
    fclose(fp);
    free(printed);
    return 0;
}