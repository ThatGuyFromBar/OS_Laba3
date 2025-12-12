#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h> 
#include <fcntl.h>
#include <sys/mman.h>

bool is_valid_string(const char *str) {
    if (str == NULL || strlen(str) < 2) { // Т. е. если строка меньше символа + '\n'
        return false;
    }
    if (str[strlen(str) - 2] == '.' || str[strlen(str) - 2] == ';') {
        return true;
    }
    return false;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        write(3, "ERROR: did not get file name\n", 29);
        exit(EXIT_FAILURE);
    }
    
    char *filename = argv[1];
    int file = open(filename, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (file == -1) {
        char error_msg[1024];
        snprintf(error_msg, sizeof(error_msg), "ERROR: Could not open file '%s'\n", filename);
        write(3, error_msg, strlen(error_msg));
        exit(EXIT_FAILURE);
    }

    // Устанавливаем размер файла для mapping
    if (ftruncate(file, 65536) == -1) { // 64KB вместо 4KB
        char error_msg[1024];
        snprintf(error_msg, sizeof(error_msg), "ERROR: Could not set file size for '%s'\n", filename);
        write(3, error_msg, strlen(error_msg));
        close(file);
        exit(EXIT_FAILURE);
    }
    
    // Memory-map файл
    char *mapped_file = mmap(NULL, 65536, PROT_READ | PROT_WRITE, MAP_SHARED, file, 0);
    if (mapped_file == MAP_FAILED) {
        char error_msg[1024];
        snprintf(error_msg, sizeof(error_msg), "ERROR: mmap failed for file '%s'\n", filename);
        write(3, error_msg, strlen(error_msg));
        close(file);
        exit(EXIT_FAILURE);
    }
    
    close(file);
    
    int write_position = 0; // Текущая позиция для записи в mapped memory

    char line[1024];
    ssize_t bytes_read;
    while ((bytes_read = read(STDIN_FILENO, line, sizeof(line) - 1)) > 0) {
        line[bytes_read] = '\0';
        
        if (is_valid_string(line)) {
            // Записываем в memory-mapped файл
            int line_len = strlen(line);
            if (write_position + line_len < 65536 - 1) {
                strcpy(mapped_file + write_position, line);
                write_position += line_len;
            } else {
                char error_msg[1024];
                snprintf(error_msg, sizeof(error_msg), "File size exceeded for line: %s", line);
                write(3, error_msg, strlen(error_msg));
            }
        } else {
            char error_msg[1024];
            snprintf(error_msg, sizeof(error_msg), "The line does not end with '.' or ';': %s", line);
            write(3, error_msg, strlen(error_msg));
        }
    }
    
    // Синхронизируем изменения с диском
    msync(mapped_file, 65536, MS_SYNC);
    munmap(mapped_file, 65536);
    
    return 0;
}