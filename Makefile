### For Merge Sort

CC = gcc
CFLAGS = -Wall -Wextra -pthread -O2
TARGET = merge_sort
SRC = Merge_sort.c

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	@if [ -f sample_input.txt ]; then \
		echo "Running with sample_input..."; \
		./$(TARGET); \
	else \
		echo "Error: 'sample_input' file not found."; \
		exit 1; \
	fi	

clean:
	rm -f $(TARGET)

##########################################################################

### For Matrix Multiplication

# CC = gcc
# CFLAGS = -Wall -Wextra -pthread -O2
# TARGET = matrix_mult
# SRC = Matrix_Multiplication.c

# .PHONY: all clean run

# all: $(TARGET)

# $(TARGET): $(SRC)
# 	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

# run: $(TARGET)
# 	@if [ -f sample_input2.txt ]; then \
# 		echo "Running with sample_input2.txt..."; \
# 		./$(TARGET); \
# 	else \
# 		echo "Error: sample_input2.txt not found."; \
# 	fi

# clean:
# 	rm -f $(TARGET)
