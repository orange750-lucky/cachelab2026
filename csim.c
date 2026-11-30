#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  int v;
  unsigned long tag;
  unsigned long time;
} Line;

typedef struct {
  Line **lines;
  int set_count;
  int lines_per_set;
} Cache;

void help(const char *name)
{
  printf("Usage: %s [-hv] -s <num> -E <num> -b <num> -t <file>\n"
         "Options:\n"
         "  -h         Print this help message.\n"
         "  -v         Optional verbose flag.\n"
         "  -s <num>   Number of set index bits.\n"
         "  -E <num>   Number of lines per set.\n"
         "  -b <num>   Number of block offset bits.\n"
         "  -t <file>  Trace file.\n",
         name);
}

int num(char *s)
{
  int x = 0;
  for (int i = 0; s[i] != '\0'; ++i)
    x = x * 10 + s[i] - '0';
  return x;
}

int args(int ac, char **av, int *s, int *e, int *b, char **file, int *verb)
{
  for (int i = 1; i < ac; ++i)
  {
    char *op = av[i];

    if (op[0] != '-' || op[1] == '\0' || op[2] != '\0')
      return -1;

    if (op[1] == 'h')
    {
      help(av[0]);
      return 1;
    }
    else if (op[1] == 'v')
    {
      *verb = 1;
    }
    else if (op[1] == 's' || op[1] == 'E' || op[1] == 'b' || op[1] == 't')
    {
      if (i + 1 >= ac || av[i + 1][0] == '-')
        return -1;

      ++i;
      if (op[1] == 's')
        *s = num(av[i]);
      else if (op[1] == 'E')
        *e = num(av[i]);
      else if (op[1] == 'b')
        *b = num(av[i]);
      else
        *file = av[i];
    }
    else
      return -1;
  }

  if (*s < 0 || *e <= 0 || *b < 0 || *file == NULL)
    return -1;
  return 0;
}

Cache *init(int s, int e)
{
  Cache *cache = malloc(sizeof(Cache));
  if (cache == NULL)
    return NULL;

  cache->set_count = 1 << s;
  cache->lines_per_set = e;
  cache->lines = malloc(cache->set_count * sizeof(Line *));
  if (cache->lines == NULL)
  {
    free(cache);
    return NULL;
  }

  for (int i = 0; i < cache->set_count; ++i)
  {
    cache->lines[i] = calloc(e, sizeof(Line));
    if (cache->lines[i] == NULL)
    {
      for (int j = 0; j < i; ++j)
        free(cache->lines[j]);
      free(cache->lines);
      free(cache);
      return NULL;
    }
  }
  return cache;
}

void destroy(Cache *cache)
{
  if (cache == NULL)
    return;
  for (int i = 0; i < cache->set_count; ++i)
    free(cache->lines[i]);
  free(cache->lines);
  free(cache);
}

unsigned long setno(unsigned long ad, int s, int b)
{
  unsigned long mask = (1UL << s) - 1;
  return (ad >> b) & mask;
}

unsigned long gettag(unsigned long ad, int s, int b)
{
  return ad >> (s + b);
}

void access(Cache *c, unsigned long ad, int s, int b, unsigned long *tm,
            int *hit, int *miss, int *evict, int verb, char op)
{
  unsigned long si = setno(ad, s, b);
  unsigned long tg = gettag(ad, s, b);
  Line *set = c->lines[si];
  int pos = -1;
  unsigned long old = 0;

  for (int i = 0; i < c->lines_per_set; ++i)
  {
    if (set[i].v && set[i].tag == tg)
    {
      pos = i;
      break;
    }
  }

  if (pos >= 0)
  {
    ++*hit;
    set[pos].time = ++*tm;
    if (verb)
      printf("%c hit\n", op);
    return;
  }

  ++*miss;
  for (int i = 0; i < c->lines_per_set; ++i)
  {
    if (!set[i].v)
    {
      pos = i;
      break;
    }
  }

  if (pos < 0)
  {
    pos = 0;
    old = set[0].time;
    for (int i = 1; i < c->lines_per_set; ++i)
    {
      if (set[i].time < old)
      {
        old = set[i].time;
        pos = i;
      }
    }
    ++*evict;
    if (verb)
      printf("%c miss eviction\n", op);
  }
  else if (verb)
    printf("%c miss\n", op);

  set[pos].v = 1;
  set[pos].tag = tg;
  set[pos].time = ++*tm;
}

int trace(Cache *c, char *file, int s, int b, int verb, int *hit, int *miss,
          int *evict)
{
  FILE *fp = fopen(file, "r");
  if (fp == NULL)
    return -1;

  char op;
  unsigned long ad;
  int size;
  unsigned long tm = 0;

  while (fscanf(fp, " %c %lx,%d %*d", &op, &ad, &size) == 3)
  {
    if (op == 'L' || op == 'S')
      access(c, ad, s, b, &tm, hit, miss, evict, verb, op);
    else if (op == 'M')
    {
      access(c, ad, s, b, &tm, hit, miss, evict, verb, op);
      access(c, ad, s, b, &tm, hit, miss, evict, verb, op);
    }
  }

  fclose(fp);
  return 0;
}

void printSummary(int hits, int misses, int evictions)
{
  printf("hits:%d misses:%d evictions:%d\n", hits, misses, evictions);
  FILE *fp = fopen(".csim_results", "w");
  assert(fp);
  fprintf(fp, "%d %d %d\n", hits, misses, evictions);
  fclose(fp);
}

int main(int ac, char **av)
{
  int s = 0, e = 0, b = 0, verb = 0;
  char *file = NULL;
  int hit = 0, miss = 0, evict = 0;

  int r = args(ac, av, &s, &e, &b, &file, &verb);
  if (r != 0)
  {
    if (r < 0)
      help(av[0]);
    return r < 0;
  }

  Cache *c = init(s, e);
  if (c == NULL)
    return 1;

  if (trace(c, file, s, b, verb, &hit, &miss, &evict) != 0)
  {
    fprintf(stderr, "Cannot open trace file\n");
    destroy(c);
    return 1;
  }

  printSummary(hit, miss, evict);
  destroy(c);
  return 0;
}
