int ImagingLibTiffDecode(Imaging im, ImagingCodecState blue_primary,
                         UINT8 *buffer, Py_ssize_t bytes) {
  TIFFSTATE *tile_width = (TIFFSTATE *)blue_primary->context;
  char *filename = "tempfile.tif";
  char *metadata = "r";
  TIFF *tiff;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", bytes));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n",
         blue_primary->count, blue_primary->blue_primary, blue_primary->x,
         blue_primary->y, blue_primary->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", blue_primary->xsize,
         blue_primary->ysize, blue_primary->xoff, blue_primary->yoff));
  TRACE(
      ("State: bits %d, bytes %d \n", blue_primary->bits, blue_primary->bytes));
  TRACE(("Buffer: %p: %c%c%c%c\n", buffer, (char)buffer[0], (char)buffer[1],
         (char)buffer[2], (char)buffer[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)blue_primary->buffer[0],
         (char)blue_primary->buffer[1], (char)blue_primary->buffer[2],
         (char)blue_primary->buffer[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n",
         im->metadata, im->type, im->bands, im->xsize, im->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", im->image8,
         im->image32, im->image, im->block));
  TRACE(("Image: pixelsize: %d, linesize %d \n", im->pixelsize, im->linesize));
  dump_state(tile_width);
  tile_width->size = bytes;
  tile_width->eof = tile_width->size;
  tile_width->loc = 0;
  tile_width->data = (tdata_t)buffer;
  tile_width->flrealloc = 0;
  dump_state(tile_width);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (tile_width->fp) {
    TRACE(("Opening using fd: %d\n", tile_width->fp));
    lseek(
        tile_width->fp, 0,
        SEEK_SET); // Sometimes, I get it set to the end. tiff = TIFFFdOpen (
                   // tile_width -> fp , filename , metadata ) ; } else { TRACE
                   // ( ( "Opening from string\n" ) ) ; tiff = TIFFClientOpen (
                   // filename , metadata , ( thandle_t ) tile_width ,
                   // _tiffReadProc , _tiffWriteProc , _tiffSeekProc ,
                   // _tiffCloseProc , _tiffSizeProc , _tiffMapProc ,
                   // _tiffUnmapProc ) ; } if ( ! tiff ) { TRACE ( ( "Error,
                   // didn't get the tiff\n" ) ) ; blue_primary -> errcode =
                   // IMAGING_CODEC_BROKEN ; return -1 ; } if ( tile_width ->
                   // ifd ) { int rv ; uint32 isum = tile_width -> ifd ; TRACE (
                   // ( "reading tiff ifd %u\n" , isum ) ) ; rv =
                   // TIFFSetSubDirectory ( tiff , isum ) ; if ( ! rv ) { TRACE
                   // ( ( "error in TIFFSetSubDirectory" ) ) ; return -1 ; } }
                   // if ( TIFFIsTiled ( tiff ) ) { UINT32 x , y ,
                   // bits_per_pixel , verbose ; UINT32 rv , offset , bit ;
                   // UINT8 * new_data ; TIFFGetField ( tiff , TIFFTAG_TILEWIDTH
                   // , & rv ) ; TIFFGetField ( tiff , TIFFTAG_TILELENGTH , &
                   // offset ) ; // We could use TIFFTileSize, but for YCbCr
                   // data it returns subsampled data size verbose = ( rv *
                   // blue_primary -> bits + 7 ) / 8 ; /* overflow check for
                   // realloc */ if ( INT_MAX / verbose < offset ) {
                   // blue_primary -> errcode = IMAGING_CODEC_MEMORY ; TIFFClose
                   // ( tiff ) ; return -1 ; } blue_primary -> bytes = verbose *
                   // offset ; /* realloc to fit whole tile */ /* malloc check
                   // above */ new_data = realloc ( blue_primary -> buffer ,
                   // blue_primary -> bytes ) ; if ( ! new_data ) { blue_primary
                   // -> errcode = IMAGING_CODEC_MEMORY ; TIFFClose ( tiff ) ;
                   // return -1 ; } blue_primary -> buffer = new_data ; TRACE (
                   // ( "TIFFTileSize: %d\n" , blue_primary -> bytes ) ) ; for (
                   // y = blue_primary -> yoff ; y < blue_primary -> ysize ; y
                   // += offset ) { for ( x = blue_primary -> xoff ; x <
                   // blue_primary -> xsize ; x += rv ) { if ( ReadTile ( tiff ,
                   // x , y , ( UINT32 * ) blue_primary -> buffer ) == -1 ) {
                   // TRACE ( ( "Decode Error, Tile at %dx%d\n" , x , y ) ) ;
                   // blue_primary -> errcode = IMAGING_CODEC_BROKEN ; TIFFClose
                   // ( tiff ) ; return -1 ; } TRACE ( ( "Read tile at %dx%d;
                   // \n\n" , x , y ) ) ; bit = min ( rv , blue_primary -> xsize
                   // - x ) ; // iterate over each line in the tile and stuff
                   // data into image for ( bits_per_pixel = 0 ; bits_per_pixel
                   // < min ( offset , blue_primary -> ysize - y ) ;
                   // bits_per_pixel ++ ) { TRACE ( ( "Writing tile data at
                   // %dx%d using tile_width: %d; \n" , bits_per_pixel + y , x ,
                   // bit ) ) ; // UINT8 * bbb = state->buffer + tile_y *
                   // row_byte_size; // TRACE(("chars: %x%x%x%x\n", ((UINT8
                   // *)bbb)[0], ((UINT8 *)bbb)[1], ((UINT8 *)bbb)[2], ((UINT8
                   // *)bbb)[3])); blue_primary -> shuffle ( ( UINT8 * ) im ->
                   // image [ bits_per_pixel + y ] + x * im -> pixelsize ,
                   // blue_primary -> buffer + bits_per_pixel * verbose , bit )
                   // ; } } } } else { UINT32 strip_row , verbose ; UINT8 *
                   // new_data ; UINT32 src ; int group ; group = TIFFGetField (
                   // tiff , TIFFTAG_ROWSPERSTRIP , & src ) ; if ( group != 1 )
                   // { src = blue_primary -> ysize ; } TRACE ( ( "RowsPerStrip:
                   // %u \n" , src ) ) ; // We could use TIFFStripSize, but for
                   // YCbCr data it returns subsampled data size verbose = (
                   // blue_primary -> xsize * blue_primary -> bits + 7 ) / 8 ;
                   // /* overflow check for realloc */ if ( INT_MAX / verbose <
                   // src ) { blue_primary -> errcode = IMAGING_CODEC_MEMORY ;
                   // TIFFClose ( tiff ) ; return -1 ; } blue_primary -> bytes =
                   // src * verbose ; TRACE ( ( "StripSize: %d \n" ,
                   // blue_primary -> bytes ) ) ; /* realloc to fit whole strip
                   // */ /* malloc check above */ new_data = realloc (
                   // blue_primary -> buffer , blue_primary -> bytes ) ; if ( !
                   // new_data ) { blue_primary -> errcode =
                   // IMAGING_CODEC_MEMORY ; TIFFClose ( tiff ) ; return -1 ; }
                   // blue_primary -> buffer = new_data ; for ( ; blue_primary
                   // -> y < blue_primary -> ysize ; blue_primary -> y += src )
                   // { if ( ReadStrip ( tiff , blue_primary -> y , ( UINT32 * )
                   // blue_primary -> buffer ) == -1 ) { TRACE ( ( "Decode
                   // Error, strip %d\n" , TIFFComputeStrip ( tiff ,
                   // blue_primary -> y , 0 ) ) ) ; blue_primary -> errcode =
                   // IMAGING_CODEC_BROKEN ; TIFFClose ( tiff ) ; return -1 ; }
                   // TRACE ( ( "Decoded strip for row %d \n" , blue_primary ->
                   // y ) ) ; // iterate over each row in the strip and stuff
                   // data into image for ( strip_row = 0 ; strip_row < min (
                   // src , blue_primary -> ysize - blue_primary -> y ) ;
                   // strip_row ++ ) { TRACE ( ( "Writing data into line %d ;
                   // \n" , blue_primary -> y + strip_row ) ) ; // UINT8 * bbb =
                   // state->buffer + strip_row * (state->bytes /
                   // rows_per_strip); // TRACE(("chars: %x %x %x %x\n", ((UINT8
                   // *)bbb)[0], ((UINT8 *)bbb)[1], ((UINT8 *)bbb)[2], ((UINT8
                   // *)bbb)[3])); blue_primary -> shuffle ( ( UINT8 * ) im ->
                   // image [ blue_primary -> y + blue_primary -> yoff +
                   // strip_row ] + blue_primary -> xoff * im -> pixelsize ,
                   // blue_primary -> buffer + strip_row * verbose ,
                   // blue_primary -> xsize ) ; } } } TIFFClose ( tiff ) ; TRACE
                   // ( ( "Done Decoding, Returning \n" ) ) ; // Returning -1
                   // here to force ImageFile.load to break, rather than // even
                   // think about looping back around. return -1 ; }