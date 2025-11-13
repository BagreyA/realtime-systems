/*
iov_demo.c — демонстрация scatter-gather I/O (readv/writev)
с разделением на WRITER и READER блоки

Компиляция:
gcc iov_demo.c -o iov_demo

Запуск:
./iov_demo
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/uio.h>
#include <unistd.h>

struct message {
    uint32_t msg_type;
    uint64_t msg_id;
    char payload[128];
};

int main() {
    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    struct message msg_send;
    msg_send.msg_type = 1;
    msg_send.msg_id = 9988776655443322ULL;
    snprintf(msg_send.payload, sizeof(msg_send.payload), "Hello");

    printf("WRITER\n");
    printf("Preparing to send:\n");
    printf("  msg_type: %u\n", msg_send.msg_type);
    printf("  msg_id:   %llu\n", (unsigned long long)msg_send.msg_id);
    printf("  payload:  \"%s\"\n", msg_send.payload);

    struct iovec iov_send[3] = {
        { &msg_send.msg_type, sizeof(msg_send.msg_type) },
        { &msg_send.msg_id, sizeof(msg_send.msg_id) },
        { msg_send.payload, sizeof(msg_send.payload) }
    };

    ssize_t bytes_written = writev(pipefd[1], iov_send, 3);
    if (bytes_written == -1) {
        perror("writev");
        exit(EXIT_FAILURE);
    }
    printf("writev() wrote %zd bytes.\n\n", bytes_written);

    printf("READER\n");

    struct message msg_recv;
    struct iovec iov_recv[3] = {
        { &msg_recv.msg_type, sizeof(msg_recv.msg_type) },
        { &msg_recv.msg_id, sizeof(msg_recv.msg_id) },
        { msg_recv.payload, sizeof(msg_recv.payload) }
    };

    ssize_t bytes_read = readv(pipefd[0], iov_recv, 3);
    if (bytes_read == -1) {
        perror("readv");
        exit(EXIT_FAILURE);
    }

    printf("readv() read %zd bytes.\n", bytes_read);
    printf("Received data:\n");
    printf("  msg_type: %u\n", msg_recv.msg_type);
    printf("  msg_id:   %llu\n", (unsigned long long)msg_recv.msg_id);
    printf("  payload:  \"%s\"\n\n", msg_recv.payload);

    // Проверка совпадения
    if (msg_recv.msg_type == msg_send.msg_type &&
        msg_recv.msg_id == msg_send.msg_id &&
        strcmp(msg_recv.payload, msg_send.payload) == 0) {
        printf("Check passed: data matches.\n");
    } else {
        printf("Check failed: data mismatch.\n");
    }

    close(pipefd[0]);
    close(pipefd[1]);
    return 0;
}


/*
Объяснение преимуществ writev()/readv():

1 Меньше системных вызовов.
   Вместо 3 отдельных write() (для типа, ID и payload) —
   один вызов writev() передает все части сразу.

2 Без промежуточного копирования.
   Нет необходимости собирать данные в единый буфер с помощью memcpy().
   writev() сам «сшивает» их при передаче (gather).

3 Атомарность.
   Операция записи или чтения всей структуры происходит как единое целое,
   что особенно важно при работе с сокетами или pipe.

4 Высокая производительность.
   Уменьшается количество переходов между пространством пользователя и ядра.

 Применяется в системах с интенсивным обменом данными:
   — сетевые стеки (например, sendmsg/recvmsg в TCP),
   — файловые серверы и базы данных,
   — реализация протоколов с заголовками и телом сообщения.
*/
