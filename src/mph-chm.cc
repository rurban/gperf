/*      $NetBSD: nbperf-chm.c,v 1.4 2021/01/07 16:03:08 joerg Exp $     */
/*-
 * Copyright (c) 2009 The NetBSD Foundation, Inc.
 * Copyright (C) 2022 Free Software Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Joerg Sonnenberger.
 *
 * Converted to C++ for GNU gperf, with hash functions after the
 * PostgreSQL PerfectHash.pm perl module.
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
#include "search.h"
#include "graph.h"

/*
 * A full description of the algorithm can be found in:
 * "An optimal algorithm for generating minimal perfect hash functions"
 * by Czech, Havas and Majewski in Information Processing Letters,
 * 43(5):256-264, October 1992.
 */

/*
 * The algorithm is based on random, acyclic graphs.
 *
 * Each edge in the represents a key.  The vertices are the reminder of
 * the hash function mod n.  n = cm with c > 2, otherwise the probability
 * of finding an acyclic graph is very low (for 2-graphs).  The constant
 * for 3-graphs is 1.24.
 *
 * At runtime, we'll compute two simple hash functions of the input key,
 * and use them to index into a mapping table.  The hash functions are just
 * multiply-and-add in uint32 arithmetic, with different multipliers and
 * initial seeds.  All the complexity in this module is concerned with
 * selecting hash parameters that will work and building the mapping table.
 *
 * After the hashing phase, the graph is checked for cycles.
 * A cycle-free graph is either empty or has a vertex of degree 1.
 * Removing the edge for this vertex doesn't change this property,
 * so applying this recursively reduces the size of the graph.
 * If the graph is empty at the end of the process, it was acyclic.
 *
 * The assignment step now sets g[i] := 0 and processes the edges
 * in reverse order of removal.  That ensures that at least one vertex
 * is always unvisited and can be assigned.
 *
 * We'll compute two simple hash functions of the input key,
 * and use them to index into a mapping table.  The hash functions are just
 * multiply-and-add in uint32 arithmetic, with different multipliers and
 * initial seeds.  All the complexity in this module is concerned with
 * selecting hash parameters that will work and building the mapping table.
 */

class SIZED (State)
{
 public:
  SIZED (Graph) graph;
  uint32_t *g;
  uint8_t *visited;

  SIZED (State) (uint32_t v, uint32_t e)
    : graph (v, e), g (new uint32_t[v]()), visited (new uint8_t[v]())
  {
  }
  ~SIZED (State) ()
  {
    delete[] g;
    delete[] visited;
  }
  void assign_nodes ();
  void print_hash (Search *search);
};

/* Assigns g[] such that the sum of the g[] of the vertices of each edge,
   modulo the number of edges, is the index of the edge, i.e. of the key.  */
void
SIZED (State)::assign_nodes ()
{
  uint32_t i, e_idx, v0, v1, g_idx;
#if GRAPH_SIZE == 3
  uint32_t v2;
#endif

  for (i = 0; i < graph.e; ++i)
    {
      e_idx = graph.output_ordered[i];
      const SIZED (Edge) *e = &graph.edges[e_idx];
      if (!visited[e->vertices[0]])
        {
          v0 = e->vertices[0];
          v1 = e->vertices[1];
#if GRAPH_SIZE == 3
          v2 = e->vertices[2];
#endif
        }
#if GRAPH_SIZE == 3
      else if (!visited[e->vertices[1]])
        {
          v0 = e->vertices[1];
          v1 = e->vertices[0];
          v2 = e->vertices[2];
        }
      else
        {
          v0 = e->vertices[2];
          v1 = e->vertices[0];
          v2 = e->vertices[1];
        }
      g_idx = e_idx - g[v1] - g[v2];
#else
      else
        {
          v0 = e->vertices[1];
          v1 = e->vertices[0];
        }
      g_idx = e_idx - g[v1];
#endif
      /* Reduce modulo graph.e in uint32_t arithmetic: each subtracted g[]
         is < graph.e.  */
      if (g_idx >= graph.e)
        {
          g_idx += graph.e;
          if (g_idx >= graph.e)
            g_idx += graph.e;
        }
      g[v0] = g_idx;
      visited[v0] = 1;
      visited[v1] = 1;
#if GRAPH_SIZE == 3
      visited[v2] = 1;
#endif
    }
}

void
SIZED (State)::print_hash (Search *search)
{
  uint32_t i, per_line;
  const char *g_type;
  int g_width;

  /* The g[] values are < graph.e.  */
  if (graph.e > 65536)
    {
      g_type = "uint32_t";
      g_width = 8;
      per_line = 4;
    }
  else if (graph.e > 256)
    {
      g_type = "uint16_t";
      g_width = 4;
      per_line = 8;
    }
  else
    {
      g_type = "uint8_t";
      g_width = 2;
      per_line = 10;
    }
  search->add_hash_body ("  static const %s g[%" PRIu32 "] = {\n",
                         g_type, graph.v);
  for (i = 0; i < graph.v; ++i)
    search->add_hash_body ("%s0x%0*" PRIx32 ",%s",
                           (i % per_line == 0 ? "      " : " "),
                           g_width, g[i],
                           (i % per_line == per_line - 1 ? "\n" : ""));
  if (i % per_line != 0)
    search->add_hash_body ("\n  };\n");
  else
    search->add_hash_body ("  };\n");
  graph.print_hash_values (search);
#if GRAPH_SIZE == 3
  search->add_hash_body ("  return (g[h[0]] + g[h[1]] + g[h[2]]) %% "
                         "%" PRIu32 ";\n",
                         graph.e);
#else
  search->add_hash_body ("  return (g[h[0]] + g[h[1]]) %% %" PRIu32 ";\n",
                         graph.e);
#endif
}

int
#if GRAPH_SIZE == 3
Search::compute_chm3 ()
#else
Search::compute_chm ()
#endif
{
  uint32_t v, e;
  float size_mult = option.get_size_multiple ();

  /* The default, also for the %chm and %chm3 declarations.  */
  if (size_mult <= 1.0f)
    size_mult = GRAPH_SIZE == 3 ? 1.24f : 2.0f;

#if GRAPH_SIZE == 3
  if (size_mult < 1.24f)
    {
      fprintf (stderr, "The argument for option -s must be at least 1.24\n");
      exit (1);
    }
#else
  if (size_mult < 2)
    {
      fprintf (stderr, "The argument for option -s must be at least 2\n");
      exit (1);
    }
#endif

  seed_hash ();
  e = _total_keys;
  /* More than size_mult * e vertices.  */
  v = (uint32_t) (size_mult * e) + 1;
#if GRAPH_SIZE == 3
  if (v < 10)
    v = 10;
  /* Hash fudging needs the 2 low bits of v set, see Graph3::modulus.  */
  if (option[FUDGING])
    v = ((v + 3) & ~(uint32_t) 3) | 3;
#else
  /* Hash fudging needs the low bit of v set, see Graph2::modulus.  */
  if (option[FUDGING])
    v = ((v + 1) & ~(uint32_t) 1) | 1;
#endif

  SIZED (State) state (v, e);
  if (state.graph.hash (this))
    return -1;
  if (state.graph.output_order ())
    return -1;
  state.assign_nodes ();
  state.print_hash (this);
  return 0;
}
