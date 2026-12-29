#ifndef DB_MANAGER_H
#define DB_MANAGER_H

#include "finance.h"

int db_init(const char *filename);
int db_insert_record(const Record *r);
int db_get_all_records(Record *records, int max_count);
int db_delete_record(int id);
void db_close(void);

#endif