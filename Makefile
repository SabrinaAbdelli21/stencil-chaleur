CC      = gcc
CFLAGS += -Wall -g -O4
LDLIBS += -lm -lrt

all: stencil

clean:
	-rm stencil

mrproper: clean
	-rm *~

archive: stencil.c Makefile
	( cd .. ; tar czf stencil.tar.gz stencil/ )

stencil_omp: stencil_omp.c
	$(CC) $(CFLAGS) -fopenmp stencil_omp.c $(LDLIBS) -o stencil_omp
stencil_mpi: stencil_mpi.c
	mpicc $(CFLAGS) stencil_mpi.c $(LDLIBS) -o stencil_mpi
