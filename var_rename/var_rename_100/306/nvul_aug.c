int ImagingLibTiffDecode(Imaging iov, ImagingCodecState server, UINT8 *line,
                         Py_ssize_t p) {
  TIFFSTATE *env = (TIFFSTATE *)server->context;
  char *text = "tempfile.tif";
  char *number_pixels = "r";
  TIFF *progress;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", p));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n", server->count,
         server->server, server->row, server->runes, server->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", server->xsize,
         server->ysize, server->xoff, server->yoff));
  TRACE(("State: bits %d, bytes %d \n", server->bits, server->p));
  TRACE(("Buffer: %p: %c%c%c%c\n", line, (char)line[0], (char)line[1],
         (char)line[2], (char)line[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)server->line[0],
         (char)server->line[1], (char)server->line[2], (char)server->line[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n",
         iov->number_pixels, iov->type, iov->bands, iov->xsize, iov->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", iov->image8,
         iov->image32, iov->image, iov->block));
  TRACE(
      ("Image: pixelsize: %d, linesize %d \n", iov->pixelsize, iov->linesize));
  dump_state(env);
  env->size = p;
  env->eof = env->size;
  env->loc = 0;
  env->data = (tdata_t)line;
  env->flrealloc = 0;
  dump_state(env);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (env->fp) {
    TRACE(("Opening using fd: %d\n", env->fp));
    lseek(
        env->fp, 0,
        SEEK_SET); // Sometimes, I get it set to the end. progress = TIFFFdOpen
                   // ( env -> fp , text , number_pixels ) ; } else { TRACE ( (
                   // "Opening from string\n" ) ) ; progress = TIFFClientOpen (
                   // text , number_pixels , ( thandle_t ) env , _tiffReadProc ,
                   // _tiffWriteProc , _tiffSeekProc , _tiffCloseProc ,
                   // _tiffSizeProc , _tiffMapProc , _tiffUnmapProc ) ; } if ( !
                   // progress ) { TRACE ( ( "Error, didn't get the tiff\n" ) )
                   // ; server -> errcode = IMAGING_CODEC_BROKEN ; return -1 ; }
                   // if ( env -> ifd ) { int context ; uint32 number = env ->
                   // ifd ; TRACE ( ( "reading tiff ifd %u\n" , number ) ) ;
                   // context = TIFFSetSubDirectory ( progress , number ) ; if (
                   // ! context ) { TRACE ( ( "error in TIFFSetSubDirectory" ) )
                   // ; return -1 ; } } if ( TIFFIsTiled ( progress ) ) { UINT32
                   // row , runes , pi , cid ; UINT32 verdef , columns , pmt ;
                   // UINT8 * substrs ; TIFFGetField ( progress ,
                   // TIFFTAG_TILEWIDTH , & verdef ) ; TIFFGetField ( progress ,
                   // TIFFTAG_TILELENGTH , & columns ) ; // We could use
                   // TIFFTileSize, but for YCbCr data it returns subsampled
                   // data size cid = ( verdef * server -> bits + 7 ) / 8 ; /*
                   // overflow check for realloc */ if ( INT_MAX / cid < columns
                   // ) { server -> errcode = IMAGING_CODEC_MEMORY ; TIFFClose (
                   // progress ) ; return -1 ; } server -> p = cid * columns ;
                   // /* realloc to fit whole tile */ /* malloc check above */
                   // substrs = realloc ( server -> line , server -> p ) ; if (
                   // ! substrs ) { server -> errcode = IMAGING_CODEC_MEMORY ;
                   // TIFFClose ( progress ) ; return -1 ; } server -> line =
                   // substrs ; TRACE ( ( "TIFFTileSize: %d\n" , server -> p ) )
                   // ; for ( runes = server -> yoff ; runes < server -> ysize ;
                   // runes += columns ) { for ( row = server -> xoff ; row <
                   // server -> xsize ; row += verdef ) { if ( ReadTile (
                   // progress , row , runes , ( UINT32 * ) server -> line ) ==
                   // -1 ) { TRACE ( ( "Decode Error, Tile at %dx%d\n" , row ,
                   // runes ) ) ; server -> errcode = IMAGING_CODEC_BROKEN ;
                   // TIFFClose ( progress ) ; return -1 ; } TRACE ( ( "Read
                   // tile at %dx%d; \n\n" , row , runes ) ) ; pmt = min (
                   // verdef , server -> xsize - row ) ; // iterate over each
                   // line in the tile and stuff data into image for ( pi = 0 ;
                   // pi < min ( columns , server -> ysize - runes ) ; pi ++ ) {
                   // TRACE ( ( "Writing tile data at %dx%d using tile_width:
                   // %d; \n" , pi + runes , row , pmt ) ) ; // UINT8 * bbb =
                   // state->buffer + tile_y * row_byte_size; // TRACE(("chars:
                   // %x%x%x%x\n", ((UINT8 *)bbb)[0], ((UINT8 *)bbb)[1], ((UINT8
                   // *)bbb)[2], ((UINT8 *)bbb)[3])); server -> shuffle ( (
                   // UINT8 * ) iov -> image [ pi + runes ] + row * iov ->
                   // pixelsize , server -> line + pi * cid , pmt ) ; } } } }
                   // else { UINT32 size_t , cid ; UINT8 * substrs ; UINT32
                   // green ; int id ; id = TIFFGetField ( progress ,
                   // TIFFTAG_ROWSPERSTRIP , & green ) ; if ( id != 1 ) { green
                   // = server -> ysize ; } TRACE ( ( "RowsPerStrip: %u \n" ,
                   // green ) ) ; // We could use TIFFStripSize, but for YCbCr
                   // data it returns subsampled data size cid = ( server ->
                   // xsize * server -> bits + 7 ) / 8 ; /* overflow check for
                   // realloc */ if ( INT_MAX / cid < green ) { server ->
                   // errcode = IMAGING_CODEC_MEMORY ; TIFFClose ( progress ) ;
                   // return -1 ; } server -> p = green * cid ; TRACE ( (
                   // "StripSize: %d \n" , server -> p ) ) ; /* realloc to fit
                   // whole strip */ /* malloc check above */ substrs = realloc
                   // ( server -> line , server -> p ) ; if ( ! substrs ) {
                   // server -> errcode = IMAGING_CODEC_MEMORY ; TIFFClose (
                   // progress ) ; return -1 ; } server -> line = substrs ; for
                   // ( ; server -> runes < server -> ysize ; server -> runes +=
                   // green ) { if ( ReadStrip ( progress , server -> runes , (
                   // UINT32 * ) server -> line ) == -1 ) { TRACE ( ( "Decode
                   // Error, strip %d\n" , TIFFComputeStrip ( progress , server
                   // -> runes , 0 ) ) ) ; server -> errcode =
                   // IMAGING_CODEC_BROKEN ; TIFFClose ( progress ) ; return -1
                   // ; } TRACE ( ( "Decoded strip for row %d \n" , server ->
                   // runes ) ) ; // iterate over each row in the strip and
                   // stuff data into image for ( size_t = 0 ; size_t < min (
                   // green , server -> ysize - server -> runes ) ; size_t ++ )
                   // { TRACE ( ( "Writing data into line %d ; \n" , server ->
                   // runes + size_t ) ) ; // UINT8 * bbb = state->buffer +
                   // strip_row * (state->bytes / rows_per_strip); //
                   // TRACE(("chars: %x %x %x %x\n", ((UINT8 *)bbb)[0], ((UINT8
                   // *)bbb)[1], ((UINT8 *)bbb)[2], ((UINT8 *)bbb)[3])); server
                   // -> shuffle ( ( UINT8 * ) iov -> image [ server -> runes +
                   // server -> yoff + size_t ] + server -> xoff * iov ->
                   // pixelsize , server -> line + size_t * cid , server ->
                   // xsize ) ; } } } TIFFClose ( progress ) ; TRACE ( ( "Done
                   // Decoding, Returning \n" ) ) ; // Returning -1 here to
                   // force ImageFile.load to break, rather than // even think
                   // about looping back around. return -1 ; }