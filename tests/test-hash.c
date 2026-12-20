/*
   Tests the hash function generated with %omit-lookup-function and --chm
   or --chm3, in a separate compilation unit.
   Reads a keyword list, one keyword per line, and checks that the hash
   value of each keyword is its index in the list.
*/

#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
class Perfect_Hash
{
public:
  static unsigned int hash (const char *str, size_t len);
};
# define HASH Perfect_Hash::hash
#else
extern unsigned int hash (const char *str, size_t len);
# define HASH hash
#endif

#define MAX_LEN 80
#define MAX_KEYWORDS 1000

static char keywords[MAX_KEYWORDS][MAX_LEN];

int
main (int argc, char *argv[])
{
  FILE *f;
  unsigned int n = 0;
  unsigned int i;

  if (argc != 2 || !(f = fopen (argv[1], "r")))
    return 1;
  while (n < MAX_KEYWORDS && fgets (keywords[n], MAX_LEN, f))
    {
      size_t len = strlen (keywords[n]);
      if (len > 0 && keywords[n][len - 1] == '\n')
        keywords[n][--len] = '\0';
      if (len > 0 && keywords[n][len - 1] == '\r')
        keywords[n][--len] = '\0';
      n++;
    }
  fclose (f);

  for (i = 0; i < n; i++)
    if (HASH (keywords[i], strlen (keywords[i])) != i)
      {
        printf ("hash (\"%s\") is not %u\n", keywords[i], i);
        return 1;
      }

  /* A non-keyword has some hash value, the caller has to compare.  */
  i = HASH ("not a keyword", 13);
  if (i >= n || strcmp (keywords[i], "not a keyword") == 0)
    {
      printf ("hash (\"not a keyword\") = %u\n", i);
      return 1;
    }

  return 0;
}
