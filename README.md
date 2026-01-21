# Threaded Merge Sort & Matrix Multiplication

This folder contains two multithreaded C programs:
1. **Merge Sort using POSIX threads** : performs merge sort on a list of integers read from a file.
2. **Matrix Multiplication using POSIX threads** : performs matrix multiplication using two different threading strategies:
   - One thread per **element**
   - One thread per **row**

Each program is built and run using the same Makefile.  
You can easily switch between them by commenting/uncommenting the relevant section inside the `Makefile`.


## **Folder Structure**

    ├── Makefile
    ├── matrix_mult
    ├── Matrix_Multiplication.c
    ├── merge_sort
    ├── Merge_sort.c
    ├── README.md
    ├── sample_input2.txt
    └── sample_input.txt


##  **Prerequisites**

To compile and run these programs, you need a C compiler with POSIX thread support.

### **Install prerequisites on Ubuntu:**
```bash```

```sudo apt update```

```sudo apt install build-essential```

##  **Steps to Compile and Run Merge Sort**
1. Open the Makefile.

2. Uncomment the Merge Sort section.

3. Comment out the Matrix Multiplication section.

3. Run: ```make```

    ```make run```

##  **Steps to Compile and Run Matrix Multiplication**
1. Open the Makefile.

2. Uncomment the Matrix Multiplication section.

3. Comment out the Merge Sort section.

3. Run: ```make```

    ```make run```

## Performance Comparison and Analysis
1. Method 1: One thread per element

    - Creates one thread for each element in the result matrix.

    - Each thread computes a single element by performing the full dot product of a row from Matrix A and a column from Matrix B.

    - This approach maximizes parallelism but also creates a large number of threads (up to r1 * c2), which increases thread creation and context switching overhead.

    - Execution time: 23.083 ms

2. Method 2: One thread per row

    - Creates one thread for each row of the result matrix.

    - Each thread computes all elements in one row.

    - This approach uses fewer threads (r1 total) and therefore reduces overhead and achieves faster execution.

    - Execution time: 0.815 ms

