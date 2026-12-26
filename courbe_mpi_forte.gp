set terminal pngcairo size 800,500
set output 'courbe_mpi_forte.png'
set xlabel "Nombre de processus MPI / threads OpenMP"
set ylabel "Gflop/s"
set grid
set key top left box
set xrange [0:25]
set yrange [0:*]
plot 'resultats_mpi_forte.dat' using 1:2 with linespoints pt 7 title "MPI pur", \
     'resultats_omp_numa.dat'  using 1:2 with linespoints pt 5 title "OpenMP avec numactl --interleave=all", \
     'resultats_omp.dat'       using 1:2 with linespoints pt 9 title "OpenMP sans numactl"
