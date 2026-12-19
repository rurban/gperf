/*      $NetBSD: nbperf-bdz.c,v 1.10 2021/01/07 16:03:08 joerg Exp $    */
/*-
 * Copyright (c) 2009, 2012 The NetBSD Foundation, Inc.
 * Copyright (C) 2022 Free Software Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Joerg Sonnenberger.
 *
 * Converted to C++ for GNU gperf.  After
 * the BDZ paper "Simple and Space-Efficient Minimal Perfect Hash Functions"
 * by Botelho, Pagh and Ziviani, proceeedings of WADS 2007.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE
 * COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <config.h>

#include <inttypes.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "options.h"

/*
 * The algorithm is based on random, acyclic 3-graphs.
 *
 * Each edge in the represents a key.  The vertices are the reminder of
 * the hash function mod n.  n = cm with c > 1.23.  This ensures that
 * an acyclic graph can be found with a very high probality.
 *
 * An acyclic graph has an edge order, where at least one vertex of
 * each edge hasn't been seen before.   It is declares the first unvisited
 * vertex as authoritive for the edge and assigns a 2bit value to unvisited
 * vertices, so that the sum of all vertices of the edge modulo 4 is
 * the index of the authoritive vertex.
 */

#define GRAPH_SIZE 3
#include "graph.h"
#include "search.h"

class BdzState
{
public:
  Graph3 graph;
  uint8_t *g;
  uint32_t *visited;
  uint32_t *holes64k;
  uint16_t *holes32;
  /* Allocated here, owned by the Search after compute_bdz.  */
  uint32_t *result_map;

  BdzState (uint32_t v, uint32_t e)
    : graph (v, e), g (new uint8_t[v]()), visited (new uint32_t[v]()),
      holes64k (new uint32_t[(v + 65535) / 65536]()),
      holes32 (new uint16_t[(v + 31) / 32]()), result_map (new uint32_t[e]())
  {
  }
  ~BdzState ()
  {
    delete[] g;
    delete[] visited;
    delete[] holes64k;
    delete[] holes32;
    delete[] result_map;
  }
  void assign_nodes ();
  void print_hash (Search *search);

private:
  void print_bits (Search *search, const char *name, unsigned int bit);

  /* Not copyable.  */
  BdzState (const BdzState&);
  BdzState& operator= (const BdzState&);
};

void
BdzState::assign_nodes ()
{
  size_t i, j;
  uint32_t t, r, holes;

  for (i = 0; i < graph.v; ++i)
    g[i] = 3;

  for (i = 0; i < graph.e; ++i)
    {
      j = graph.output_ordered[i];
      const Edge3 *e = &graph.edges[j];
      if (!visited[e->vertices[0]])
        {
          r = 0;
          t = e->vertices[0];
        }
      else if (!visited[e->vertices[1]])
        {
          r = 1;
          t = e->vertices[1];
        }
      else
        {
          if (visited[e->vertices[2]])
            abort ();
          r = 2;
          t = e->vertices[2];
        }

      visited[t] = 2 + j;
      if (visited[e->vertices[0]] == 0)
        visited[e->vertices[0]] = 1;
      if (visited[e->vertices[1]] == 0)
        visited[e->vertices[1]] = 1;
      if (visited[e->vertices[2]] == 0)
        visited[e->vertices[2]] = 1;

      g[t] = (9 + r - g[e->vertices[0]]
                     - g[e->vertices[1]] - g[e->vertices[2]])
                    % 3;
    }

  /* The hash value of a key is the rank of its authoritative vertex among
     the vertices that are not holes (g[] == 3).  */
  holes = 0;
  for (i = 0; i < graph.v; ++i)
    {
      if (i % 65536 == 0)
        holes64k[i >> 16] = holes;

      if (i % 32 == 0)
        holes32[i >> 5] = holes - holes64k[i >> 16];

      if (visited[i] > 1)
        {
          j = visited[i] - 2;
          result_map[j] = i - holes;
        }

      if (g[i] == 3)
        ++holes;
    }
}

