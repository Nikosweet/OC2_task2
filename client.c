#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

void usage(const char *prog) {
    fprintf(stderr, "Использование: %s <сигнал> <pid-файл>\n", prog);
    fprintf(stderr, "Сигналы: SIGUSR1, SIGUSR2, SIGINT, SIGTERM\n");
    exit(1);
}

int signal_name_to_num(const char *name) {
    if (strcmp(name, "SIGUSR1") == 0) return SIGUSR1;
    if (strcmp(name, "SIGUSR2") == 0) return SIGUSR2;
    if (strcmp(name, "SIGINT") == 0) return SIGINT;
    if (strcmp(name, "SIGTERM") == 0) return SIGTERM;
    return -1;
}

int main(int argc, char *argv[]) {
    if (argc != 3) usage(argv[0]);
    
    int sig = signal_name_to_num(argv[1]);
    if (sig == -1) {
        fprintf(stderr, "Ошибка: неизвестный сигнал '%s'\n", argv[1]);
        usage(argv[0]);
    }
    
    // Чтение PID из файла
    FILE *fp = fopen(argv[2], "r");
    if (!fp) {
        perror("Ошибка открытия PID файла");
        exit(1);
    }
    
    pid_t pid;
    if (fscanf(fp, "%d", &pid) != 1) {
        fprintf(stderr, "Ошибка чтения PID из файла\n");
        fclose(fp);
        exit(1);
    }
    fclose(fp);
    
    // Проверка существования процесса
    if (kill(pid, 0) == -1) {
        fprintf(stderr, "Ошибка: процесс с PID %d не существует\n", pid);
        exit(1);
    }
    
    // Отправка сигнала
    if (kill(pid, sig) == -1) {
        perror("Ошибка отправки сигнала");
        exit(1);
    }
    
    printf("Сигнал %s успешно отправлен процессу %d\n", argv[1], pid);
    
    return 0;
}