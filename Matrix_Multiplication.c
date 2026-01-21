#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>

// Structure to hold matrix data
typedef struct {
    int rows;
    int cols;
    int **data;
} Matrix;

typedef struct {
    Matrix *A;
    Matrix *B;
    Matrix *C;
    int row;
    int col;
} ElemArg;

typedef struct {
    Matrix *A;
    Matrix *B;
    Matrix *C;
    int row;
} RowArg;


// Function to allocate matrix
Matrix* createMatrix(int rows, int cols) {
    if (rows <= 0 || cols <= 0) return NULL;
    Matrix *m = malloc(sizeof(Matrix));
    if (!m) { perror("malloc"); return NULL; }
    m->rows = rows;
    m->cols = cols;
    m->data = malloc(rows * sizeof(int*));
    if (!m->data) { perror("malloc"); free(m); return NULL; }
    m->data[0] = malloc(rows * cols * sizeof(int));
    if (!m->data[0]) { perror("malloc"); free(m->data); free(m); return NULL; }
    for (int i = 1; i < rows; ++i) {
        m->data[i] = m->data[0] + i * cols;
    }
    return m;
}

// Function to free matrix
void freeMatrix(Matrix *mat) {
    if (!mat) return;
    if (mat->data) {
        if (mat->data[0]) free(mat->data[0]);
        free(mat->data);
    }
    free(mat);
}

// Function to read matrices from file
int readMatrices(Matrix **mat1, Matrix **mat2) {
    FILE *f = fopen("sample_input2.txt", "r");
    if (!f) {
        perror("fopen sample_input2.txt");
        return -1;
    }

    int r1, c1, r2, c2;
    if (fscanf(f, "%d %d", &r1, &c1) != 2) {
        fprintf(stderr, "Failed to read dims of matrix 1\n");
        fclose(f);
        return -1;
    }

    Matrix *A = createMatrix(r1, c1);
    if (!A) { fclose(f); return -1; }

    for (int i = 0; i < r1; ++i) {
        for (int j = 0; j < c1; ++j) {
            if (fscanf(f, "%d", &A->data[i][j]) != 1) {
                fprintf(stderr, "Failed to read A[%d][%d]\n", i, j);
                freeMatrix(A); fclose(f); return -1;
            }
        }
    }

    if (fscanf(f, "%d %d", &r2, &c2) != 2) {
        fprintf(stderr, "Failed to read dims of matrix 2\n");
        freeMatrix(A); fclose(f); return -1;
    }

    Matrix *B = createMatrix(r2, c2);
    if (!B) { freeMatrix(A); fclose(f); return -1; }

    for (int i = 0; i < r2; ++i) {
        for (int j = 0; j < c2; ++j) {
            if (fscanf(f, "%d", &B->data[i][j]) != 1) {
                fprintf(stderr, "Failed to read B[%d][%d]\n", i, j);
                freeMatrix(A); freeMatrix(B); fclose(f); return -1;
            }
        }
    }

    fclose(f);

    if (c1 != r2) {
        fprintf(stderr, "Incompatible matrices: c1=%d, r2=%d\n", c1, r2);
        freeMatrix(A); freeMatrix(B);
        return -1;
    }

    *mat1 = A;
    *mat2 = B;
    return 0;
}

// Function to print matrix
void printMatrix(Matrix *mat) {
    if (!mat) return;
    for (int i = 0; i < mat->rows; i++) {
        for (int j = 0; j < mat->cols; j++) {
            printf("%d", mat->data[i][j]);
            if (j < mat->cols - 1) printf(" ");
        }
        printf("\n");
    }
}

//to compute nanoseconds from timespec
long long timespec_to_ns(const struct timespec *t) {
    return (long long)t->tv_sec * 1000000000LL + (long long)t->tv_nsec;
}

// element thread function
void *elem_worker(void *v) {
    ElemArg *arg = (ElemArg*)v;
    Matrix *A = arg->A;
    Matrix *B = arg->B;
    Matrix *C = arg->C;
    int r = arg->row;
    int c = arg->col;
    long long sum = 0;
    for (int k = 0; k < A->cols; ++k) {
        sum += (long long)A->data[r][k] * (long long)B->data[k][c];
    }
    C->data[r][c] = (int)sum;
    return NULL;
}

