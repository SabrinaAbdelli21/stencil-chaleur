
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <mpi.h>

#define STENCIL_SIZE 30

typedef float stencil_t;

/** conduction coeff used in computation */
static const stencil_t alpha = 0.02;

/** threshold for convergence */
static const stencil_t epsilon = 0.0001;

/** max number of steps */
static const int stencil_max_steps = 100000;

static stencil_t*restrict values = NULL;
static stencil_t*restrict prev_values = NULL;

static int size_x = STENCIL_SIZE;
static int size_y = STENCIL_SIZE;
/* nombre de lignes intérieures de ce processus */
static int nloc = 0;
/* y global de la ligne locale 1 */
static int y_debut = 0;
static int haut = MPI_PROC_NULL;  /* voisin du haut */
static int bas  = MPI_PROC_NULL;  /* voisin du bas  */
static MPI_Datatype type_ligne;   /* une ligne de halo : size_x floats contigus */

static void stencil_init(void)
{
  int nlignes = nloc + 2;   /* bande + 2 halos */
  values = malloc(size_x * nlignes * sizeof(stencil_t));
  prev_values = malloc(size_x * nlignes * sizeof(stencil_t));
  int x, yl;
  for(yl = 0; yl < nlignes; yl++)
    for(x = 0; x < size_x; x++)
      values[x + size_x * yl] = 0.0;
  for(yl = 0; yl < nlignes; yl++)
    {
      int yg = y_debut - 1 + yl;                          /* y global */
      values[0 + size_x * yl] = yg;                       /* colonne gauche */
      values[size_x - 1 + size_x * yl] = size_y - yg - 1; /* colonne droite */
      if(yg == 0)                                         /* ligne du haut */
        for(x = 0; x < size_x; x++) values[x + size_x * yl] = x;
      if(yg == size_y - 1)                                /* ligne du bas */
        for(x = 0; x < size_x; x++) values[x + size_x * yl] = size_x - x - 1;
    }
  memcpy(prev_values, values, size_x * nlignes * sizeof(stencil_t));
}

static void stencil_free(void)
{
  free(values);
  free(prev_values);
}

/** display a (part of) the stencil values */
static void stencil_display(int x0, int x1, int y0, int y1)
{
  int x, y;
  for(y = y0; y <= y1; y++)
    {
      for(x = x0; x <= x1; x++)
        {
          printf("%8.5g ", values[x + size_x * y]);
        }
      printf("\n");
    }
}

static void stencil_save(void)
{
  const char*filename = "stencil.pgm";
  fprintf(stderr, "# saving to file %s...\n", filename);
  FILE*fp = fopen(filename, "wb");
  if(!fp)
    {
      perror("Failed to open file");
    }
  fprintf(fp, "P5\n%d %d\n255\n", size_x, size_y);
  const stencil_t dynamic_range = (size_x > size_y) ? size_x : size_y;
  int x, y;
  for(y = 0; y < size_y; y++)
    {
      for(x = 0; x < size_x; x++)
        {
          uint8_t gray = (uint8_t)( 255.0 * (values[x + size_x * y] / dynamic_range));
          fwrite(&gray, sizeof(uint8_t), 1, fp);
        }
    }
  fclose(fp);
}

/** compute the next stencil step, return 1 if computation has converged */
static int stencil_step(void)
{
  int convergence = 1;
  /* switch buffers */
  stencil_t*tmp = prev_values;
  prev_values = values;
  values = tmp;

  /* échange 1 : j'envoie ma dernière ligne en bas, je reçois mon halo haut */
  MPI_Sendrecv(&prev_values[size_x * nloc], 1, type_ligne, bas, 0,
               &prev_values[0], 1, type_ligne, haut, 0,
               MPI_COMM_WORLD, MPI_STATUS_IGNORE);
  /* échange 2 : j'envoie ma première ligne en haut, je reçois mon halo bas */
  MPI_Sendrecv(&prev_values[size_x * 1], 1, type_ligne, haut, 1,
               &prev_values[size_x * (nloc + 1)], 1, type_ligne, bas, 1,
               MPI_COMM_WORLD, MPI_STATUS_IGNORE);

  int x, y;
  for(y = 1; y <= nloc; y++)
    {
      for(x = 1; x < size_x - 1; x++)
        {
          values[x + size_x * y] =
            alpha * ( prev_values[x - 1 + size_x * y] +
                      prev_values[x + 1 + size_x * y] +
                      prev_values[x + size_x * (y - 1)] +
                      prev_values[x + size_x * (y + 1)]) +
            (1.0 - 4.0 * alpha) * prev_values[x + size_x * y];
          const int c = (fabs(prev_values[x + size_x * y] - values[x + size_x * y]) <= epsilon);
          convergence &= c;
        }
    }
  MPI_Allreduce(MPI_IN_PLACE, &convergence, 1, MPI_INT, MPI_LAND, MPI_COMM_WORLD);
  return convergence;
}

int main(int argc, char**argv)
{
  MPI_Init(&argc, &argv);
  int rang, P;
  MPI_Comm_rank(MPI_COMM_WORLD, &rang);
  MPI_Comm_size(MPI_COMM_WORLD, &P);
    int max_steps = stencil_max_steps;
  if(argc > 1) { size_x = atoi(argv[1]); size_y = size_x; }
  if(argc > 2) { max_steps = atoi(argv[2]); }
  int nb_int  = size_y - 2;
  int base    = nb_int / P;
  int reste   = nb_int % P;
  nloc    = base + (rang < reste ? 1 : 0);
  y_debut = 1 + rang * base + (rang < reste ? rang : reste);
  haut    = (rang == 0)     ? MPI_PROC_NULL : rang - 1;
  bas     = (rang == P - 1) ? MPI_PROC_NULL : rang + 1;
  MPI_Type_contiguous(size_x, MPI_FLOAT, &type_ligne);
  MPI_Type_commit(&type_ligne);
  int affiche = 0;

  stencil_init();

  
  if(affiche) { printf("# init:\n"); stencil_display(0, size_x - 1, 0, size_y - 1); }

  struct timespec t1, t2;
  clock_gettime(CLOCK_MONOTONIC, &t1);
  int s;
  for(s = 0; s < max_steps; s++)
    {
      int convergence = stencil_step();
      if(convergence)
        {
          break;
        }
    }
  clock_gettime(CLOCK_MONOTONIC, &t2);
  const double t_usec = (t2.tv_sec - t1.tv_sec) * 1000000.0 + (t2.tv_nsec - t1.tv_nsec) / 1000.0;
  if(rang == 0)
    {
      printf("# size = %d\n", size_x);
      printf("# steps = %d\n", s);
      printf("# time = %g usecs.\n", t_usec);
      printf("# gflops = %g\n", (6.0 * size_x * size_y * s) / (t_usec * 1000));
    }
  if(affiche) { stencil_display(0, size_x - 1, 0, size_y - 1); stencil_save(); }
  stencil_free();
  MPI_Type_free(&type_ligne);
  MPI_Finalize();
  return 0;
}
