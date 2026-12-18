#!/bin/bash
export OMP_PLACES=cores
export OMP_PROC_BIND=close
for t in 1 2 4 8 12 16 24; do
  g=$(OMP_NUM_THREADS=$t numactl --interleave=all ./stencil_omp 4000 100 | grep gflops | awk '{print $4}')
  echo "$t $g"
done > resultats_omp_numa.dat
