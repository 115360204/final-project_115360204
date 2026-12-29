#ifndef IO_MANAGER_H
#define IO_MANAGER_H

#include "finance.h"

int export_to_csv(const char *filename, const Record *records, int count);
double load_budget_config(const char *filename, double default_budget);
int save_budget_config(const char *filename, double budget);

#endif