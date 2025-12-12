#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/wait.h> 
#include <fcntl.h>

int main() {
    int pipe1[2]; 
    int pipe2[2];     
    if (pipe(pipe1) == -1 || pipe(pipe2) == -1) { // Ловим ошибку создания pipe-ов
        perror("Failed to create pipes"); 
        exit(EXIT_FAILURE);
    }

    char filename[100];
    printf("Enter file name: ");
    if (fgets(filename, sizeof(filename), stdin) == NULL) {
        perror("Invalid filename");
        exit(EXIT_FAILURE);
    }
    filename[strcspn(filename, "\n")] = '\0';
    
    pid_t pid = fork();
    if (pid == -1) { // Ловим ошибку разделения процессов
        perror("Failed to create fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) { // Выполняется в дочернем процессе
        close(pipe1[1]);
        close(pipe2[0]);
        dup2(pipe1[0], STDIN_FILENO);
        dup2(pipe2[1], 3); // Для возврата ошибок о строчках, которые не прошли правило

        execl("./child", "child", filename, NULL); // Запускаем программу дочернего процесса child.c, передаём filename

        perror("execl"); // Ошибка, если вернулось управление сюда
        exit(EXIT_FAILURE);
    } else { // Выполняется всё ещё в родительском процессе
        close(pipe1[0]);
        close(pipe2[1]);
        
        printf("We're in parent process. Enter line (Enter 'exit' to end.):\n");
        char line[1024];
        char error_msg[1024];
        while (fgets(line, sizeof(line), stdin) != NULL) { // Каждый раз берём строку у пользователя

            if (strncmp(line, "exit", 4) == 0) {
                break;
            }
            write(pipe1[1], line, strlen(line)); // Отправляем строку в дочерний процесс
            
            // Сделать pipe2 неблокирующим
            fcntl(pipe2[0], F_SETFL, O_NONBLOCK);
            // Чтение ошибок правила строк из child.c
            char error_msg[1024];
            ssize_t bytes_read = read(pipe2[0], error_msg, sizeof(error_msg) - 1);
            if (bytes_read > 0) {
                error_msg[bytes_read] = '\0';
                printf("From child: %s", error_msg);
            }
        }
        
        close(pipe1[1]);
        close(pipe2[0]);
        wait(NULL);
        printf("Parent process finished.\n");
    }
    
    return 0;
}