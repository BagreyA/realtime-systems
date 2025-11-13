#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void handler(int sig) {
    switch (sig) {
        case SIGUSR1:
            printf("Получен сигнал SIGUSR1\n");
            break;
        case SIGUSR2:
            printf("Получен сигнал SIGUSR2\n");
            break;
        case SIGTERM:
            printf("Получен сигнал SIGTERM. Завершение работы...\n");
            exit(0);
            break;
        default:
            printf("Неизвестный сигнал: %d\n", sig);
    }
}

int main() {
    signal(SIGUSR1, handler);
    signal(SIGUSR2, handler);
    signal(SIGTERM, handler);

    printf("PID процесса: %d\n", getpid());
    printf("Ожидание сигналов...\n");

    while (1) {
        pause();
    }

    return 0;
}
