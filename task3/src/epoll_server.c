/*
  epoll_server.c — Асинхронный сервер с epoll + eventfd + поток событий
 
  Компиляция:
    gcc epoll_server.c -o epoll_server -pthread -Wall
 
  Запуск:
    ./epoll_server
 
  Тестирование:
    socat - UNIX-CONNECT:/tmp/epoll_server.sock
    echo "hello server" | socat - UNIX-CONNECT:/tmp/epoll_server.sock
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <pthread.h>
#include <fcntl.h>
#include <signal.h>

#define SOCKET_PATH "/tmp/epoll_server.sock"
#define MAX_EVENTS 64
#define BUF_SIZE 1024

static int running = 1;
static int event_fd_global = -1;

/* --- Сигнал для завершения --- */
void handle_signal(int sig) {
    running = 0;
}

/* --- Поток, генерирующий внутренние события --- */
void *event_thread_func(void *arg) {
    int efd = *(int *)arg;
    uint64_t counter = 1;

    while (running) {
        sleep(5);
        if (write(efd, &counter, sizeof(counter)) == -1) {
            perror("event_thread: write");
            break;
        }
        printf("[event-thread] internal event sent (value=%llu)\n",
               (unsigned long long)counter);
        counter++;
    }
    return NULL;
}

int make_socket_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int main() {
    int listen_fd, epoll_fd;
    struct sockaddr_un addr;

    signal(SIGINT, handle_signal);
    unlink(SOCKET_PATH); // очистка старого сокета

    // 1. Создание UNIX-сокета
    listen_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (listen_fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(listen_fd, 10) == -1) {
        perror("listen");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    make_socket_nonblocking(listen_fd);

    // 2. Создаём eventfd (внутренние события)
    event_fd_global = eventfd(0, EFD_NONBLOCK);
    if (event_fd_global == -1) {
        perror("eventfd");
        exit(EXIT_FAILURE);
    }

    // 3. Создаём epoll и добавляем туда listen_fd + eventfd
    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        perror("epoll_create1");
        exit(EXIT_FAILURE);
    }

    struct epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = listen_fd;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, listen_fd, &ev);

    ev.events = EPOLLIN;
    ev.data.fd = event_fd_global;
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, event_fd_global, &ev);

    printf("Server started. Listening on %s\n", SOCKET_PATH);

    // 4. Запускаем поток для внутренних событий
    pthread_t event_thread;
    pthread_create(&event_thread, NULL, event_thread_func, &event_fd_global);

    struct epoll_event events[MAX_EVENTS];

    // 5. Основной цикл epoll
    while (running) {
        int n = epoll_wait(epoll_fd, events, MAX_EVENTS, 1000);
        if (n == -1) {
            if (errno == EINTR) continue;
            perror("epoll_wait");
            break;
        }

        for (int i = 0; i < n; i++) {
            int fd = events[i].data.fd;

            // Новое подключение
            if (fd == listen_fd) {
                int client_fd = accept(listen_fd, NULL, NULL);
                if (client_fd == -1) {
                    perror("accept");
                    continue;
                }

                make_socket_nonblocking(client_fd);
                struct epoll_event client_ev;
                client_ev.events = EPOLLIN | EPOLLRDHUP;
                client_ev.data.fd = client_fd;
                epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &client_ev);

                printf("New client connected (fd=%d)\n", client_fd);
            }

            // Внутренние события от eventfd
            else if (fd == event_fd_global) {
                uint64_t value;
                read(event_fd_global, &value, sizeof(value));
                printf("[main] internal event received (value=%llu)\n",
                       (unsigned long long)value);
            }

            else {
                char buf[BUF_SIZE];
                ssize_t count = read(fd, buf, sizeof(buf));

                if (count <= 0 || (events[i].events & EPOLLRDHUP)) {
                    printf("Client disconnected (fd=%d)\n", fd);
                    close(fd);
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
                } else {
                    buf[count] = '\0';
                    printf("Received from fd=%d: \"%s\"\n", fd, buf);
                    write(fd, buf, strlen(buf));
                }
            }
        }
    }

    close(epoll_fd);
    close(event_fd_global);
    close(listen_fd);
    unlink(SOCKET_PATH);
    pthread_join(event_thread, NULL);

    printf("Server stopped.\n");
    return 0;
}


/*
 Почему epoll масштабируется лучше, чем poll/select:

 O(1) масштабируемость — epoll отслеживает только активные файловые дескрипторы.
   В poll/select нужно каждый раз передавать список всех дескрипторов (O(n)).

 Не копирует массив дескрипторов при каждом вызове.
   epoll хранит внутренние структуры ядра и сообщает только о событиях.

 Поддерживает edge-triggered (EPOLLET) режим:
   уведомления приходят только при изменении состояния (уменьшает количество системных вызовов).

 Подходит для тысяч соединений (веб-сервера, брокеры сообщений, игровые серверы),
   где select/poll становятся узким местом из-за перебора массива.
*/
