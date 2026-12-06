#include <stdio.h>
#include <string.h>

#include "file_io.h"

int main(int argc, char *argv[]) {
    if (argc == 1) {
        printf("Hello, World!\n");
        return 0;
    }

    if (argc == 3 && strcmp(argv[1], "--file") == 0) {
        if (file_handle_cli_view(argv[2]) != 0) {
            fprintf(stderr, "Не удалось вывести ряды для файла '%s'.\n", argv[2]);
            return 1;
        }
        return 0;
    }

    fprintf(stderr, "Использование: %s [--file <путь>]\n", argv[0]);
    return 1;
}
