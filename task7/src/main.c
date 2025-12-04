#include <pthread.h>

extern void *controller_thread(void *);
extern void *input_thread(void *);

int main() {
    pthread_t controller, input;
    pthread_create(&controller, NULL, controller_thread, NULL);
    pthread_create(&input, NULL, input_thread, NULL);

    pthread_join(controller, NULL);
    pthread_join(input, NULL);
    return 0;
}
