#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define SHM_SIZE 4096

int main(void) {
    int a, b, c, sum = 0;
    char *ptr;
    char output[SHM_SIZE] = {0};
    int output_pos = 0;

    // Открываем memory-mapped file
    int shm_fd = shm_open("/my_shm", O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open");
        exit(1);
    }

    char *shm_ptr = mmap(0, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_ptr == MAP_FAILED) {
        perror("mmap");
        close(shm_fd);
        exit(1);
    }

    // Обрабатываем данные из memory-mapped region
    ptr = shm_ptr;
    int count_while = 0;
    
    while (*ptr != '\0' && count_while < 100) {
        if (sscanf(ptr, "%d %d %d", &a, &b, &c) == 3) {
            sum = a + b + c;
            output_pos += snprintf(output + output_pos, 
                                 sizeof(output) - output_pos,
                                 "Результат: %d\n", sum);
            
            // Продвигаем указатель
            while (*ptr != '\0' && *ptr != '\n') ptr++;
            if (*ptr == '\n') ptr++;
        } else {
            break;
        }
        count_while++;
    }

    if (count_while >= 100) {
        fprintf(stderr, "Превышено максимальное количество итераций\n");
        munmap(shm_ptr, SHM_SIZE);
        close(shm_fd);
        exit(1);
    }

    // Записываем результат обратно в memory-mapped region
    strncpy(shm_ptr, output, SHM_SIZE - 1);
    shm_ptr[SHM_SIZE - 1] = '\0';

    // Очистка ресурсов
    munmap(shm_ptr, SHM_SIZE);
    close(shm_fd);

    return 0;
}