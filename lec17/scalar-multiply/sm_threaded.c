// Build (Linux/macOS):
// gcc -O2 -pthread -std=c11 -o sm_threaded sm_threaded.c
// -O2 sets optimization level to 2
//
// Usage: ./sm_threaded <array_size> <number_of_threads>
// Does one untimed warm-up pass of each version, then times RUNS rounds
// and reports the median time for each version and the speedup
// computed from those two medians.
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
 
#define RUNS 5   // keep this odd so the median is an actual run
 
void scalar_multiply(int *arr, int n, int scalar) {
    for (int i = 0; i < n; i++) {
        arr[i] *= scalar;
    }
}
 
typedef struct thread_args {
    int *arr;
    int n;
    int scalar;
    int thread_id;
    int nthreads;
} thread_args;
 
void *scalar_multiply_parallel(void *arg) {
    thread_args *a = (thread_args *)arg;
 
    int n = a->n;
    int chunk_size = n / a->nthreads;
    int start = a->thread_id * chunk_size;
    int end = (a->thread_id == a->nthreads - 1) ? n : (start + chunk_size);
 
    for (int i = start; i < end; i++) {
        a->arr[i] *= a->scalar;
    }
 
    return NULL;
}
 
// creates nthreads threads, each handling one chunk, and waits for all of them
void run_parallel(int *arr, int n, int scalar, int nthreads,
                  pthread_t *threads, thread_args *args) {
    for (int i = 0; i < nthreads; i++) {
        args[i].arr = arr;
        args[i].n = n;
        args[i].scalar = scalar;
        args[i].thread_id = i;
        args[i].nthreads = nthreads;
 
        pthread_create(&threads[i], NULL, scalar_multiply_parallel, &args[i]);
    }
 
    for (int i = 0; i < nthreads; i++) {
        pthread_join(threads[i], NULL);
    }
}
 
int imin(int x, int y) { return (x < y) ? x : y; }
int imax(int x, int y) { return (x > y) ? x : y; }
 
void print_array_first_last_10(const int *arr, int n) {
    printf("First 10 elements: ");
    for (int i = 0; i < imin(10, n); i++) {
        printf("%d ", arr[i]);
    }
 
    printf("\nLast 10 elements: ");
    for (int i = imax(0, n - 10); i < n; i++) {
        printf("%d ", arr[i]);
    }
 
    printf("\n");
}
 
void fill_array(int *arr, int n, int value) {
    for (int i = 0; i < n; i++) {
        arr[i] = value;
    }
}
 
// returns 1 if every element equals expected, 0 otherwise
int check_array(const int *arr, int n, int expected) {
    for (int i = 0; i < n; i++) {
        if (arr[i] != expected) {
            fprintf(stderr, "Mismatch at index %d: got %d, expected %d\n",
                    i, arr[i], expected);
            return 0;
        }
    }
    return 1;
}
 
double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
 
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}
 
int compare_doubles(const void *x, const void *y) {
    double a = *(const double *)x;
    double b = *(const double *)y;
    return (a > b) - (a < b);
}
 
// sorts times in place; returns the median
double median(double *times, int count) {
    qsort(times, count, sizeof(double), compare_doubles);
    if (count % 2 == 1) {
        return times[count / 2];
    }
    return (times[count / 2 - 1] + times[count / 2]) / 2.0;
}
 
// prints speedup rounded to one decimal, dropping a trailing ".0" (2x, 4x, 5.1x)
void print_speedup(const char *label, double seq_time, double par_time) {
    if (par_time <= 0.0) {
        printf("%s: n/a (parallel time too small to measure)\n", label);
        return;
    }
 
    double speedup = seq_time / par_time;
    long tenths = (long)(speedup * 10.0 + 0.5);
 
    if (tenths == 0) {
        printf("%s: %.2fx\n", label, speedup);   // e.g. tiny arrays: 0.03x
    } else if (tenths % 10 == 0) {
        printf("%s: %ldx\n", label, tenths / 10);
    } else {
        printf("%s: %ld.%ldx\n", label, tenths / 10, tenths % 10);
    }
}
 
int main(int argc, char *argv[]) {
 
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <array_size> <number_of_threads>\n", argv[0]);
        return 1;
    }
 
    int size = (int)strtol(argv[1], NULL, 10);
    int nthreads = (int)strtol(argv[2], NULL, 10);
    int runs = RUNS;
 
    if (nthreads < 1) {
        fprintf(stderr, "Error: Number of threads must be at least 1\n");
        return 1;
    }
 
    int scalar = 3;
 
    int *arr = malloc(size * sizeof(int));
    pthread_t *threads = malloc(nthreads * sizeof(pthread_t));
    thread_args *args = malloc(nthreads * sizeof(thread_args));
    double *seq_times = malloc(runs * sizeof(double));
    double *par_times = malloc(runs * sizeof(double));
    if (!arr || !threads || !args || !seq_times || !par_times) {
        perror("malloc");
        return 1;
    }
 
    fill_array(arr, size, 1);
    printf("Original array (first and last 10 elements):\n");
    print_array_first_last_10(arr, size);
 
    // warm-up (untimed): brings every page into memory and lets the CPU ramp up,
    // so neither version pays those one-time costs in the timed runs
    scalar_multiply(arr, size, scalar);
    fill_array(arr, size, 1);
    run_parallel(arr, size, scalar, nthreads, threads, args);
 
    // timed runs: alternate sequential and parallel so both see the same conditions
    for (int r = 0; r < runs; r++) {
        fill_array(arr, size, 1);
        double seq_start = now_seconds();
        scalar_multiply(arr, size, scalar);
        double seq_end = now_seconds();
        seq_times[r] = seq_end - seq_start;
 
        if (!check_array(arr, size, scalar)) {
            return 1;
        }
 
        fill_array(arr, size, 1);
        double par_start = now_seconds();
        run_parallel(arr, size, scalar, nthreads, threads, args);
        double par_end = now_seconds();
        par_times[r] = par_end - par_start;
 
        if (!check_array(arr, size, scalar)) {
            return 1;
        }
 
        printf("Run %d: seq %.6f s, parallel %.6f s\n", r + 1, seq_times[r], par_times[r]);
    }
 
    printf("After scalar mult (parallel). first and last 10 elements:\n");
    print_array_first_last_10(arr, size);
 
    double seq_median = median(seq_times, runs);
    double par_median = median(par_times, runs);
 
    printf("\nSequential median: %.6f s\n", seq_median);
    printf("Parallel median:   %.6f s\n", par_median);
    print_speedup("Speedup", seq_median, par_median);
 
    free(arr);
    free(threads);
    free(args);
    free(seq_times);
    free(par_times);
 
    return 0;
}
 