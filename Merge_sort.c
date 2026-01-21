#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define MAX 10000 

// Struct for thread arguments
typedef struct {
    int left;
    int right;
    int *arr;
} ThreadArgs;

// Merge function (same as your original)
void merge(int arr[], int left, int mid, int right) {
    int i, j, k;
    int n1 = mid - left + 1;
    int n2 = right - mid;

    int *L = malloc(n1 * sizeof(int));
    int *R = malloc(n2 * sizeof(int));

    for (i = 0; i < n1; i++)
        L[i] = arr[left + i];
    for (j = 0; j < n2; j++)
        R[j] = arr[mid + 1 + j];

    i = 0;
    j = 0;
    k = left;

    while (i < n1 && j < n2) {
        if (L[i] <= R[j])
            arr[k++] = L[i++];
        else
            arr[k++] = R[j++];
    }

    while (i < n1)
        arr[k++] = L[i++];

    while (j < n2)
        arr[k++] = R[j++];

    free(L);
    free(R);
}

void* threaded_merge_sort(void* arg) {

    ThreadArgs local = *(ThreadArgs*)arg;

    int left = local.left;
    int right = local.right;
    int *arr = local.arr;

    if (left >= right) {
        return NULL; // one element nothing to sort
    }

    int mid = left + (right - left) / 2;

    ThreadArgs *leftArgs = malloc(sizeof(ThreadArgs));
    ThreadArgs *rightArgs = malloc(sizeof(ThreadArgs));
    if (!leftArgs || !rightArgs) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    leftArgs->left = left;
    leftArgs->right = mid;
    leftArgs->arr = arr;

    rightArgs->left = mid + 1;
    rightArgs->right = right;
    rightArgs->arr = arr;

    pthread_t t1, t2;
    int rc1 = pthread_create(&t1, NULL, threaded_merge_sort, leftArgs); //returns 0 if successful
    if (rc1 != 0) {
        threaded_merge_sort(leftArgs);
        free(leftArgs);
    }

    int rc2 = pthread_create(&t2, NULL, threaded_merge_sort, rightArgs);
    if (rc2 != 0) {
        threaded_merge_sort(rightArgs);//sorting still happens but in the current thread not a new one
        free(rightArgs);//no thread is using it since it failed so we need to free it
    }

    //if threads were created
    if (rc1 == 0) {
        pthread_join(t1, NULL);
        free(leftArgs);
    }
    if (rc2 == 0) {
        pthread_join(t2, NULL);
        free(rightArgs);
    }

    //merge two sorted halves
    merge(arr, left, mid, right);

    return NULL;
}

int main() {
    FILE* file = fopen("sample_input.txt", "r");
    if (!file) {
        printf("Error opening file.\n");
        return 1;
    }

    int n;
    if (fscanf(file, "%d", &n) != 1) { //check if file contains a number instead of reading letters or garbage
        fprintf(stderr, "Failed to read number of elements from input.\n");
        fclose(file);
        return 1;
    }
    if (n < 0 || n > MAX) {//incase invalid input like -ve or huge numbers
        fprintf(stderr, "Invalid number of elements: %d (must be 0..%d)\n", n, MAX);
        fclose(file);
        return 1;
    }

    int *arr = malloc(n * sizeof(int)); //allocates needed memory not always max
    if (!arr && n > 0) {
        perror("malloc");
        fclose(file);
        return 1;
    }

    for (int i = 0; i < n; i++) {//checks we read elements correctly
        if (fscanf(file, "%d", &arr[i]) != 1) {
            fprintf(stderr, "Failed to read element %d from input.\n", i);
            free(arr);
            fclose(file);
            return 1;
        }
    }
    fclose(file);

    ThreadArgs topArgs;
    topArgs.left = 0;
    topArgs.right = (n > 0) ? (n - 1) : 0;
    topArgs.arr = arr;


    threaded_merge_sort(&topArgs);


    printf("Sorted array:\n");
    for (int i = 0; i < n; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");
    free(arr);
    return 0;
}
