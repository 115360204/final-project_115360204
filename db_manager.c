#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sqlite3.h"
#include "db_manager.h"

static sqlite3 *db = NULL;

// 初始化資料庫並建立資料表
int db_init(const char *filename) {
    if (sqlite3_open(filename, &db) != SQLITE_OK) {
        fprintf(stderr, "無法開啟資料庫: %s\n", sqlite3_errmsg(db));
        return -1;
    }

    const char *sql =
        "CREATE TABLE IF NOT EXISTS records ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "date TEXT NOT NULL,"
        "type INTEGER NOT NULL,"
        "category TEXT NOT NULL,"
        "amount REAL NOT NULL,"
        "note TEXT);";

    char *err_msg = NULL;
    if (sqlite3_exec(db, sql, NULL, NULL, &err_msg) != SQLITE_OK) {
        fprintf(stderr, "建表失敗: %s\n", err_msg);
        sqlite3_free(err_msg);
        return -1;
    }
    return 0;
}

// 新增一筆帳目
int db_insert_record(const Record *r) {
    const char *sql = "INSERT INTO records (date, type, category, amount, note) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return -1;
    }

    sqlite3_bind_text(stmt, 1, r->date, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, r->type);
    sqlite3_bind_text(stmt, 3, r->category, -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 4, r->amount);
    sqlite3_bind_text(stmt, 5, r->note, -1, SQLITE_STATIC);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE) ? 0 : -1;
}

// 查詢所有帳目
int db_get_all_records(Record *records, int max_count) {
    const char *sql = "SELECT id, date, type, category, amount, note FROM records ORDER BY id ASC;";
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return 0;
    }

    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && count < max_count) {
        records[count].id = sqlite3_column_int(stmt, 0);

        const unsigned char *date = sqlite3_column_text(stmt, 1);
        strncpy(records[count].date, date ? (const char *)date : "", sizeof(records[count].date) - 1);
        records[count].date[sizeof(records[count].date) - 1] = '\0';

        records[count].type = sqlite3_column_int(stmt, 2);

        const unsigned char *cat = sqlite3_column_text(stmt, 3);
        strncpy(records[count].category, cat ? (const char *)cat : "", sizeof(records[count].category) - 1);
        records[count].category[sizeof(records[count].category) - 1] = '\0';

        records[count].amount = sqlite3_column_double(stmt, 4);

        const unsigned char *note = sqlite3_column_text(stmt, 5);
        strncpy(records[count].note, note ? (const char *)note : "", sizeof(records[count].note) - 1);
        records[count].note[sizeof(records[count].note) - 1] = '\0';

        count++;
    }
    sqlite3_finalize(stmt);
    return count;
}

// 依 ID 刪除帳目
int db_delete_record(int id) {
    const char *sql = "DELETE FROM records WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return -1;
    }

    sqlite3_bind_int(stmt, 1, id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE) ? 0 : -1;
}

// 關閉資料庫
void db_close(void) {
    if (db) {
        sqlite3_close(db);
        db = NULL;
    }
}