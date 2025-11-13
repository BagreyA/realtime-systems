/*
  posix_mq_client.c
 
  Клиент отправляет сообщение серверу и получает ответ.
  Демонстрирует работу с приоритетами POSIX Message Queues.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mqueue.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define SERVER_QUEUE "/mq_server"
#define CLIENT_QUEUE "/mq_client"
#define MAX_SIZE 1024

int main() {
    struct mq_attr attr;
    mqd_t server_qd, client_qd;
    char buffer[MAX_SIZE];
    unsigned int prio;

    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = MAX_SIZE;
    attr.mq_curmsgs = 0;

    mq_unlink(CLIENT_QUEUE);
    client_qd = mq_open(CLIENT_QUEUE, O_CREAT | O_RDONLY, 0644, &attr);
    if (client_qd == -1) {
        perror("Client: mq_open (client)");
        exit(1);
    }

    server_qd = mq_open(SERVER_QUEUE, O_WRONLY);
    if (server_qd == -1) {
        perror("Client: mq_open (server)");
        exit(1);
    }

    printf("Client started. Type messages (\"exit\" to quit)\n");

    while (1) {
        printf("\n> Enter message: ");
        fflush(stdout);
        if (!fgets(buffer, MAX_SIZE, stdin))
            break;

        buffer[strcspn(buffer, "\n")] = '\0';
        if (strlen(buffer) == 0) continue;

        printf("> Enter priority (0=normal, 10=urgent): ");
        scanf("%u", &prio);
        getchar();

        printf("Sending message with priority %u: \"%s\"\n", prio, buffer);
        if (mq_send(server_qd, buffer, strlen(buffer) + 1, prio) < 0) {
            perror("Client: mq_send");
            continue;
        }

        if (strcmp(buffer, "exit") == 0) {
            printf("Exit command sent — closing client.\n");
            break;
        }

        ssize_t bytes_read = mq_receive(client_qd, buffer, MAX_SIZE, &prio);
        if (bytes_read < 0) {
            perror("Client: mq_receive");
            continue;
        }

        buffer[bytes_read] = '\0';
        printf("Received reply (priority=%u): \"%s\"\n", prio, buffer);
    }

    mq_close(client_qd);
    mq_close(server_qd);
    mq_unlink(CLIENT_QUEUE);

    printf("Client stopped.\n");
    return 0;
}
