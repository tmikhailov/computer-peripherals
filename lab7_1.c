#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

static void mat_mul(const float *X, const float *Y, float *Z, int n) {
    typedef float v4sf __attribute__((vector_size(16)));

    for (int i = 0; i < n; ++i) {
        float *Zi = Z + (size_t)i * n;

        for (int j = 0; j < n; j += 4)
            *(v4sf*)(Zi + j) = (v4sf){0.0f, 0.0f, 0.0f, 0.0f};

        for (int k = 0; k < n; ++k) {
            const float x = X[(size_t)i * n + k];
            const float *Yk = Y + (size_t)k * n;
            v4sf vx = {x, x, x, x};

            for (int j = 0; j < n; j += 4) {
                v4sf vy = *((v4sf*)(Yk + j));
                v4sf vz = *((v4sf*)(Zi + j));
                vz += vx * vy;
                *((v4sf*)(Zi + j)) = vz;
            }
        }
    }
}

void invert(const float *A, float *A_inv, int n, int m) {
    size_t sz = (size_t)n * n;
    float *B = malloc(sz * sizeof(float));
    float *R = malloc(sz * sizeof(float));
    float *S = malloc(sz * sizeof(float));
    float *T = malloc(sz * sizeof(float));

    if (!B || !R || !S || !T) {
        fprintf(stderr, "malloc failed\n");
        free(B);
        free(R);
        free(S);
        free(T);
        return;
    }

    float norm1 = 0.0f, norm_inf = 0.0f;

    for (int j = 0; j < n; ++j) {
        float s = 0.0f;
        for (int i = 0; i < n; ++i) s += fabsf(A[i * n + j]);
        if (s > norm1) norm1 = s;
    }
    for (int i = 0; i < n; ++i) {
        float s = 0.0f;
        for (int j = 0; j < n; ++j) s += fabsf(A[i * n + j]);
        if (s > norm_inf) norm_inf = s;
    }

    const float scale = 1.0f / (norm1 * norm_inf);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            B[i * n + j] = A[j * n + i] * scale;

    mat_mul(B, A, T, n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            R[i * n + j] = ((i == j) ? 1.0f : 0.0f) - T[i * n + j];

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            S[i * n + j] = (i == j) ? 1.0f : 0.0f;

    for (int it = 1; it < m; ++it) {
        mat_mul(R, S, T, n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                S[i * n + j] = ((i == j) ? 1.0f : 0.0f) + T[i * n + j];
    }

    mat_mul(S, B, A_inv, n);

    free(B);
    free(R);
    free(S);
    free(T);
}

static void test_4x4(void) {
    int n = 4, m = 100; 

    float A[16] = {
        2.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 3.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 4.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 5.0f
    };
    float expected[16] = {
        0.5f,        0.0f,       0.0f, 0.0f,
        0.0f,  1.0f / 3.0f,      0.0f, 0.0f,
        0.0f,        0.0f,      0.25f, 0.0f,
        0.0f,        0.0f,       0.0f, 0.2f
    };
    float A_inv[16];

    invert(A, A_inv, n, m);

    printf("  A_inv:\n");
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j)
            printf("    %12.6f", A_inv[i * n + j]);
        printf("\n");
    }
    printf("  expected:\n");
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j)
            printf("    %12.6f", expected[i * n + j]);
        printf("\n");
    }
}

int main(void) {
    test_4x4();

    int n = 2048;
    int m = 10;

    size_t sz = (size_t)n * n;
    float *A     = malloc(sz * sizeof(float));
    float *A_inv = malloc(sz * sizeof(float));
    if (!A || !A_inv) {
        fprintf(stderr, "malloc failed\n");
        return 1;
    }

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            A[i * n + j] = (i == j) ? 1.0f : 2.0f;

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    invert(A, A_inv, n, m);

    clock_gettime(CLOCK_MONOTONIC, &end);

    double result = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;

    printf("Time: %.6f s\n", result);

    free(A);
    free(A_inv);
    return 0;
}
