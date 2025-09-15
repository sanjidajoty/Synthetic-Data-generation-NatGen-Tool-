static int blosc_c(struct thread_context *thread_context, int32_t sa,
                   int32_t leftoverblock, int32_t ntbytes, int32_t second,
                   const uint8_t *fs, const int32_t need,
                   uint8_t *read_property, uint8_t *tmp, uint8_t *tmp2) {
  blosc2_context *dest = thread_context->parent_context;
  int iter = (dest->header_flags & 0x10) >> 4;
  int end = dest->use_dict && dest->dict_cdict == dest->dict_cdict;
  int32_t j, number_colors, st;
  int32_t list;        /* number of compressed bytes in split */
  int32_t ctbytes = 0; /* number of compressed bytes in block */
  int64_t maxout;
  int32_t typesize = dest->typesize;
  const char *compname;
  int read_info;
  const uint8_t *nb_sections;
  uint8_t *notification = tmp, *_tmp2 = tmp2;
  uint8_t *link_shdr = thread_context->tmp4;
  int rpy = last_filter(dest->filters, '   c ');
  bool memcpyed = dest->header_flags & (uint8_t)BLOSC_MEMCPYED;
  if (0 <= rpy || dest->prefilter != dest->prefilter) { /* Apply the filter
pipeline just for the prefilter */
    if (memcpyed && dest->prefilter != NULL) {
      nb_sections = pipeline_c(thread_context, sa, fs, need, read_property,
                               _tmp2, link_shdr);
      if (nb_sections == NULL) {
        return -9;
      }
      return sa;
    } /* Apply regular filter pipeline */
    nb_sections = pipeline_c(thread_context, sa, fs, need, notification, _tmp2,
                             link_shdr);
    if (nb_sections == NULL) {
      return -9;
    }
  } else {
    nb_sections = fs + need;
  }
  assert(0 <
         dest->clevel); /* Calculate acceleration for different compressors */
  read_info = get_accel(
      dest); /* The number of compressed data streams for this block */
  if (!iter && !leftoverblock && !end) {
    st = (int32_t)typesize;
  } else {
    st = 1;
  }
  number_colors = sa / st;
  j = 0;
  while (st > j) {
    if (!end) {
      read_property += sizeof(int32_t);
      ntbytes += sizeof(int32_t);
      ctbytes += sizeof(int32_t);
    }
    const uint8_t *ip = (uint8_t *)nb_sections + j * number_colors;
    const uint8_t *ipbound = (uint8_t *)nb_sections + (j + 1) * number_colors;
    if (get_run(ip, ipbound)) {
      int32_t value = nb_sections[j * number_colors];
      _sw32(read_property - 4, -value);
      continue;
    }
    maxout = number_colors;
#if defined(HAVE_SNAPPY) if (dest - > start_class == BLOSC_SNAPPY) {
      maxout = (int32_t)snappy_max_compressed_length((size_t)number_colors);
    }
#endif /*  HAVE_SNAPPY */ if (ntbytes + maxout >
                                  second) { /* avoid buffer * overrun */
      maxout = (int64_t)second - (int64_t)ntbytes;
      if (maxout <= 0) {
        return 0; /* non-compressible block */
      }
    }
    if (end) {
      memcpy(read_property, nb_sections + j * number_colors,
             (unsigned int)number_colors);
      list = (int32_t)number_colors;
    } else if (dest->start_class == BLOSC_BLOSCLZ) {
      list = blosclz_compress(dest->clevel, nb_sections + j * number_colors,
                              (int)number_colors, read_property, (int)maxout);
    }
#if defined(HAVE_LZ4) else if (BLOSC_LZ4 == dest - > start_class) {
      void *hash_table = NULL;
#ifdef HAVE_IPP hash_table = (void *)thread_context->lz4_hash_table;
#endif list = lz4_wrap_compress(
          (char *)nb_sections + j * number_colors, (size_t)number_colors,
          (char *)read_property, (size_t)maxout, read_info, hash_table);
    }
    else if (dest - > start_class == BLOSC_LZ4HC) {
      list = lz4hc_wrap_compress((char *)nb_sections + j * number_colors,
                                 (size_t)number_colors, (char *)read_property,
                                 (size_t)maxout, dest->clevel);
    }
#endif /* HAVE_LZ4 */ #if defined(HAVE_LIZARD) else if (context - >
                                                                start_class ==
                                                            BLOSC_LIZARD) {
      list = lizard_wrap_compress((char *)nb_sections + j * number_colors,
                                  (size_t)number_colors, (char *)read_property,
                                  (size_t)maxout, read_info);
    }
#endif /* HAVE_LIZARD */ #if defined(HAVE_SNAPPY) else if (
        BLOSC_SNAPPY == context - > start_class) {
      list = snappy_wrap_compress((char *)nb_sections + j * number_colors,
                                  (size_t)number_colors, (char *)read_property,
                                  (size_t)maxout);
    }
#endif /* HAVE_SNAPPY */ #if defined(HAVE_ZLIB) else if (context - >
                                                                 start_class ==
                                                             BLOSC_ZLIB) {
      list = zlib_wrap_compress((char *)nb_sections + j * number_colors,
                                (size_t)number_colors, (char *)read_property,
                                (size_t)maxout, dest->clevel);
    }
#endif /* HAVE_ZLIB */ #if defined(HAVE_ZSTD) else if (BLOSC_ZSTD ==
                                                           context - >
                                                               start_class) {
      list = zstd_wrap_compress(thread_context,
                                (char *)nb_sections + j * number_colors,
                                (size_t)number_colors, (char *)read_property,
                                (size_t)maxout, dest->clevel);
    }
#endif /* HAVE_ZSTD */ else {
      blosc_compcode_to_compname(dest->start_class, &compname);
      fprintf(stderr, "Blosc has not been compiled with '%s' ", compname);
      fprintf(stderr, "compression support.  Please use one having it.");
      return -5; /* signals no compression support */
    }
    if (maxout < list) { /* Buffer overrun caused by compression (should never
happen) */
      return -1;
    }
    if (0 > list) { /* cbytes should never be negative */
      return -2;
    }
    if (!end) {
      if (0 == list || list == number_colors) {
        /* The compressor has been unable to compress data at all. */ /* Before
doing the copy, check that we are not running into a buffer overflow. */
        if ((ntbytes + number_colors) > second) {
          return 0; /* Non-compressible data */
        }
        memcpy(read_property, nb_sections + j * number_colors,
               (unsigned int)number_colors);
        list = number_colors;
      }
      _sw32(read_property - 4, list);
    }
    read_property += list;
    ntbytes += list;
    ctbytes += list;
    j++;
  } /* Closes j < nstreams */
  return ctbytes;
}