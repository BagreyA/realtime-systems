/*
  posix_mq_server.c
 
  Сервер читает сообщения из очереди /mq_server,
  переводит строку в верхний регистр и отправляет ответ клиенту.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <mqueue.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define SERVER_QUEUE "/mq_server"
#define CLIENT_QUEUE "/mq_client"
#define MAX_SIZE 1024
#define STOP_MSG "exit"

void to_uppercase(char *str) {
    for (int i = 0; str[i]; i++)
        str[i] = toupper((unsigned char)str[i]);
}

int main() {
    struct mq_attr attr;
    mqd_t server_qd, client_qd;
    char buffer[MAX_SIZE];
    unsigned int prio;

    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = MAX_SIZE;
    attr.mq_curmsgs = 0;

    mq_unlink(SERVER_QUEUE);
    server_qd = mq_open(SERVER_QUEUE, O_CREAT | O_RDONLY, 0644, &attr);
    if (server_qd == -1) {
        perror("Server: mq_open (server)");
        exit(1);
    }

    printf("Server started and waiting for messages...\n");

    while (1) {
        ssize_t bytes_read = mq_receive(server_qd, buffer, MAX_SIZE, &prio);
        if (bytes_read < 0) {
            perror("Server: mq_receive");
            continue;
        }

        buffer[bytes_read] = '\0';
        printf("\nReceived message (priority=%u): \"%s\"\n", prio, buffer);

        if (strcmp(buffer, STOP_MSG) == 0) {
            printf("Stop message received — shutting down server.\n");
            break;
        }

        to_uppercase(buffer);

        client_qd = mq_open(CLIENT_QUEUE, O_WRONLY);
        if (client_qd == -1) {
            perror("Server: mq_open (client)");
            continue;
        }

        if (mq_send(client_qd, buffer, strlen(buffer) + 1, prio) == 0) {
            printf("Sent reply (priority=%u): \"%s\"\n", prio, buffer);
        } else {
            perror("Server: mq_send");
        }

        mq_close(client_qd);
    }

    mq_close(server_qd);
    mq_unlink(SERVER_QUEUE);
    printf("Server stopped gracefully.\n");
    return 0;
}
