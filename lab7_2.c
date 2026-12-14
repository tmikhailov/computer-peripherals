#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <cblas.h>

static void mat_mul_blas(const float *X, const float *Y, float *Z, int n)
{
    cblas_sgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans,
                n, n, n,
                1.0f, X, n,
                Y, n,
                0.0f, Z, n);
}

static void mat_add_blas(const float *X, const float *Y, float *Z, int size)
{
    cblas_saxpy(size, 1.0f, Y, 1, Z, 1);
}

static void mat_sub_blas(const float *X, const float *Y, float *Z, int size)
{
    cblas_saxpy(size, -1.0f, Y, 1, Z, 1);
}

static void mat_scale_blas(const float *X, float alpha, float *Z, int size)
{
    cblas_sscal(size, alpha, Z, 1);
}

void invert(const float *A, float *A_inv, int n, int m)
{
    size_t sz = (size_t)n * n;
    int size = n * n;

    float *B = malloc(sz * sizeof(float));
    float *R = malloc(sz * sizeof(float));
    float *S = malloc(sz * sizeof(float));
    float *T = malloc(sz * sizeof(float));

    if (!B || !R || !S || !T) {
        fprintf(stderr, "malloc failed\n");
        free(B); free(R); free(S); free(T);
        exit(1);
    }

    float norm1 = 0.0f, norm_inf = 0.0f;

    for (int j = 0; j < n; ++j) {
        float s = 0.0f;
        for (int i = 0; i < n; ++i)
            s += fabsf(A[i * n + j]);
        if (s > norm1)
            norm1 = s;
    }
    for (int i = 0; i < n; ++i) {
        float s = 0.0f;
        for (int j = 0; j < n; ++j)
            s += fabsf(A[i * n + j]);
        if (s > norm_inf)
            norm_inf = s;
    }

    const float scale = 1.0f / (norm1 * norm_inf);

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            B[i * n + j] = A[j * n + i];
    mat_scale_blas(B, scale, B, size);

    mat_mul_blas(B, A, T, n);

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            R[i * n + j] = (i == j) ? 1.0f : 0.0f;
    mat_sub_blas(R, T, R, size);

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            S[i * n + j] = (i == j) ? 1.0f : 0.0f;

    for (int it = 1; it < m; ++it) {
        mat_mul_blas(R, S, T, n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                S[i * n + j] = (i == j) ? 1.0f : 0.0f;
        mat_add_blas(S, T, S, size);
    }

    mat_mul_blas(S, B, A_inv, n);

    free(B); free(R); free(S); free(T);
}

int main(void)
{
    int n = 2048;
    int m = 10;

    size_t sz = (size_t)n * n;
    float *A     = malloc(sz * sizeof(float));
    float *A_inv = malloc(sz * sizeof(float));
    float *P     = malloc(sz * sizeof(float));

    if (!A || !A_inv || !P) {
        fprintf(stderr, "malloc failed\n");
        free(A); free(A_inv); free(P);
        return 1;
    }

    for (int i = 0; i < n * n; i++) {
        A[i] = 1.0f;
    }
    for (int i = 0; i < n; i++) {
        A[i * n + i] = (float)n + 2.0f; 
    }

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    invert(A, A_inv, n, m);

    clock_gettime(CLOCK_MONOTONIC, &end);

    double result = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;

    printf("N = %d, M = %d\n", n, m);
    printf("Time: %.6f s\n", result);

    mat_mul_blas(A, A_inv, P, n);

    float max = 0.0f;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            float e = (i == j) ? 1.0f : 0.0f;
            float d = fabsf(P[i * n + j] - e);
            if (d > max) max = d;
        }

    printf("max|A*A^-1 - E| = %g\n", max);

    free(A);
    free(A_inv);
    free(P);
    return 0;
}
