#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>

#define PID_FILE "/tmp/signal_server.pid"
#define LOG_FILE "/tmp/signal_server.log"

// Статистика сигналов
volatile sig_atomic_t sigusr1_count = 0;
volatile sig_atomic_t sigusr2_count = 0;
volatile sig_atomic_t sigint_count = 0;
volatile sig_atomic_t sigterm_count = 0;
volatile sig_atomic_t start_time;

FILE *log_fp = NULL;

void log_message(const char *msg) {
    if (log_fp) {
        time_t now = time(NULL);
        fprintf(log_fp, "[%s] %s\n", ctime(&now), msg);
        fflush(log_fp);
    }
}

void print_statistics() {
    if (!log_fp) return;

    time_t now = time(NULL);
    fprintf(log_fp, "\n===== СТАТИСТИКА =====\n");
    fprintf(log_fp, "Время работы: %ld секунд\n", now - start_time);
    fprintf(log_fp, "SIGUSR1: %d\n", sigusr1_count);
    fprintf(log_fp, "SIGUSR2: %d\n", sigusr2_count);
    fprintf(log_fp, "SIGINT: %d\n", sigint_count);
    fprintf(log_fp, "SIGTERM: %d\n", sigterm_count);
    fprintf(log_fp, "======================\n");
    fflush(log_fp);
}

void signal_handler(int sig) {
    char buf[256];

    switch (sig) {
        case SIGUSR1:
            sigusr1_count++;
            snprintf(buf, sizeof(buf), "Получен SIGUSR1 (всего: %d)", sigusr1_count);
            log_message(buf);
            print_statistics();
            break;

        case SIGUSR2:
            sigusr2_count++;
            log_message("Получен SIGUSR2, завершение работы");
            print_statistics();
            if (log_fp) fclose(log_fp);
            unlink(PID_FILE);
            exit(0);
            break;

        case SIGINT:
            sigint_count++;
            snprintf(buf, sizeof(buf), "Получен SIGINT (всего: %d) - ИГНОРИРУЕТСЯ", sigint_count);
            log_message(buf);
            break;

        case SIGTERM:
            sigterm_count++;
            snprintf(buf, sizeof(buf), "Получен SIGTERM (всего: %d) - ИГНОРИРУЕТСЯ", sigterm_count);
            log_message(buf);
            break;
    }
}

void daemonize() {
    pid_t pid = fork();
    if (pid < 0) exit(1);
    if (pid > 0) exit(0);

    if (setsid() < 0) exit(1);

    pid = fork();
    if (pid < 0) exit(1);
    if (pid > 0) exit(0);

    umask(0);
    chdir("/");

    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
}

void create_pid_file() {
    FILE *fp = fopen(PID_FILE, "w");
    if (!fp) {
        perror("Ошибка создания PID файла");
        exit(1);
    }
    fprintf(fp, "%d\n", getpid());
    fclose(fp);
}

int main() {
    // Демонизация процесса
    daemonize();

    // Открытие лог-файла
    log_fp = fopen(LOG_FILE, "a");
    if (!log_fp) exit(1);

    // Создание PID файла
    create_pid_file();

    start_time = time(NULL);

    char buf[256];
    snprintf(buf, sizeof(buf), "Сервер запущен, PID: %d", getpid());
    log_message(buf);

    // Настройка обработчиков сигналов
    struct sigaction sa;
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGUSR1, &sa, NULL);
    sigaction(SIGUSR2, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // Основной цикл ожидания
    while (1) {
        pause();
    }

    return 0;
}