/* Prints bit BIT of each g[] as table NAME of 32-bit words.  */
void
BdzState::print_bits (Search *search, const char *name, unsigned int bit)
{
  uint32_t word = 0;
  size_t i;
  size_t nwords = (graph.v + 31) / 32;

  search->add_hash_body ("  static const uint32_t %s[%zu] = {\n",
                         name, nwords);
  for (i = 0; i < graph.v; ++i)
    {
      word |= (uint32_t) ((g[i] >> bit) & 1) << (i & 31);
      if (i % 32 == 31 || i == graph.v - 1)
        {
          size_t w = i / 32;
          search->add_hash_body ("%s0x%08" PRIx32 ",%s",
                                 (w % 4 == 0 ? "      " : " "), word,
                                 (w % 4 == 3 ? "\n" : ""));
          word = 0;
        }
    }
  search->add_hash_body ("%s  };\n", (nwords % 4 ? "\n" : ""));
}

void
BdzState::print_hash (Search *search)
{
  size_t i;

  print_bits (search, "g1", 0);
  print_bits (search, "g2", 1);

  search->add_hash_body ("  static const uint32_t holes64k[%" PRIu32 "] = {\n",
                         (graph.v + 65535) / 65536);
  for (i = 0; i < graph.v; i += 65536)
    search->add_hash_body ("%s0x%08" PRIx32 ",%s",
                           (i / 65536 % 4 == 0 ? "      " : " "),
                           holes64k[i >> 16],
                           (i / 65536 % 4 == 3 ? "\n" : ""));
  search->add_hash_body ("%s  };\n", (i / 65536 % 4 ? "\n" : ""));

  search->add_hash_body ("  static const uint16_t holes32[%" PRIu32 "] = {\n",
                         (graph.v + 31) / 32);
  for (i = 0; i < graph.v; i += 32)
    search->add_hash_body ("%s0x%04" PRIx32 ",%s",
                           (i / 32 % 8 == 0 ? "      " : " "),
                           (uint32_t) holes32[i >> 5],
                           (i / 32 % 8 == 7 ? "\n" : ""));
  search->add_hash_body ("%s  };\n", (i / 32 % 8 ? "\n" : ""));

  search->add_hash_body ("  uint32_t idx, idx2, m;\n");
  graph.print_hash_values (search);

  search->add_hash_body ("  idx = 9 + ((g1[h[0] >> 5] >> (h[0] & 31)) & 1)\n"
                         "          + ((g1[h[1] >> 5] >> (h[1] & 31)) & 1)\n"
                         "          + ((g1[h[2] >> 5] >> (h[2] & 31)) & 1)\n"
                         "          - ((g2[h[0] >> 5] >> (h[0] & 31)) & 1)\n"
                         "          - ((g2[h[1] >> 5] >> (h[1] & 31)) & 1)\n"
                         "          - ((g2[h[2] >> 5] >> (h[2] & 31)) & 1);\n");
  search->add_hash_body ("  idx = h[idx %% 3];\n");
  search->add_hash_body (
      "  idx2 = idx - holes32[idx >> 5] - holes64k[idx >> 16];\n"
      "  /* Subtract the holes before idx in its 32-bit word.  */\n"
      "  m = g1[idx >> 5] & g2[idx >> 5]\n"
      "      & ((UINT32_C(1) << (idx & 31)) - 1);\n"
      "  for (; m; m &= m - 1)\n"
      "    idx2--;\n"
      "  return idx2;\n");
}

int
Search::compute_bdz ()
{
  uint32_t v, e;
  float size_mult = option.get_size_multiple ();

  /* The default, also for the %bdz declaration.  */
  if (size_mult <= 1.0f)
    size_mult = 1.24f;

  if (size_mult < 1.24f)
    {
      fprintf (stderr, "The argument for option -s must be at least 1.24\n");
      exit (1);
    }

  seed_hash ();
  e = _total_keys;
  /* More than size_mult * e vertices.  */
  v = (uint32_t) (size_mult * e) + 1;
  if (v < 10)
    v = 10;
  /* Hash fudging needs the 2 low bits of v set, see Graph3::modulus.  */
  if (option[FUDGING])
    v = ((v + 3) & ~(uint32_t) 3) | 3;

  BdzState bdz (v, e);
  if (bdz.graph.hash (this))
    return -1;
  if (bdz.graph.output_order ())
    return -1;
  bdz.assign_nodes ();
  bdz.print_hash (this);
  /* The keyword table must be ordered by the hash values.  */
  delete[] _bdz_ordering;
  _bdz_ordering = bdz.result_map;
  bdz.result_map = NULL;
  return 0;
}
