/* Measures the lookup time of a generated hash table.
   Usage: perf_test KEYFILE
   Looks up every key of KEYFILE, one key per line, until at least
   LOOKUPS lookups are done, and prints the nanoseconds per lookup.
   With -DINTKEYS, the keys are decimal or 0x hexadecimal integers.  */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef INTKEYS
extern const void *in_word_set (unsigned long);
#else
extern const char *in_word_set (const char *, size_t);
#endif

#define LOOKUPS 2000000

int
main (int argc, char *argv[])
{
  FILE *f;
  char buf[256];
  size_t n = 0, alloc = 1024, i;
#ifdef INTKEYS
  unsigned long *keys;
#else
  char **keys;
  size_t *lens;
#endif
  unsigned long loops, l, found = 0;
  struct timespec t0, t1;

  if (argc != 2 || !(f = fopen (argv[1], "r")))
    return 2;
#ifdef INTKEYS
  keys = malloc (alloc * sizeof (*keys));
#else
  keys = malloc (alloc * sizeof (*keys));
  lens = malloc (alloc * sizeof (*lens));
#endif
  while (fgets (buf, sizeof buf, f))
    {
      size_t len = strcspn (buf, "\r\n");
      buf[len] = '\0';
      if (len == 0 || buf[0] == '%')
        continue;
      if (n == alloc)
        {
          alloc *= 2;
          keys = realloc (keys, alloc * sizeof (*keys));
#ifndef INTKEYS
          lens = realloc (lens, alloc * sizeof (*lens));
#endif
        }
#ifdef INTKEYS
      keys[n] = strtoul (buf, NULL, 0);
#else
      keys[n] = malloc (len + 1);
      memcpy (keys[n], buf, len + 1);
      lens[n] = len;
#endif
      n++;
    }
  fclose (f);

  loops = (LOOKUPS + n - 1) / n;
  clock_gettime (CLOCK_MONOTONIC, &t0);
  for (l = 0; l < loops; l++)
    for (i = 0; i < n; i++)
#ifdef INTKEYS
      found += in_word_set (keys[i]) != NULL;
#else
      found += in_word_set (keys[i], lens[i]) != NULL;
#endif
  clock_gettime (CLOCK_MONOTONIC, &t1);

  if (found != loops * n)
    {
      fprintf (stderr, "%lu of %lu keys not found\n", loops * n - found,
               loops * n);
      return 1;
    }
  printf ("%.2f\n", ((t1.tv_sec - t0.tv_sec) * 1e9
                     + (t1.tv_nsec - t0.tv_nsec)) / (double) (loops * n));
  return 0;
}
