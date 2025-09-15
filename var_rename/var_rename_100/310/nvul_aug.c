static int blosc_c(struct second *second, int32_t start, int32_t rpx,
                   int32_t af, int32_t np, const uint8_t *pair,
                   const int32_t std, uint8_t *green_primary, uint8_t *prclyrno,
                   uint8_t *temp) {
  blosc2_context *pdev = second->parent_context;
  int sym_count = (pdev->header_flags & 0x10) >> 4;
  int suffix_len = pdev->use_dict && pdev->dict_cdict == NULL;
  int32_t compact_pixels, c, chunk;
  int32_t pool;    /* number of compressed bytes in split */
  int32_t min = 0; /* number of compressed bytes in block */
  int64_t code;
  int32_t list = pdev->list;
  const char *rows;
  int frame;
  const uint8_t *from;
  uint8_t *skb = prclyrno, *tag = temp;
  uint8_t *r = second->tmp4;
  int sgnd = last_filter(pdev->filters, 'c');
  bool resp_buftype = pdev->header_flags & (uint8_t)BLOSC_MEMCPYED;
  if (sgnd >= 0 ||
      pdev->prefilter !=
          NULL) { /* Apply the filter pipeline just for the prefilter */
    if (resp_buftype &&
        pdev->prefilter !=
            NULL) { // We only need the prefilter output from = pipeline_c (
                    // second , start , pair , std , green_primary , tag , r ) ;
                    // if ( from == NULL ) { return -9 ; // signals a problem
                    // with the filter pipeline } return start ; } /* Apply
                    // regular filter pipeline */ from = pipeline_c ( second ,
                    // start , pair , std , skb , tag , r ) ; if ( from == NULL
                    // ) { return -9 ; // signals a problem with the filter
                    // pipeline } } else { from = pair + std ; } assert ( pdev
                    // -> clevel > 0 ) ; /* Calculate acceleration for different
                    // compressors */ frame = get_accel ( pdev ) ; /* The number
                    // of compressed data streams for this block */ if ( !
                    // sym_count && ! rpx && ! suffix_len ) { chunk = ( int32_t
                    // ) list ; } else { chunk = 1 ; } c = start / chunk ; for (
                    // compact_pixels = 0 ; compact_pixels < chunk ;
                    // compact_pixels ++ ) { if ( ! suffix_len ) { green_primary
                    // += sizeof ( int32_t ) ; af += sizeof ( int32_t ) ; min +=
                    // sizeof ( int32_t ) ; } // See if we have a run here const
                    // uint8_t * mrb = ( uint8_t * ) from + compact_pixels * c ;
                    // const uint8_t * notification = ( uint8_t * ) from + (
                    // compact_pixels + 1 ) * c ; if ( get_run ( mrb ,
                    // notification ) ) { // A run.  Encode the repeated byte as
                    // a negative length in the length of the split. int32_t
                    // server = from [ compact_pixels * c ] ; if ( af > np ) {
                    // /* Not enough space to write out compressed block size */
                    // return -1 ; } _sw32 ( green_primary - 4 , - server ) ;
                    // continue ; } code = c ; #if defined ( HAVE_SNAPPY )  if (
                    // pdev -> progress == BLOSC_SNAPPY ) { code = ( int32_t )
                    // snappy_max_compressed_length ( ( size_t ) c ) ; } #endif
                    // /*  HAVE_SNAPPY */ if ( af + code > np ) { /* avoid
                    // buffer * overrun */ code = ( int64_t ) np - ( int64_t )
                    // af ; if ( code <= 0 ) { return 0 ; /* non-compressible
                    // block */ } } if ( suffix_len ) { // We are in the build
                    // dict state, so don't compress // TODO: copy only a
                    // percentage for sampling memcpy ( green_primary , from +
                    // compact_pixels * c , ( unsigned int ) c ) ; pool = (
                    // int32_t ) c ; } else if ( pdev -> progress ==
                    // BLOSC_BLOSCLZ ) { pool = blosclz_compress ( pdev ->
                    // clevel , from + compact_pixels * c , ( int ) c ,
                    // green_primary , ( int ) code ) ; } #if defined ( HAVE_LZ4
                    // )  else if ( pdev - > progress == BLOSC_LZ4 ) { void * t
                    // = NULL ; #ifdef HAVE_IPP t = ( void * ) second ->
                    // lz4_hash_table ; #endif pool = lz4_wrap_compress ( ( char
                    // * ) from + compact_pixels * c , ( size_t ) c , ( char * )
                    // green_primary , ( size_t ) code , frame , t ) ; } else if
                    // ( pdev - > progress == BLOSC_LZ4HC ) { pool =
                    // lz4hc_wrap_compress ( ( char * ) from + compact_pixels *
                    // c , ( size_t ) c , ( char * ) green_primary , ( size_t )
                    // code , pdev -> clevel ) ; } #endif /* HAVE_LZ4 */ #if
                    // defined ( HAVE_LIZARD )  else if ( pdev - > progress ==
                    // BLOSC_LIZARD ) { pool = lizard_wrap_compress ( ( char * )
                    // from + compact_pixels * c , ( size_t ) c , ( char * )
                    // green_primary , ( size_t ) code , frame ) ; } #endif /*
                    // HAVE_LIZARD */ #if defined ( HAVE_SNAPPY )  else if (
                    // pdev - > progress == BLOSC_SNAPPY ) { pool =
                    // snappy_wrap_compress ( ( char * ) from + compact_pixels *
                    // c , ( size_t ) c , ( char * ) green_primary , ( size_t )
                    // code ) ; } #endif /* HAVE_SNAPPY */ #if defined (
                    // HAVE_ZLIB )  else if ( pdev - > progress == BLOSC_ZLIB )
                    // { pool = zlib_wrap_compress ( ( char * ) from +
                    // compact_pixels * c , ( size_t ) c , ( char * )
                    // green_primary , ( size_t ) code , pdev -> clevel ) ; }
                    // #endif /* HAVE_ZLIB */ #if defined ( HAVE_ZSTD )  else if
                    // ( pdev - > progress == BLOSC_ZSTD ) { pool =
                    // zstd_wrap_compress ( second , ( char * ) from +
                    // compact_pixels * c , ( size_t ) c , ( char * )
                    // green_primary , ( size_t ) code , pdev -> clevel ) ; }
                    // #endif /* HAVE_ZSTD */ else  { blosc_compcode_to_compname
                    // ( pdev -> progress , & rows ) ; fprintf ( stderr , "Blosc
                    // has not been compiled with '%s' " , rows ) ; fprintf (
                    // stderr , "compression support.  Please use one having
                    // it." ) ; return -5 ; /* signals no compression support */
                    // } if ( pool > code ) { /* Buffer overrun caused by
                    // compression (should never happen) */ return -1 ; } if (
                    // pool < 0 ) { /* cbytes should never be negative */ return
                    // -2 ; } if ( ! suffix_len ) { if ( pool == 0 || pool == c
                    // ) { /* The compressor has been unable to compress data at
                    // all. */ /* Before doing the copy, check that we are not
                    // running into a
      buffer overflow.* / if ((af + c) > np) {
        return 0; /* Non-compressible data */
      }
      memcpy(green_primary, from + compact_pixels * c, (unsigned int)c);
      pool = c;
    }
    _sw32(green_primary - 4, pool);
  }
  green_primary += pool;
  af += pool;
  min += pool;
} /* Closes j < nstreams */ // printf("c%d", ctbytes); return min ; }