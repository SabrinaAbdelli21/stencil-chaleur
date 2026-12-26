#!/bin/bash
# Scalabilité faible MPI pur, 1 nœud : n²/p constant (n = 2000 × √p), 1000 itérations
for config in "1 2000" "4 4000" "9 6000" "16 8000"; do
  set -- $config
  p=$1
  n=$2
  sortie=$(mpirun -n $p --map-by core --bind-to core ./stencil_mpi $n 1000)
  t=$(echo "$sortie" | grep time | awk '{print $4}')
  g=$(echo "$sortie" | grep gflops | awk '{print $4}')
  echo "$p $n $t $g"
done > resultats_mpi_faible.dat
