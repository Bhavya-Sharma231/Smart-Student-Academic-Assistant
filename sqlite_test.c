#include <stdio.h>
#include <sqlite3.h>

int main(void)
{
    sqlite3 *db = NULL;

    int result = sqlite3_open("smart_student_prepared.db", &db);

    if (result == SQLITE_OK)
    {
        printf("SQLite database opened successfully!\n");
        sqlite3_close(db);
    }
    else
    {
        printf("Error: %s\n", sqlite3_errmsg(db));

        if (db != NULL)
        {
            sqlite3_close(db);
        }
    }

    return 0;
}
