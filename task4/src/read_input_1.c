#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <string.h>

#define NAME_LEN 256
#define MAX_DEVICES 16

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Использование: %s /dev/input/eventX [/dev/input/eventY ...]\n", argv[0]);
        return 1;
    }

    int count = argc - 1;
    if (count > MAX_DEVICES) {
        fprintf(stderr, "Слишком много устройств (макс %d)\n", MAX_DEVICES);
        return 1;
    }

    struct pollfd fds[MAX_DEVICES];
    char names[MAX_DEVICES][NAME_LEN];

    for (int i = 0; i < count; i++) {
        fds[i].fd = open(argv[i + 1], O_RDONLY);
        if (fds[i].fd < 0) {
            perror("Ошибка открытия устройства");
            return 1;
        }
        fds[i].events = POLLIN;

        if (ioctl(fds[i].fd, EVIOCGNAME(sizeof(names[i])), names[i]) < 0) {
            strcpy(names[i], "Неизвестное устройство");
        }

        printf("[%d] %s — %s\n", i, argv[i + 1], names[i]);
    }

    printf("\nОжидание событий...\n");

    struct input_event ev;

    while (1) {
        int ret = poll(fds, count, -1);
        if (ret < 0) {
            perror("poll");
            break;
        }

        for (int i = 0; i < count; i++) {
            if (fds[i].revents & POLLIN) {
                ssize_t bytes = read(fds[i].fd, &ev, sizeof(struct input_event));
                if (bytes == sizeof(struct input_event)) {
                    if (ev.type == EV_KEY) {
                        printf("[%s] KEY code=%hu value=%d\n",
                               names[i], ev.code, ev.value);
                    }
                }
            }
        }
    }
    for (int i = 0; i < count; i++) close(fds[i].fd);
    return 0;
}