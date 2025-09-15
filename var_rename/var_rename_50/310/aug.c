static int blosc_c(struct channels *channels, int32_t bsize, int32_t needle,
                   int32_t ntbytes, int32_t maxbytes, const uint8_t *unknown5,
                   const int32_t offset, uint8_t *dest, uint8_t *section_name,
                   uint8_t *tmp2) {
  blosc2_context *context = channels->parent_context;
  int dont_split = (context->header_flags & 0x10) >> 4;
  int dict_training = context->use_dict && context->dict_cdict == NULL;
  int32_t j, block, run;
  int32_t cbytes;          /* number of compressed bytes in split */
  int32_t sample_size = 0; /* number of compressed bytes in block */
  int64_t group;
  int32_t typesize = context->typesize;
  const char *samples_per_pixel;
  int accel;
  const uint8_t *mr;
  uint8_t *file = section_name, *st = tmp2;
  uint8_t *pin = channels->tmp4;
  int last_filter_index = last_filter(context->filters, 'c');
  bool r = context->header_flags & (uint8_t)BLOSC_MEMCPYED;
  if (last_filter_index >= 0 ||
      context->prefilter !=
          NULL) { /* Apply the filter pipeline just for the prefilter */
    if (r &&
        context->prefilter !=
            NULL) { // We only need the prefilter output mr = pipeline_c (
                    // channels , bsize , unknown5 , offset , dest , st , pin )
                    // ; if ( mr == NULL ) { return -9 ; // signals a problem
                    // with the filter pipeline } return bsize ; } /* Apply
                    // regular filter pipeline */ mr = pipeline_c ( channels ,
                    // bsize , unknown5 , offset , file , st , pin ) ; if ( mr
                    // == NULL ) { return -9 ; // signals a problem with the
                    // filter pipeline } } else { mr = unknown5 + offset ; }
                    // assert ( context -> clevel > 0 ) ; /* Calculate
                    // acceleration for different compressors */ accel =
                    // get_accel ( context ) ; /* The number of compressed data
                    // streams for this block */ if ( ! dont_split && ! needle
                    // && ! dict_training ) { run = ( int32_t ) typesize ; }
                    // else { run = 1 ; } block = bsize / run ; for ( j = 0 ; j
                    // < run ; j ++ ) { if ( ! dict_training ) { dest += sizeof
                    // ( int32_t ) ; ntbytes += sizeof ( int32_t ) ; sample_size
                    // += sizeof ( int32_t ) ; } // See if we have a run here
                    // const uint8_t * ip = ( uint8_t * ) mr + j * block ; const
                    // uint8_t * first = ( uint8_t * ) mr + ( j + 1 ) * block ;
                    // if ( get_run ( ip , first ) ) { // A run.  Encode the
                    // repeated byte as a negative length in the length of the
                    // split. int32_t value = mr [ j * block ] ; _sw32 ( dest -
                    // 4 , - value ) ; continue ; } group = block ; #if defined
                    // ( HAVE_SNAPPY )  if ( context -> key == BLOSC_SNAPPY ) {
                    // group = ( int32_t ) snappy_max_compressed_length ( (
                    // size_t ) block ) ; } #endif /*  HAVE_SNAPPY */ if (
                    // ntbytes + group > maxbytes ) { /* avoid buffer * overrun
                    // */ group = ( int64_t ) maxbytes - ( int64_t ) ntbytes ;
                    // if ( group <= 0 ) { return 0 ; /* non-compressible block
                    // */ } } if ( dict_training ) { // We are in the build dict
                    // state, so don't compress // TODO: copy only a percentage
                    // for sampling memcpy ( dest , mr + j * block , ( unsigned
                    // int ) block ) ; cbytes = ( int32_t ) block ; } else if (
                    // context -> key == BLOSC_BLOSCLZ ) { cbytes =
                    // blosclz_compress ( context -> clevel , mr + j * block , (
                    // int ) block , dest , ( int ) group ) ; } #if defined (
                    // HAVE_LZ4 )  else if ( context - > key == BLOSC_LZ4 ) {
                    // void * text = NULL ; #ifdef HAVE_IPP text = ( void * )
                    // channels -> lz4_hash_table ; #endif cbytes =
                    // lz4_wrap_compress ( ( char * ) mr + j * block , ( size_t
                    // ) block , ( char * ) dest , ( size_t ) group , accel ,
                    // text ) ; } else if ( context - > key == BLOSC_LZ4HC ) {
                    // cbytes = lz4hc_wrap_compress ( ( char * ) mr + j * block
                    // , ( size_t ) block , ( char * ) dest , ( size_t ) group ,
                    // context -> clevel ) ; } #endif /* HAVE_LZ4 */ #if defined
                    // ( HAVE_LIZARD )  else if ( context - > key ==
                    // BLOSC_LIZARD ) { cbytes = lizard_wrap_compress ( ( char *
                    // ) mr + j * block , ( size_t ) block , ( char * ) dest , (
                    // size_t ) group , accel ) ; } #endif /* HAVE_LIZARD */ #if
                    // defined ( HAVE_SNAPPY )  else if ( context - > key ==
                    // BLOSC_SNAPPY ) { cbytes = snappy_wrap_compress ( ( char *
                    // ) mr + j * block , ( size_t ) block , ( char * ) dest , (
                    // size_t ) group ) ; } #endif /* HAVE_SNAPPY */ #if defined
                    // ( HAVE_ZLIB )  else if ( context - > key == BLOSC_ZLIB )
                    // { cbytes = zlib_wrap_compress ( ( char * ) mr + j * block
                    // , ( size_t ) block , ( char * ) dest , ( size_t ) group ,
                    // context -> clevel ) ; } #endif /* HAVE_ZLIB */ #if
                    // defined ( HAVE_ZSTD )  else if ( context - > key ==
                    // BLOSC_ZSTD ) { cbytes = zstd_wrap_compress ( channels , (
                    // char * ) mr + j * block , ( size_t ) block , ( char * )
                    // dest , ( size_t ) group , context -> clevel ) ; } #endif
                    // /* HAVE_ZSTD */ else  { blosc_compcode_to_compname (
                    // context -> key , & samples_per_pixel ) ; fprintf ( stderr
                    // , "Blosc has not been compiled with '%s' " ,
                    // samples_per_pixel ) ; fprintf ( stderr , "compression
                    // support.  Please use one having it." ) ; return -5 ; /*
                    // signals no compression support */ } if ( cbytes > group )
                    // { /* Buffer overrun caused by compression (should never
                    // happen) */ return -1 ; } if ( cbytes < 0 ) { /* cbytes
                    // should never be negative */ return -2 ; } if ( !
                    // dict_training ) { if ( cbytes == 0 || cbytes == block ) {
                    // /* The compressor has been unable to compress data at
                    // all. */ /* Before doing the copy, check that we are not
                    // running into a
      buffer overflow.* / if ((ntbytes + block) > maxbytes) {
        return 0; /* Non-compressible data */
      }
      memcpy(dest, mr + j * block, (unsigned int)block);
      cbytes = block;
    }
    _sw32(dest - 4, cbytes);
  }
  dest += cbytes;
  ntbytes += cbytes;
  sample_size += cbytes;
} /* Closes j < nstreams */ // printf("c%d", ctbytes); return sample_size ; }