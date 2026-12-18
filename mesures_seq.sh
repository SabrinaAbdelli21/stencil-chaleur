#!/bin/bash
for n in 50 100 200 300 500 700 1000 1500 2000 3000 4000 6000 8000; do
  steps=$(( 500000000 / (n * n) ))
  if [ $steps -lt 10 ]; then steps=10; fi
  g=$(./stencil $n $steps | grep gflops | awk '{print $4}')
  echo "$n $g"
done > resultats_seq.dat
