#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>


typedef struct Data {
    int32_t *arr;
    size_t len;
} Data;

static inline int32_t max(int32_t a, int32_t b) { return a > b ? a : b; }
static inline int32_t min(int32_t a, int32_t b) { return a < b ? a : b; }


pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
int32_t MX = INT32_MIN, MN = INT32_MAX;

constexpr unsigned hold_sec = 0;


void *worker(void *arg) {
    Data *d = arg;
    int32_t mx = INT32_MIN, mn = INT32_MAX;

    for (size_t i = 0; i<d->len; ++i){
        mn = min(d->arr[i], mn);
        mx = max(d->arr[i], mx);
    }

    pthread_mutex_lock(&mutex);
    MN = min(MN, mn);
    MX = max(MX, mx);
    pthread_mutex_unlock(&mutex);

    if (hold_sec > 0)
        sleep(hold_sec);
    return NULL;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "использовать: %s THREADS N\n", argv[0]);
        return 1;
    }
    int n_thread = atoi(argv[1]);
    if (n_thread <= 0) {
        fprintf(stderr, "число потоков только положительное\n");
        return 1;
    }
    long long n_arg = atoll(argv[2]);
    if (n_arg <= 0) {
        fprintf(stderr, "размер массива только положительный\n");
        return 1;
    }
    size_t n = (size_t)n_arg;

    pthread_t t[n_thread];
    Data datas[n_thread];

    int32_t *nums = malloc(n * sizeof *nums);
    if (nums == NULL) {
        perror("malloc");
        return 1;
    }
    uint64_t seed = 1;
    for (size_t i = 0; i < n; i++) {
        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;
        nums[i] = (int32_t)(seed >> 32);
    }

    if (hold_sec > 0) {
        printf("PID %d, потоки ждут %u с\n", getpid(), hold_sec);
        fflush(stdout);
    }

    struct timespec ts_start, ts_end;
    clock_gettime(CLOCK_MONOTONIC, &ts_start);

    size_t chunk = n / (size_t)n_thread;
    for (int i = 0; i < n_thread; ++i) {
        size_t start = (size_t)i * chunk;
        size_t len = (i == n_thread - 1) ? n - start : chunk;
        datas[i] = (Data){ .arr = nums + start, .len = len };
        int err = pthread_create(&t[i], NULL, worker, &datas[i]);
        if (err != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            exit(1);
        }
    }
    for (int i = 0; i < n_thread; ++i)
        pthread_join(t[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &ts_end);
    double sec = (double)(ts_end.tv_sec - ts_start.tv_sec)
               + (double)(ts_end.tv_nsec - ts_start.tv_nsec) / 1e9;

    clock_gettime(CLOCK_MONOTONIC, &ts_start);
    int32_t seq_mn = INT32_MAX, seq_mx = INT32_MIN;
    for (size_t i = 0; i < n; i++) {
        seq_mn = min(nums[i], seq_mn);
        seq_mx = max(nums[i], seq_mx);
    }
    clock_gettime(CLOCK_MONOTONIC, &ts_end);
    double seq_sec = (double)(ts_end.tv_sec - ts_start.tv_sec)
                   + (double)(ts_end.tv_nsec - ts_start.tv_nsec) / 1e9;

    printf("потоки (%d): min = %d, max = %d, время: %.6f с\n", n_thread, MN, MX, sec);
    printf("обычный:     min = %d, max = %d, время: %.6f с\n", seq_mn, seq_mx, seq_sec);
    printf("ускорение:   %.2f\n", seq_sec / sec);
    free(nums);
    return 0;
}
