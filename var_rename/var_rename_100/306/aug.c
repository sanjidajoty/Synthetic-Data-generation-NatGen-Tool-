int ImagingLibTiffDecode(Imaging iov_len, ImagingCodecState indexes, UINT8 *tag,
                         Py_ssize_t type) {
  TIFFSTATE *quantum = (TIFFSTATE *)indexes->context;
  char *p = "tempfile.tif";
  char *suffix_len = "r";
  TIFF *bytes_per_pixel;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", type));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n", indexes->count,
         indexes->indexes, indexes->nc, indexes->w, indexes->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", indexes->xsize,
         indexes->ysize, indexes->xoff, indexes->yoff));
  TRACE(("State: bits %d, bytes %d \n", indexes->bits, indexes->type));
  TRACE(("Buffer: %p: %c%c%c%c\n", tag, (char)tag[0], (char)tag[1],
         (char)tag[2], (char)tag[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)indexes->tag[0],
         (char)indexes->tag[1], (char)indexes->tag[2], (char)indexes->tag[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n",
         iov_len->suffix_len, iov_len->type, iov_len->bands, iov_len->xsize,
         iov_len->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", iov_len->image8,
         iov_len->image32, iov_len->image, iov_len->block));
  TRACE(("Image: pixelsize: %d, linesize %d \n", iov_len->pixelsize,
         iov_len->linesize));
  dump_state(quantum);
  quantum->size = type;
  quantum->eof = quantum->size;
  quantum->loc = 0;
  quantum->data = (tdata_t)tag;
  quantum->flrealloc = 0;
  dump_state(quantum);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (quantum->fp) {
    TRACE(("Opening using fd: %d\n", quantum->fp));
    lseek(
        quantum->fp, 0,
        SEEK_SET); // Sometimes, I get it set to the end. bytes_per_pixel =
                   // TIFFFdOpen ( quantum -> fp , p , suffix_len ) ; } else {
                   // TRACE ( ( "Opening from string\n" ) ) ; bytes_per_pixel =
                   // TIFFClientOpen ( p , suffix_len , ( thandle_t ) quantum ,
                   // _tiffReadProc , _tiffWriteProc , _tiffSeekProc ,
                   // _tiffCloseProc , _tiffSizeProc , _tiffMapProc ,
                   // _tiffUnmapProc ) ; } if ( ! bytes_per_pixel ) { TRACE ( (
                   // "Error, didn't get the tiff\n" ) ) ; indexes -> errcode =
                   // IMAGING_CODEC_BROKEN ; return -1 ; } if ( quantum -> ifd )
                   // { int order ; uint32 rt = quantum -> ifd ; TRACE ( (
                   // "reading tiff ifd %u\n" , rt ) ) ; order =
                   // TIFFSetSubDirectory ( bytes_per_pixel , rt ) ; if ( !
                   // order ) { TRACE ( ( "error in TIFFSetSubDirectory" ) ) ;
                   // return -1 ; } } if ( TIFFIsTiled ( bytes_per_pixel ) ) {
                   // UINT32 nc , w , y1 , tile ; UINT32 option , rpy ,
                   // bits_per_pixel ; UINT8 * filename ; TIFFGetField (
                   // bytes_per_pixel , TIFFTAG_TILEWIDTH , & option ) ;
                   // TIFFGetField ( bytes_per_pixel , TIFFTAG_TILELENGTH , &
                   // rpy ) ; // We could use TIFFTileSize, but for YCbCr data
                   // it returns subsampled data size tile = ( option * indexes
                   // -> bits + 7 ) / 8 ; indexes -> type = tile * rpy ; /*
                   // overflow check for malloc */ if ( indexes -> type >
                   // INT_MAX - 1 ) { indexes -> errcode = IMAGING_CODEC_MEMORY
                   // ; TIFFClose ( bytes_per_pixel ) ; return -1 ; } /* realloc
                   // to fit whole tile */ filename = realloc ( indexes -> tag ,
                   // indexes -> type ) ; if ( ! filename ) { indexes -> errcode
                   // = IMAGING_CODEC_MEMORY ; TIFFClose ( bytes_per_pixel ) ;
                   // return -1 ; } indexes -> tag = filename ; TRACE ( (
                   // "TIFFTileSize: %d\n" , indexes -> type ) ) ; for ( w =
                   // indexes -> yoff ; w < indexes -> ysize ; w += rpy ) { for
                   // ( nc = indexes -> xoff ; nc < indexes -> xsize ; nc +=
                   // option ) { if ( ReadTile ( bytes_per_pixel , nc , w , (
                   // UINT32 * ) indexes -> tag ) == -1 ) { TRACE ( ( "Decode
                   // Error, Tile at %dx%d\n" , nc , w ) ) ; indexes -> errcode
                   // = IMAGING_CODEC_BROKEN ; TIFFClose ( bytes_per_pixel ) ;
                   // return -1 ; } TRACE ( ( "Read tile at %dx%d; \n\n" , nc ,
                   // w ) ) ; bits_per_pixel = min ( option , indexes -> xsize -
                   // nc ) ; // iterate over each line in the tile and stuff
                   // data into image for ( y1 = 0 ; y1 < min ( rpy , indexes ->
                   // ysize - w ) ; y1 ++ ) { TRACE ( ( "Writing tile data at
                   // %dx%d using tile_width: %d; \n" , y1 + w , nc ,
                   // bits_per_pixel ) ) ; // UINT8 * bbb = state->buffer +
                   // tile_y * row_byte_size; // TRACE(("chars: %x%x%x%x\n",
                   // ((UINT8 *)bbb)[0], ((UINT8 *)bbb)[1], ((UINT8 *)bbb)[2],
                   // ((UINT8 *)bbb)[3])); indexes -> shuffle ( ( UINT8 * )
                   // iov_len -> image [ y1 + w ] + nc * iov_len -> pixelsize ,
                   // indexes -> tag + y1 * tile , bits_per_pixel ) ; } } } }
                   // else { UINT32 scene , tile ; UINT8 * filename ; UINT32
                   // properties ; int pi ; pi = TIFFGetField ( bytes_per_pixel
                   // , TIFFTAG_ROWSPERSTRIP , & properties ) ; if ( pi != 1 ) {
                   // properties = indexes -> ysize ; } TRACE ( ( "RowsPerStrip:
                   // %u \n" , properties ) ) ; // We could use TIFFStripSize,
                   // but for YCbCr data it returns subsampled data size tile =
                   // ( indexes -> xsize * indexes -> bits + 7 ) / 8 ; indexes
                   // -> type = properties * tile ; TRACE ( ( "StripSize: %d \n"
                   // , indexes -> type ) ) ; /* realloc to fit whole strip */
                   // filename = realloc ( indexes -> tag , indexes -> type ) ;
                   // if ( ! filename ) { indexes -> errcode =
                   // IMAGING_CODEC_MEMORY ; TIFFClose ( bytes_per_pixel ) ;
                   // return -1 ; } indexes -> tag = filename ; for ( ; indexes
                   // -> w < indexes -> ysize ; indexes -> w += properties ) {
                   // if ( ReadStrip ( bytes_per_pixel , indexes -> w , ( UINT32
                   // * ) indexes -> tag ) == -1 ) { TRACE ( ( "Decode Error,
                   // strip %d\n" , TIFFComputeStrip ( bytes_per_pixel , indexes
                   // -> w , 0 ) ) ) ; indexes -> errcode = IMAGING_CODEC_BROKEN
                   // ; TIFFClose ( bytes_per_pixel ) ; return -1 ; } TRACE ( (
                   // "Decoded strip for row %d \n" , indexes -> w ) ) ; //
                   // iterate over each row in the strip and stuff data into
                   // image for ( scene = 0 ; scene < min ( properties , indexes
                   // -> ysize - indexes -> w ) ; scene ++ ) { TRACE ( (
                   // "Writing data into line %d ; \n" , indexes -> w + scene )
                   // ) ; // UINT8 * bbb = state->buffer + strip_row *
                   // (state->bytes / rows_per_strip); // TRACE(("chars: %x %x
                   // %x %x\n", ((UINT8 *)bbb)[0], ((UINT8 *)bbb)[1], ((UINT8
                   // *)bbb)[2], ((UINT8 *)bbb)[3])); indexes -> shuffle ( (
                   // UINT8 * ) iov_len -> image [ indexes -> w + indexes ->
                   // yoff + scene ] + indexes -> xoff * iov_len -> pixelsize ,
                   // indexes -> tag + scene * tile , indexes -> xsize ) ; } } }
                   // TIFFClose ( bytes_per_pixel ) ; TRACE ( ( "Done Decoding,
                   // Returning \n" ) ) ; // Returning -1 here to force
                   // ImageFile.load to break, rather than // even think about
                   // looping back around. return -1 ; }