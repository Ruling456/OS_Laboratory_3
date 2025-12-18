//gcc -o main main.c -lrt
//gcc -o child child.c -lrt

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define SHM_SIZE 4096

int main(void) {
    pid_t pid;
    char filename[100];
    char path_to_file[300];
    int status;
    
    // Создаем memory-mapped file
    int shm_fd = shm_open("/my_shm", O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open");
        exit(1);
    }
    
    if (ftruncate(shm_fd, SHM_SIZE) == -1) {
        perror("ftruncate");
        shm_unlink("/my_shm");
        exit(1);
    }
    //
    // Null - predpochtitelniy addres
    // MAP_SHARED - flags otobrajenia. izmenenia vidni drugim processam
    // 0  - smeschenie
    char *shm_ptr = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_ptr == MAP_FAILED) {
        perror("mmap");
        shm_unlink("/my_shm");
        exit(1);
    }

    // Запрос имени файла
    write(STDOUT_FILENO, "Введите имя файла(без расширения):\n", 63);
    int bytes_read = read(STDIN_FILENO, filename, sizeof(filename) - 1);
    if (bytes_read > 0) {
        filename[bytes_read] = '\0';
        char *temp_ch = strchr(filename, '\n');
        if (temp_ch) *temp_ch = '\0';
    } else {
        perror("read");
        munmap(shm_ptr, SHM_SIZE);
        shm_unlink("/my_shm");
        exit(1);
    }

    // Формируем путь к файлу
    strcpy(path_to_file, "./test/");
    strcat(path_to_file, filename);
    strcat(path_to_file, ".txt");

    // Читаем файл в memory-mapped region
    int file_dt = open(path_to_file, O_RDONLY);
    if (file_dt == -1) {
        perror("open");
        munmap(shm_ptr, SHM_SIZE);
        shm_unlink("/my_shm");
        exit(1);
    }
    
    bytes_read = read(file_dt, shm_ptr, SHM_SIZE - 1);
    if (bytes_read == -1) {
        perror("read file");
        close(file_dt);
        munmap(shm_ptr, SHM_SIZE);
        shm_unlink("/my_shm");
        exit(1);
    }
    shm_ptr[bytes_read] = '\0';
    close(file_dt);

    pid = fork();
    if (pid == -1) {
        perror("fork");
        munmap(shm_ptr, SHM_SIZE);
        shm_unlink("/my_shm");
        exit(1);
    }

    if (pid == 0) {
        // Дочерний процесс
        execl("./child", "child", NULL);
        perror("execl");
        exit(1);
    } else {
        // Родительский процесс
        waitpid(pid, &status, 0);
        
        if (WIFEXITED(status)) {
            int child_exit_code = WEXITSTATUS(status);
            if (child_exit_code == 0) {
                // Выводим результат из memory-mapped region
                write(STDOUT_FILENO, shm_ptr, strlen(shm_ptr));
            } else {
                fprintf(stderr, "Child process failed with exit code %d\n", child_exit_code);
            }
        } else {
            fprintf(stderr, "Child process terminated abnormally\n");
        }

        // Очистка ресурсов
        munmap(shm_ptr, SHM_SIZE);
        shm_unlink("/my_shm");
    }
    return 0;
}