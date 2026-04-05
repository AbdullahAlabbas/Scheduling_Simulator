#ifndef CSV_H
#define CSV_H

/* Create or overwrite the CSV file and write the header row. */
void csv_write_header(const char *filename);

/* Append one row per process to the CSV file for the given algorithm run. */
void csv_append_result(const char *filename, const char *algo_name);

#endif /* CSV_H */
