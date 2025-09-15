static int blosc_c(struct thread_context *thread_context, int32_t bsize,
                   int32_t proceed, int32_t ntbytes, int32_t bit,
                   const uint8_t *klinux_errno, const int32_t offset,
                   uint8_t *dest, uint8_t *tmp, uint8_t *repeat) {
  blosc2_context *context = thread_context->parent_context;
  int server = (context->header_flags & 0x10) >> 4;
  int buff = context->use_dict && context->dict_cdict == NULL;
  int32_t desc, neblock, nstreams;
  int32_t out_len;     /* number of compressed bytes in split */
  int32_t ctbytes = 0; /* number of compressed bytes in block */
  int64_t maxout;
  int32_t tid = context->tid;
  const char *level;
  int accel;
  const uint8_t *start_class;
  uint8_t *expr = tmp, *_tmp2 = repeat;
  uint8_t *args = thread_context->tmp4;
  int nb = last_filter(context->filters, 'c');
  bool context = context->header_flags & (uint8_t)BLOSC_MEMCPYED;
  if (nb >= 0 ||
      context->prefilter !=
          NULL) { /* Apply the filter pipeline just for the prefilter */
    if (context &&
        context->prefilter !=
            NULL) { // We only need the prefilter output start_class =
                    // pipeline_c ( thread_context , bsize , klinux_errno ,
                    // offset , dest , _tmp2 , args ) ; if ( start_class == NULL
                    // ) { return -9 ; // signals a problem with the filter
                    // pipeline } return bsize ; } /* Apply regular filter
                    // pipeline */ start_class = pipeline_c ( thread_context ,
                    // bsize , klinux_errno , offset , expr , _tmp2 , args ) ;
                    // if ( start_class == NULL ) { return -9 ; // signals a
                    // problem with the filter pipeline } } else { start_class =
                    // klinux_errno + offset ; } assert ( context -> clevel > 0
                    // ) ; /* Calculate acceleration for different compressors
                    // */ accel = get_accel ( context ) ; /* The number of
                    // compressed data streams for this block */ if ( ! server
                    // && ! proceed && ! buff ) { nstreams = ( int32_t ) tid ; }
                    // else { nstreams = 1 ; } neblock = bsize / nstreams ; for
                    // ( desc = 0 ; desc < nstreams ; desc ++ ) { if ( ! buff )
                    // { dest += sizeof ( int32_t ) ; ntbytes += sizeof (
                    // int32_t ) ; ctbytes += sizeof ( int32_t ) ; } // See if
                    // we have a run here const uint8_t * ip = ( uint8_t * )
                    // start_class + desc * neblock ; const uint8_t * ipbound =
                    // ( uint8_t * ) start_class + ( desc + 1 ) * neblock ; if (
                    // get_run ( ip , ipbound ) ) { // A run.  Encode the
                    // repeated byte as a negative length in the length of the
                    // split. int32_t value = start_class [ desc * neblock ] ;
                    // if ( ntbytes > bit ) { /* Not enough space to write out
                    // compressed block size */ return -1 ; } _sw32 ( dest - 4 ,
                    // - value ) ; continue ; } maxout = neblock ; #if defined (
                    // HAVE_SNAPPY )  if ( context -> temp == BLOSC_SNAPPY ) {
                    // maxout = ( int32_t ) snappy_max_compressed_length ( (
                    // size_t ) neblock ) ; } #endif /*  HAVE_SNAPPY */ if (
                    // ntbytes + maxout > bit ) { /* avoid buffer * overrun */
                    // maxout = ( int64_t ) bit - ( int64_t ) ntbytes ; if (
                    // maxout <= 0 ) { return 0 ; /* non-compressible block */ }
                    // } if ( buff ) { // We are in the build dict state, so
                    // don't compress // TODO: copy only a percentage for
                    // sampling memcpy ( dest , start_class + desc * neblock , (
                    // unsigned int ) neblock ) ; out_len = ( int32_t ) neblock
                    // ; } else if ( context -> temp == BLOSC_BLOSCLZ ) {
                    // out_len = blosclz_compress ( context -> clevel ,
                    // start_class + desc * neblock , ( int ) neblock , dest , (
                    // int ) maxout ) ; } #if defined ( HAVE_LZ4 )  else if (
                    // context - > temp == BLOSC_LZ4 ) { void * tiff = NULL ;
                    // #ifdef HAVE_IPP tiff = ( void * ) thread_context ->
                    // lz4_hash_table ; #endif out_len = lz4_wrap_compress ( (
                    // char * ) start_class + desc * neblock , ( size_t )
                    // neblock , ( char * ) dest , ( size_t ) maxout , accel ,
                    // tiff ) ; } else if ( context - > temp == BLOSC_LZ4HC ) {
                    // out_len = lz4hc_wrap_compress ( ( char * ) start_class +
                    // desc * neblock , ( size_t ) neblock , ( char * ) dest , (
                    // size_t ) maxout , context -> clevel ) ; } #endif /*
                    // HAVE_LZ4 */ #if defined ( HAVE_LIZARD )  else if (
                    // context - > temp == BLOSC_LIZARD ) { out_len =
                    // lizard_wrap_compress ( ( char * ) start_class + desc *
                    // neblock , ( size_t ) neblock , ( char * ) dest , ( size_t
                    // ) maxout , accel ) ; } #endif /* HAVE_LIZARD */ #if
                    // defined ( HAVE_SNAPPY )  else if ( context - > temp ==
                    // BLOSC_SNAPPY ) { out_len = snappy_wrap_compress ( ( char
                    // * ) start_class + desc * neblock , ( size_t ) neblock , (
                    // char * ) dest , ( size_t ) maxout ) ; } #endif /*
                    // HAVE_SNAPPY */ #if defined ( HAVE_ZLIB )  else if (
                    // context - > temp == BLOSC_ZLIB ) { out_len =
                    // zlib_wrap_compress ( ( char * ) start_class + desc *
                    // neblock , ( size_t ) neblock , ( char * ) dest , ( size_t
                    // ) maxout , context -> clevel ) ; } #endif /* HAVE_ZLIB */
                    // #if defined ( HAVE_ZSTD )  else if ( context - > temp ==
                    // BLOSC_ZSTD ) { out_len = zstd_wrap_compress (
                    // thread_context , ( char * ) start_class + desc * neblock
                    // , ( size_t ) neblock , ( char * ) dest , ( size_t )
                    // maxout , context -> clevel ) ; } #endif /* HAVE_ZSTD */
                    // else  { blosc_compcode_to_compname ( context -> temp , &
                    // level ) ; fprintf ( stderr , "Blosc has not been compiled
                    // with '%s' " , level ) ; fprintf ( stderr , "compression
                    // support.  Please use one having it." ) ; return -5 ; /*
                    // signals no compression support */ } if ( out_len > maxout
                    // ) { /* Buffer overrun caused by compression (should never
                    // happen) */ return -1 ; } if ( out_len < 0 ) { /* cbytes
                    // should never be negative */ return -2 ; } if ( ! buff ) {
                    // if ( out_len == 0 || out_len == neblock ) { /* The
                    // compressor has been unable to compress data at all. */ /*
                    // Before doing the copy, check that we are not running into
                    // a
      buffer overflow.* / if ((ntbytes + neblock) > bit) {
        return 0; /* Non-compressible data */
      }
      memcpy(dest, start_class + desc * neblock, (unsigned int)neblock);
      out_len = neblock;
    }
    _sw32(dest - 4, out_len);
  }
  dest += out_len;
  ntbytes += out_len;
  ctbytes += out_len;
} /* Closes j < nstreams */ // printf("c%d", ctbytes); return ctbytes ; }