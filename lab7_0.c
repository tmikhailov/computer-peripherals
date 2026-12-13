#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

static void mat_mul(const float * X, const float * Y, float * Z, int n)
{
    for (int i = 0; i < n; ++i) {
        float * Zi = Z + (size_t)i * n;

        for (int j = 0; j < n; ++j)
            Zi[j] = 0.0f;

        for (int k = 0; k < n; ++k) {
            const float x = X[(size_t)i * n + k];
            const float * Yk = Y + (size_t)k * n;

            for (int j = 0; j < n; ++j)
                Zi[j] += x * Yk[j];
        }
    }
}

void invert(const float *A, float *A_inv, int n, int m)
{
    size_t sz = (size_t)n * n;

    float *B = malloc(sz * sizeof(float));
    float *R = malloc(sz * sizeof(float));
    float *S = malloc(sz * sizeof(float));
    float *T = malloc(sz * sizeof(float));

    if (!B || !R || !S || !T) {
        fprintf(stderr, "Memory allocation error\n");
        free(B);
        free(R);
        free(S);
        free(T);
        return;
    }

    float norm1 = 0.0f;
    float norm_inf = 0.0f;

    for (int j = 0; j < n; ++j) {
        float s = 0.0f;
        for (int i = 0; i < n; ++i)
            s += fabsf(A[(size_t)i * n + j]);
        if (s > norm1)
            norm1 = s;
    }

    for (int i = 0; i < n; ++i) {
        float s = 0.0f;
        for (int j = 0; j < n; ++j)
            s += fabsf(A[(size_t)i * n + j]);
        if (s > norm_inf)
            norm_inf = s;
    }

    const float scale = 1.0f / (norm1 * norm_inf);

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            B[(size_t)i * n + j] = A[(size_t)j * n + i] * scale;

    mat_mul(B, A, T, n);

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            R[(size_t)i * n + j] =
                ((i == j) ? 1.0f : 0.0f) - T[(size_t)i * n + j];

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            S[(size_t)i * n + j] = (i == j) ? 1.0f : 0.0f;

    for (int it = 1; it < m; ++it) {
        mat_mul(R, S, T, n);

        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                S[(size_t)i * n + j] =
                    ((i == j) ? 1.0f : 0.0f) + T[(size_t)i * n + j];
    }

    mat_mul(S, B, A_inv, n);

    free(B);
    free(R);
    free(S);
    free(T);
}

int main(void)
{
    int n = 2048;
    int m = 10;

    size_t sz = (size_t)n * n;

    float *A = malloc(sz * sizeof(float));
    float *A_inv = malloc(sz * sizeof(float));
    float *P = malloc(sz * sizeof(float));

    if (!A || !A_inv || !P) {
        fprintf(stderr, "Memory allocation error\n");
        free(A);
        free(A_inv);
        free(P);
        return 1;
    }

    const float c = 0.02f / n;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            A[i * n + j] = (i == j) ? (1.0f + c) : c;

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    invert(A, A_inv, n, m);

    clock_gettime(CLOCK_MONOTONIC, &end);

    double result = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;

    printf("Time: %.6f s\n", result);

    mat_mul(A, A_inv, P, n);

    float max = 0.0f;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            float e = (i == j) ? 1.0f : 0.0f;
            float d = fabsf(P[(size_t)i * n + j] - e);
            if (d > max) max = d;
        }

    printf("max|A*A^-1 - E| = %g\n", max);

    free(A);
    free(A_inv);
    free(P);
    return 0;
}
