#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define VECTOR_LENGTH 32000000
#define DEFAULT_THREADS 32

typedef struct
{
    int first;
    int last;
    double *a;
    double *b;
    double time_taken;
} task_data;

pthread_mutex_t mutexsum;
double global_sum = 0.0;

double get_time()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

void *inner_product(void *arg)
{
    task_data *t_data = (task_data *)arg;
    double temp_sum = 0.0;

    double start_time = get_time();
    for (int k = t_data->first; k <= t_data->last; k++)
    {
        temp_sum += t_data->a[k] * t_data->b[k];
    }
    double end_time = get_time();
    t_data->time_taken = end_time - start_time;

    pthread_mutex_lock(&mutexsum);
    global_sum += temp_sum;
    pthread_mutex_unlock(&mutexsum);

    pthread_exit(NULL);
}

int main()
{
    srand(time(NULL));

    int length = VECTOR_LENGTH;
    int num_threads = DEFAULT_THREADS;

    double *a_vector = (double *)calloc(length, sizeof(double));
    double *b_vector = (double *)calloc(length, sizeof(double));
    if (!a_vector || !b_vector)
    {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }

    for (int k = 0; k < length; k++)
    {
        a_vector[k] = (double)(rand() % 100) / 10.0;
        b_vector[k] = (double)(rand() % 100) / 10.0;
    }

    double serial_start = get_time();
    double serial_sum = 0.0;
    for (int k = 0; k < length; k++)
    {
        serial_sum += a_vector[k] * b_vector[k];
    }
    double serial_end = get_time();
    double serial_time = serial_end - serial_start;

    pthread_t *threads = (pthread_t *)malloc(num_threads * sizeof(pthread_t));
    task_data *thread_data = (task_data *)malloc(num_threads * sizeof(task_data));
    if (!threads || !thread_data)
    {
        perror("Thread allocation failed");
        exit(EXIT_FAILURE);
    }

    int segment_size = (int)ceil((double)length / num_threads);
    pthread_mutex_init(&mutexsum, NULL);

    double parallel_start = get_time();
    for (int t = 0; t < num_threads; t++)
    {
        thread_data[t].first = t * segment_size;
        thread_data[t].last = (t + 1) * segment_size - 1;
        if (thread_data[t].last >= length)
            thread_data[t].last = length - 1;
        thread_data[t].a = a_vector;
        thread_data[t].b = b_vector;
        thread_data[t].time_taken = 0.0;

        if (pthread_create(&threads[t], NULL, inner_product, &thread_data[t]) != 0)
        {
            perror("pthread_create failed");
            exit(EXIT_FAILURE);
        }
    }

    for (int t = 0; t < num_threads; t++)
    {
        pthread_join(threads[t], NULL);
    }
    double parallel_end = get_time();
    double parallel_time = parallel_end - parallel_start;

    double speedup = serial_time / parallel_time;
    double efficiency = speedup / num_threads;
    printf("Number of Threads: %d\n", num_threads);
    printf("Inner product result (serial): %.2f\n", serial_sum);
    printf("Inner product result (parallel): %.2f\n", global_sum);
    printf("Serial Execution Time: %.6f seconds\n", serial_time);
    printf("Parallel Execution Time: %.6f seconds\n", parallel_time);
    printf("Speedup: %.2f\n", speedup);
    printf("Efficiency: %.2f\n", efficiency);

    // for (int t = 0; t < num_threads; t++)
    // {
    //     printf("Thread %d execution time: %.6f seconds\n", t, thread_data[t].time_taken);
    // }

    free(threads);
    free(thread_data);
    free(a_vector);
    free(b_vector);
    pthread_mutex_destroy(&mutexsum);

    return 0;
}
