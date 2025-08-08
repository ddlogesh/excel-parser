#include "xlsxio.h"

bool parse_worksheet(const char *file_name, sqlite3 *db) {
    xlsxioreader workbook = xlsxioread_open(file_name);
    if (workbook == NULL) {
        throw_error("Error opening file");
        return false;
    }

    xlsxioreadersheetlist worksheets = xlsxioread_sheetlist_open(workbook);
    if (worksheets == NULL) {
        xlsxioread_close(workbook);
        throw_error("Error fetching worksheets");
        return false;
    }
    int sheet_count = 0;
    char **sheets = write_worksheet(db, worksheets, &sheet_count);
    xlsxioread_sheetlist_close(worksheets);

    for (int i = 0; i < sheet_count; i++) {
        xlsxioreadersheet worksheet = xlsxioread_sheet_open(workbook, sheets[i], XLSXIOREAD_SKIP_EMPTY_ROWS);
        if (worksheet == NULL) {
            xlsxioread_close(workbook);
            throw_error("Error fetching worksheet");
            return false;
        }
        write_worksheet_preview(db, worksheet, i + 1);
        xlsxioread_sheet_close(worksheet);
        free(sheets[i]);
    }
    xlsxioread_close(workbook);
    return true;
}
