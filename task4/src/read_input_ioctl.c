#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>

#define NAME_LEN 256

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Использование: %s /dev/input/eventX\n", argv[0]);
        return 1;
    }

    const char *device = argv[1];
    int fd = open(device, O_RDONLY);
    if (fd < 0) {
        perror("Не удалось открыть устройство");
        return 1;
    }

    char name[NAME_LEN] = "Неизвестно";
    char phys[NAME_LEN] = "Неизвестно";

    if (ioctl(fd, EVIOCGNAME(sizeof(name)), name) < 0) {
        perror("Ошибка EVIOCGNAME");
    }

    if (ioctl(fd, EVIOCGPHYS(sizeof(phys)), phys) < 0) {
        perror("Ошибка EVIOCGPHYS");
    }

    printf("Устройство: %s\n", device);
    printf("Имя: %s\n", name);
    printf("Физический путь: %s\n\n", phys);

    struct input_event ev;
    printf("Чтение событий...\n");

    while (1) {
        ssize_t bytes = read(fd, &ev, sizeof(struct input_event));
        if (bytes < (ssize_t)sizeof(struct input_event)) {
            perror("Ошибка чтения");
            close(fd);
            return 1;
        }

        printf("[%ld.%06ld] type=%hu code=%hu value=%d\n",
               ev.time.tv_sec, ev.time.tv_usec, ev.type, ev.code, ev.value);
    }

    close(fd);
    return 0;
}
