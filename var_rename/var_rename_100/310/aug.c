static int blosc_c(struct threshold_view *threshold_view, int32_t start_class,
                   int32_t total_len, int32_t sc, int32_t pid,
                   const uint8_t *subtype, const int32_t logging, uint8_t *op,
                   uint8_t *src_size, uint8_t *y) {
  blosc2_context *endp = threshold_view->parent_context;
  int height = (endp->header_flags & 0x10) >> 4;
  int endian = endp->use_dict && endp->dict_cdict == NULL;
  int32_t data, duration, uint32_t;
  int32_t filename;    /* number of compressed bytes in split */
  int32_t profile = 0; /* number of compressed bytes in block */
  int64_t sp;
  int32_t count = endp->count;
  const char *start;
  int scale;
  const uint8_t *rowbytes;
  uint8_t *image2 = src_size, *compno = y;
  uint8_t *trx0 = threshold_view->tmp4;
  int dest = last_filter(endp->filters, 'c');
  bool errno = endp->header_flags & (uint8_t)BLOSC_MEMCPYED;
  if (dest >= 0 ||
      endp->prefilter !=
          NULL) { /* Apply the filter pipeline just for the prefilter */
    if (errno &&
        endp->prefilter !=
            NULL) { // We only need the prefilter output rowbytes = pipeline_c (
                    // threshold_view , start_class , subtype , logging , op ,
                    // compno , trx0 ) ; if ( rowbytes == NULL ) { return -9 ;
                    // // signals a problem with the filter pipeline } return
                    // start_class ; } /* Apply regular filter pipeline */
                    // rowbytes = pipeline_c ( threshold_view , start_class ,
                    // subtype , logging , image2 , compno , trx0 ) ; if (
                    // rowbytes == NULL ) { return -9 ; // signals a problem
                    // with the filter pipeline } } else { rowbytes = subtype +
                    // logging ; } assert ( endp -> clevel > 0 ) ; /* Calculate
                    // acceleration for different compressors */ scale =
                    // get_accel ( endp ) ; /* The number of compressed data
                    // streams for this block */ if ( ! height && ! total_len &&
                    // ! endian ) { uint32_t = ( int32_t ) count ; } else {
                    // uint32_t = 1 ; } duration = start_class / uint32_t ; for
                    // ( data = 0 ; data < uint32_t ; data ++ ) { if ( ! endian
                    // ) { op += sizeof ( int32_t ) ; sc += sizeof ( int32_t ) ;
                    // profile += sizeof ( int32_t ) ; } // See if we have a run
                    // here const uint8_t * white_point = ( uint8_t * ) rowbytes
                    // + data * duration ; const uint8_t * self = ( uint8_t * )
                    // rowbytes + ( data + 1 ) * duration ; if ( get_run (
                    // white_point , self ) ) { // A run.  Encode the repeated
                    // byte as a negative length in the length of the split.
                    // int32_t user_data = rowbytes [ data * duration ] ; _sw32
                    // ( op - 4 , - user_data ) ; continue ; } sp = duration ;
                    // #if defined ( HAVE_SNAPPY )  if ( endp -> page ==
                    // BLOSC_SNAPPY ) { sp = ( int32_t )
                    // snappy_max_compressed_length ( ( size_t ) duration ) ; }
                    // #endif /*  HAVE_SNAPPY */ if ( sc + sp > pid ) { /* avoid
                    // buffer * overrun */ sp = ( int64_t ) pid - ( int64_t ) sc
                    // ; if ( sp <= 0 ) { return 0 ; /* non-compressible block
                    // */ } } if ( endian ) { // We are in the build dict state,
                    // so don't compress // TODO: copy only a percentage for
                    // sampling memcpy ( op , rowbytes + data * duration , (
                    // unsigned int ) duration ) ; filename = ( int32_t )
                    // duration ; } else if ( endp -> page == BLOSC_BLOSCLZ ) {
                    // filename = blosclz_compress ( endp -> clevel , rowbytes +
                    // data * duration , ( int ) duration , op , ( int ) sp ) ;
                    // } #if defined ( HAVE_LZ4 )  else if ( endp - > page ==
                    // BLOSC_LZ4 ) { void * np = NULL ; #ifdef HAVE_IPP np = (
                    // void * ) threshold_view -> lz4_hash_table ; #endif
                    // filename = lz4_wrap_compress ( ( char * ) rowbytes + data
                    // * duration , ( size_t ) duration , ( char * ) op , (
                    // size_t ) sp , scale , np ) ; } else if ( endp - > page ==
                    // BLOSC_LZ4HC ) { filename = lz4hc_wrap_compress ( ( char *
                    // ) rowbytes + data * duration , ( size_t ) duration , (
                    // char * ) op , ( size_t ) sp , endp -> clevel ) ; } #endif
                    // /* HAVE_LZ4 */ #if defined ( HAVE_LIZARD )  else if (
                    // endp - > page == BLOSC_LIZARD ) { filename =
                    // lizard_wrap_compress ( ( char * ) rowbytes + data *
                    // duration , ( size_t ) duration , ( char * ) op , ( size_t
                    // ) sp , scale ) ; } #endif /* HAVE_LIZARD */ #if defined (
                    // HAVE_SNAPPY )  else if ( endp - > page == BLOSC_SNAPPY )
                    // { filename = snappy_wrap_compress ( ( char * ) rowbytes +
                    // data * duration , ( size_t ) duration , ( char * ) op , (
                    // size_t ) sp ) ; } #endif /* HAVE_SNAPPY */ #if defined (
                    // HAVE_ZLIB )  else if ( endp - > page == BLOSC_ZLIB ) {
                    // filename = zlib_wrap_compress ( ( char * ) rowbytes +
                    // data * duration , ( size_t ) duration , ( char * ) op , (
                    // size_t ) sp , endp -> clevel ) ; } #endif /* HAVE_ZLIB */
                    // #if defined ( HAVE_ZSTD )  else if ( endp - > page ==
                    // BLOSC_ZSTD ) { filename = zstd_wrap_compress (
                    // threshold_view , ( char * ) rowbytes + data * duration ,
                    // ( size_t ) duration , ( char * ) op , ( size_t ) sp ,
                    // endp -> clevel ) ; } #endif /* HAVE_ZSTD */ else  {
                    // blosc_compcode_to_compname ( endp -> page , & start ) ;
                    // fprintf ( stderr , "Blosc has not been compiled with '%s'
                    // " , start ) ; fprintf ( stderr , "compression support.
                    // Please use one having it." ) ; return -5 ; /* signals no
                    // compression support */ } if ( filename > sp ) { /* Buffer
                    // overrun caused by compression (should never happen) */
                    // return -1 ; } if ( filename < 0 ) { /* cbytes should
                    // never be negative */ return -2 ; } if ( ! endian ) { if (
                    // filename == 0 || filename == duration ) { /* The
                    // compressor has been unable to compress data at all. */ /*
                    // Before doing the copy, check that we are not running into
                    // a
      buffer overflow.* / if ((sc + duration) > pid) {
        return 0; /* Non-compressible data */
      }
      memcpy(op, rowbytes + data * duration, (unsigned int)duration);
      filename = duration;
    }
    _sw32(op - 4, filename);
  }
  op += filename;
  sc += filename;
  profile += filename;
} /* Closes j < nstreams */ // printf("c%d", ctbytes); return profile ; }