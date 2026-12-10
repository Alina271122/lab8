#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

typedef struct {
    int         id;
    const char *text;
} thread_data_t;

static void *worker(void *arg)
{
    thread_data_t *d = (thread_data_t *)arg;
    for (int line = 1; line <= 3; line++) {
        printf("Потік %d: %s (рядок %d)\n", d->id, d->text, line);
        usleep(200000 + (d->id * 50000));
    }
    return NULL;                            
}

static void *endless(void *arg)
{
    (void)arg;
    unsigned seed = (unsigned)time(NULL);
    while (1) {
        printf("Потік 4 працює і робить затримку...\n");
        fflush(stdout);
        sleep(1 + rand_r(&seed) % 3);       
    }
    return NULL;
}

int main(void)
{
    pthread_t     th[4];
    thread_data_t data[3] = {
        {1, "Перше текстове повідомлення"},
        {2, "Друге текстове повідомлення"},
        {3, "Третє текстове повідомлення"}
    };

    for (int i = 0; i < 3; i++)
        if (pthread_create(&th[i], NULL, worker, &data[i]) != 0) {
            perror("pthread_create");
            return EXIT_FAILURE;
        }
    if (pthread_create(&th[3], NULL, endless, NULL) != 0) {
        perror("pthread_create");
        return EXIT_FAILURE;
    }

    sleep(2);                               
    printf("\n[Головний потік]: Минуло 2 секунди. "
           "Примусове скасування 4-го потоку (pthread_cancel)...\n");
    pthread_cancel(th[3]);

    for (int i = 0; i < 3; i++)             
        pthread_join(th[i], NULL);

    void *status;
    pthread_join(th[3], &status);           
    printf("\n--- Результат перевірки статусу 4-го потоку ---\n");
    if (status == PTHREAD_CANCELED)
        printf("[УСПІХ]: Статус 4-го потоку дорівнює PTHREAD_CANCELED.\n");
    else
        printf("[ПОМИЛКА]: Статус 4-го потоку НЕ дорівнює PTHREAD_CANCELED.\n");
    return EXIT_SUCCESS;
}
