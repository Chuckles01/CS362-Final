CC = mpicc
CFLAGS = -Wall -Wextra -O2

all: titlecase_mpi titlecase_seq

titlecase_mpi: titlecase_mpi.c
	$(CC) $(CFLAGS) -o titlecase_mpi titlecase_mpi.c

titlecase_seq: titlecase_seq.c
	$(CC) $(CFLAGS) -o titlecase_seq titlecase_seq.c

clean:
	rm -f titlecase_mpi titlecase_seq benchmark_results.csv
