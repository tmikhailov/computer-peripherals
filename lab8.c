#include <stdio.h>
#include <stdlib.h>

union ticks {
    unsigned long long t64;
    struct {
        unsigned int low;
        unsigned int high;
    } t32;
};

void fill_forward(int *x, int n) {
    for (int i = 0; i < n; i++)
        x[i] = (i + 1) % n;
}

void fill_backward(int *x, int n) {
    for (int i = 0; i < n; i++)
        x[i] = (i - 1 + n) % n;
}

void fill_random(int *x, int n) {
    int *p = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++)
        p[i] = i;
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int t = p[i];
        p[i] = p[j];
        p[j] = t;
    }
    for (int i = 0; i < n; i++)
        x[p[i]] = p[(i + 1) % n];
    free(p);
}

long traverse(const int *x, int n, int K) {
    long steps = (long)n * K;
    int k = 0;
    long sum = 0;
    for (long i = 0; i < steps; i++) {
        k = x[k];
        sum += k;
    }
    return sum;
}


double measure(const int *a, int n, int K) {
    union ticks start, end;
    volatile long sink;

    sink = traverse(a, n, 1);

    double min = 1e30;

    for (int rep = 0; rep < 5; rep++) {
        __asm__ __volatile__("rdtsc": "=a"(start.t32.low), "=d"(start.t32.high));

        sink = traverse(a, n, K);

        __asm__ __volatile__("rdtsc": "=a"(end.t32.low),   "=d"(end.t32.high));

        unsigned long long delta = end.t64 - start.t64;
        double cycles = (double)delta / ((double)n * (double)K);

        if (cycles < min)
            min = cycles;
    }

    (void)sink;
    return min;
}

static const char *fmt_size(long n, char *buf) {
    long bytes = n * (long)sizeof(int);
    if (bytes < 1024L * 1024L)
        sprintf(buf, "%ld KB", bytes / 1024L);
    else
        sprintf(buf, "%ld MB", bytes / (1024L * 1024L));
    return buf;
}

int main(void) {
    srand(12345);

    int *a   = NULL;
    int cap = 0;

    printf("%10s %14s %14s %14s\n",  "Bytes", "Forward", "Backward", "Random");
    printf("%10s %14s %14s %14s\n",  "size", "(cyc/elem)", "(cyc/elem)", "(cyc/elem)");

    for (int e = 8; e <= 23; e++) {
        int n = 1 << e;
        int K = 10;

        if (n > cap) {
            free(a);
            a = malloc((size_t)n * sizeof(int));
            if (!a) { perror("malloc");
                return 1;
            }
            cap = n;
        }

        fill_forward(a, n);
        double c_forward = measure(a, n, K);

        fill_backward(a, n);
        double c_backward = measure(a, n, K);

        fill_random(a, n);
        double c_random = measure(a, n, K);

        char buffer[16];
        fmt_size(n, buffer);

        printf(" %10s %14.2f %14.2f %14.2f\n", buffer, c_forward, c_backward, c_random);
    }

    free(a);
    return 0;
}
