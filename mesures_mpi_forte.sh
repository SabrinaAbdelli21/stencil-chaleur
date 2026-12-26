#!/bin/bash
# Scalabilité forte MPI pur, 1 nœud : taille 4000, 100 itérations
for p in 1 2 4 8 12 16 24; do
  g=$(mpirun -n $p --map-by core --bind-to core ./stencil_mpi 4000 100 | grep gflops | awk '{print $4}')
  echo "$p $g"
done > resultats_mpi_forte.dat
