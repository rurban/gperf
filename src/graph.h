/*      $NetBSD: graph2.h,v 1.2 2021/01/07 16:03:08 joerg Exp $ */
/*-
 * Copyright (c) 2009 The NetBSD Foundation, Inc.
 * Copyright (C) 2022 Free Software Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Joerg Sonnenberger.
 *
 * NetBSD's nbperf is strongly based on the LGPL cmph library.  Converted
 * to C++ for GNU gperf, with hash functions after the PostgreSQL
 * PerfectHash.pm perl module.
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

/*
 * Implementation of common 2/3-graph routines:
 * - build a 2/3-graph with hash-pairs as edges.
 * - check a 2/3-graph for acyclicness and compute an output order.
 *
 * For each vertex in the 2/3-graph, the incidence lists need to kept.
 * Avoid storing the full list by just XORing the indices of the still
 * incident edges and the number of such edges as that's all the peeling
 * computation needs. This is inspired by:
 *   Cache-Oblivious Peeling of Random Hypergraphs by Djamal Belazzougui,
 *   Paolo Boldi, Giuseppe Ottaviano, Rossano Venturini, and Sebastiano
 *   Vigna. https://arxiv.org/abs/1312.0526
 *
 * Unlike in the paper, we don't care about external storage and have
 * the edge list at hand all the time. As such, no ordering is necessary
 * and the vertices of the edge don't have to be copied.
 *
 * The core observation of the paper above is that for a degree of one,
 * the incident edge can be obtained directly.
 */

#ifndef GRAPH_SIZE
#  define GRAPH_SIZE 2
#endif
#include <cstdint>
#include "search.h"
#include "options.h"

#define SIZED__(n, i) n##i
#define SIZED_(n, i) SIZED__ (n, i)
#define SIZED(n) SIZED_ (n, GRAPH_SIZE)

class Vertex
{
 public:
  uint32_t degree, edges;
};

class SIZED (Edge)
{
 public:
  uint32_t vertices[GRAPH_SIZE];
};

class SIZED (Graph)
{
 public:
  /* Number of edges (keys) and vertices.  */
  uint32_t e, v;
  Vertex *verts;
  SIZED (Edge) *edges;
  Search *search;
  /* The edges in reverse order of their removal by output_order().  */
  uint32_t *output_ordered;
  int hash_fudge;
  /* The parameters of the GRAPH_SIZE hash functions, see Search::compute_hash.  */
  uint32_t mult[GRAPH_SIZE];
  uint32_t seed[GRAPH_SIZE];

  SIZED (Graph) (uint32_t _v, uint32_t _e)
    : e (_e), v (_v), verts (new Vertex[_v]()),
      edges (new SIZED (Edge)[_e]()), search (NULL),
      output_ordered (new uint32_t[_e]()), hash_fudge (0), output_index (0)
  {
  }
  ~SIZED (Graph) ()
  {
    delete[] verts;
    delete[] edges;
    delete[] output_ordered;
  }
  /* Hashes all keys to edges, with new random hash function parameters.
     Returns 0 on success, -1 if the hash functions must be retried.  */
  int hash (Search *searcher);
  /* Peels the graph.  Returns 0 if the graph is acyclic, -1 otherwise.  */
  int output_order ();
  /* Prints the C code to compute h[0..GRAPH_SIZE-1] from str and len.  */
  void print_hash_values (Search *searcher) const;
  /* The hash values are reduced modulo this number.  With hash fudging,
     the vertices are XORed with 1 (and 2 for 3-graphs) and must stay < v.  */
  uint32_t modulus () const
  {
    if (!option[FUDGING])
      return v;
    return GRAPH_SIZE == 2 ? v & ~(uint32_t) 1 : v & ~(uint32_t) 3;
  }

 private:
  uint32_t output_index;

  /* Not copyable.  */
  SIZED (Graph) (const SIZED (Graph)&);
  SIZED (Graph)& operator= (const SIZED (Graph)&);

  int check_duplicates ();
  void add_edge (uint32_t edge);
  void remove_edge (uint32_t edge);
  void remove_vertex (uint32_t vertex);
};