// row thread function
void *row_worker(void *v) {
    RowArg *arg = (RowArg*)v;
    Matrix *A = arg->A;
    Matrix *B = arg->B;
    Matrix *C = arg->C;
    int r = arg->row;
    for (int c = 0; c < C->cols; ++c) {
        long long sum = 0;
        for (int k = 0; k < A->cols; ++k) { //multiply row of A × column of B
            sum += (long long)A->data[r][k] * (long long)B->data[k][c];
        }
        C->data[r][c] = (int)sum;
    }
    return NULL;
}

// Method 1: One thread per element
void multiplyMatricesPerElement(Matrix *mat1, Matrix *mat2, Matrix **result) {
    int r1 = mat1->rows;
    int c2 = mat2->cols;

    Matrix *C = createMatrix(r1, c2);
    if (!C) { fprintf(stderr, "Failed to allocate result matrix\n"); exit(EXIT_FAILURE); }

    int total = r1 * c2; //total number of threads needed
    pthread_t *threads = malloc(total * sizeof(pthread_t));//array for holding threads
    ElemArg *args = malloc(total * sizeof(ElemArg));//array for arg
    int *created = malloc(total * sizeof(int));//for tracking if threads are created or not
    if (!threads || !args || !created) { perror("malloc"); exit(EXIT_FAILURE); }

    struct timespec ts, te;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    int idx = 0;
    for (int i = 0; i < r1; ++i) {
        for (int j = 0; j < c2; ++j) {
            args[idx].A = mat1;
            args[idx].B = mat2;
            args[idx].C = C;
            args[idx].row = i;
            args[idx].col = j;
            int rc = pthread_create(&threads[idx], NULL, elem_worker, &args[idx]);
            if (rc != 0) {
                // error compute directly in current thread
                elem_worker(&args[idx]);
                created[idx] = 0;
            } else {
                created[idx] = 1;
            }
            ++idx;
        }
    }

    // join threads that were created
    for (int k = 0; k < total; ++k) {
        if (created[k]) pthread_join(threads[k], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &te);
    long long elapsed_ns = timespec_to_ns(&te) - timespec_to_ns(&ts);

    // print result and time
    printMatrix(C);
    printf("END1 %lld ns (%.3f ms)\n\n", elapsed_ns, elapsed_ns / 1e6);
    free(threads);
    free(args);
    free(created);

    *result = C;
}

// Method 2: One thread per row
void multiplyMatricesPerRow(Matrix *mat1, Matrix *mat2, Matrix **result) {
    int r1 = mat1->rows;
    int c2 = mat2->cols;

    Matrix *C = createMatrix(r1, c2);
    if (!C) { fprintf(stderr, "Failed to allocate result matrix\n"); exit(EXIT_FAILURE); }


    pthread_t *threads = malloc(r1 * sizeof(pthread_t));
    RowArg *args = malloc(r1 * sizeof(RowArg));
    int *created = malloc(r1 * sizeof(int));
    if (!threads || !args || !created) { perror("malloc"); exit(EXIT_FAILURE); }

    struct timespec ts, te;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    for (int i = 0; i < r1; ++i) {
        args[i].A = mat1;
        args[i].B = mat2;
        args[i].C = C;
        args[i].row = i;
        int rc = pthread_create(&threads[i], NULL, row_worker, &args[i]);
        if (rc != 0) {
            // error compute directly with current thread
            row_worker(&args[i]);
            created[i] = 0;
        } else {
            created[i] = 1;
        }
    }

    for (int i = 0; i < r1; ++i) {
        if (created[i]) pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &te);
    long long elapsed_ns = timespec_to_ns(&te) - timespec_to_ns(&ts);

    printMatrix(C);
    printf("END2 %lld ns (%.3f ms)\n", elapsed_ns, elapsed_ns / 1e6);

    free(threads);
    free(args);
    free(created);

    *result = C;

}

int main(void) {
    Matrix *mat1 = NULL, *mat2 = NULL, *result1 = NULL, *result2 = NULL;
    if (readMatrices(&mat1, &mat2) != 0) {
        fprintf(stderr, "Error reading matrices\n");
        return 1;
    }

    multiplyMatricesPerElement(mat1, mat2, &result1);
    multiplyMatricesPerRow(mat1, mat2, &result2);

    freeMatrix(mat1);
    freeMatrix(mat2);
    freeMatrix(result1);
    freeMatrix(result2);
    return 0;
}
