#ifndef DATABASE_H
#define DATABASE_H
// #define COMMIT_ROW_LIMIT 5000
#define WORKSHEET_LIMIT 200
#define ROW_PREVIEW_LIMIT 50
#define MAX_BUFFER_SIZE (200 * 1024 * 1024)  // 200 MB
#define COL_DELIMITER "\x1F"

#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <sqlite3.h>
#include <xlsxio_read.h>
#include "utils.h"

#define exec_sql(db, sql) ({                                \
    char *errmsg = NULL;                                    \
    int rc = sqlite3_exec(db, sql, NULL, NULL, &errmsg);    \
    if (rc != SQLITE_OK) {                                  \
        throw_error(errmsg);                                \
        sqlite3_free(errmsg);                               \
    }                                                       \
    rc == SQLITE_OK;                                        \
})

sqlite3* init_db(const char *db_filename);
char** write_worksheet(sqlite3 *db, xlsxioreadersheetlist worksheets, int *sheet_count);
bool write_worksheet_preview(sqlite3 *db, xlsxioreadersheet worksheet, int sheet_id);

#endif
