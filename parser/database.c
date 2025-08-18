#include "database.h"

sqlite3* init_db(const char *db_filename) {
    sqlite3 *db;
    const int rc = sqlite3_open_v2(db_filename, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    if (rc != SQLITE_OK) {
        throw_error("Error opening DB file");
        return NULL;
    }
    return db;
}

char** write_worksheet(sqlite3 *db, xlsxioreadersheetlist worksheets, int *sheet_count) {
    if (!exec_sql(db, "TRUNCATE TABLE worksheets; TRUNCATE TABLE worksheet_preview; TRUNCATE TABLE worksheet_data;")) return NULL;

    char **sheets = malloc(WORKSHEET_LIMIT * sizeof(char *));
    sqlite3_stmt *ins_stmt;

    const char *insert_sql = "INSERT INTO worksheets (id, name) VALUES (:id, :name)";
    if (sqlite3_prepare_v2(db, insert_sql, -1, &ins_stmt, NULL) != SQLITE_OK) goto rollback;
    if (!exec_sql(db, "BEGIN;")) goto rollback;

    int idx_id = sqlite3_bind_parameter_index(ins_stmt, ":id");
    int idx_name = sqlite3_bind_parameter_index(ins_stmt, ":name");
    int sheet_num = 0;
    const XLSXIOCHAR *sheet_name;
    while ((sheet_name = xlsxioread_sheetlist_next(worksheets)) != NULL && sheet_num < WORKSHEET_LIMIT) {
        sheets[sheet_num] = strdup(sheet_name);
        sqlite3_bind_int(ins_stmt, idx_id, sheet_num + 1);
        sqlite3_bind_text(ins_stmt, idx_name, sheet_name, -1, SQLITE_TRANSIENT);
        if (sqlite3_step(ins_stmt) != SQLITE_DONE) goto rollback;
        if (sqlite3_reset(ins_stmt) != SQLITE_OK) goto rollback;
        sheet_num++;
    }
    sqlite3_finalize(ins_stmt);
    if (!exec_sql(db, "COMMIT;")) goto rollback;
    *sheet_count = sheet_num;
    return sheets;

rollback:
    if (ins_stmt) sqlite3_finalize(ins_stmt);
    if (sheets) {
        for (int i = 0; i < sheet_num; i++) free(sheets[i]);
        free(sheets);
    }
    exec_sql(db, "ROLLBACK;");
    return NULL;
}

bool write_worksheet_preview(sqlite3 *db, xlsxioreadersheet worksheet, int sheet_id) {
    sqlite3_stmt *ins_stmt;
    size_t data_buf_size = 1024;
    char *row_data = malloc(data_buf_size);

    const char *insert_sql = "INSERT INTO worksheet_preview (worksheet_id, row_id, row_data) VALUES (:sheet_id, :row_id, :row_data)";
    if (sqlite3_prepare_v2(db, insert_sql, -1, &ins_stmt, NULL) != SQLITE_OK) goto rollback;
    if (!exec_sql(db, "BEGIN;")) goto rollback;

    int idx_sheet_id = sqlite3_bind_parameter_index(ins_stmt, ":sheet_id");
    int idx_row_id = sqlite3_bind_parameter_index(ins_stmt, ":row_id");
    int idx_row_data = sqlite3_bind_parameter_index(ins_stmt, ":row_data");
    int row_num = 0;
    char *cell_value;
    while (xlsxioread_sheet_next_row(worksheet) > 0 && row_num < ROW_PREVIEW_LIMIT) {
        row_data[0] = '\0';
        while ((cell_value = xlsxioread_sheet_next_cell(worksheet)) != NULL) {
            strmerge(&row_data, &data_buf_size, cell_value, COL_DELIMITER);
            xlsxioread_free(cell_value);
        }
        size_t row_len = strlen(row_data);
        if (row_len > 1) row_data[row_len - 1] = '\0';

        sqlite3_bind_int(ins_stmt, idx_sheet_id, sheet_id);
        sqlite3_bind_int(ins_stmt, idx_row_id, row_num + 1);
        sqlite3_bind_text(ins_stmt, idx_row_data, row_data, -1, SQLITE_TRANSIENT);

        if (sqlite3_step(ins_stmt) != SQLITE_DONE) goto rollback;
        if (sqlite3_reset(ins_stmt) != SQLITE_OK) goto rollback;
        row_num++;

        if (used_memory() >= MAX_BUFFER_SIZE) {
            if (!exec_sql(db, "COMMIT;")) goto rollback;
            if (!exec_sql(db, "BEGIN;")) goto rollback;
        }
    }
    sqlite3_finalize(ins_stmt);
    free(row_data);
    return exec_sql(db, "COMMIT;");

rollback:
    if (ins_stmt) sqlite3_finalize(ins_stmt);
    free(row_data);
    exec_sql(db, "ROLLBACK;");
    return false;
}
