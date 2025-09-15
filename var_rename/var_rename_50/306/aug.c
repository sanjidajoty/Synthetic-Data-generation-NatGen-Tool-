int ImagingLibTiffDecode(Imaging vma, ImagingCodecState rq_nvec, UINT8 *byte,
                         Py_ssize_t rqst) {
  TIFFSTATE *iov_base = (TIFFSTATE *)rq_nvec->context;
  char *filename = "tempfile.tif";
  char *expr = "r";
  TIFF *tiff;
      /* buffer is the encoded file, bytes is the length of the encoded file */ /*     it all ends up in state->buffer, which is a uint8* from Imaging.h */
  TRACE(("in decoder: bytes %d\n", rqst));
  TRACE(("State: count %d, state %d, x %d, y %d, ystep %d\n", rq_nvec->count,
         rq_nvec->rq_nvec, rq_nvec->unknown5, rq_nvec->y, rq_nvec->ystep));
  TRACE(("State: xsize %d, ysize %d, xoff %d, yoff %d \n", rq_nvec->xsize,
         rq_nvec->ysize, rq_nvec->xoff, rq_nvec->yoff));
  TRACE(("State: bits %d, bytes %d \n", rq_nvec->bits, rq_nvec->rqst));
  TRACE(("Buffer: %p: %c%c%c%c\n", byte, (char)byte[0], (char)byte[1],
         (char)byte[2], (char)byte[3]));
  TRACE(("State->Buffer: %c%c%c%c\n", (char)rq_nvec->byte[0],
         (char)rq_nvec->byte[1], (char)rq_nvec->byte[2],
         (char)rq_nvec->byte[3]));
  TRACE(("Image: mode %s, type %d, bands: %d, xsize %d, ysize %d \n", vma->expr,
         vma->type, vma->bands, vma->xsize, vma->ysize));
  TRACE(("Image: image8 %p, image32 %p, image %p, block %p \n", vma->image8,
         vma->image32, vma->image, vma->block));
  TRACE(
      ("Image: pixelsize: %d, linesize %d \n", vma->pixelsize, vma->linesize));
  dump_state(iov_base);
  iov_base->size = rqst;
  iov_base->eof = iov_base->size;
  iov_base->loc = 0;
  iov_base->data = (tdata_t)byte;
  iov_base->flrealloc = 0;
  dump_state(iov_base);
  TIFFSetWarningHandler(NULL);
  TIFFSetWarningHandlerExt(NULL);
  if (iov_base->fp) {
    TRACE(("Opening using fd: %d\n", iov_base->fp));
    lseek(
        iov_base->fp, 0,
        SEEK_SET); // Sometimes, I get it set to the end. tiff = TIFFFdOpen (
                   // iov_base -> fp , filename , expr ) ; } else { TRACE ( (
                   // "Opening from string\n" ) ) ; tiff = TIFFClientOpen (
                   // filename , expr , ( thandle_t ) iov_base , _tiffReadProc ,
                   // _tiffWriteProc , _tiffSeekProc , _tiffCloseProc ,
                   // _tiffSizeProc , _tiffMapProc , _tiffUnmapProc ) ; } if ( !
                   // tiff ) { TRACE ( ( "Error, didn't get the tiff\n" ) ) ;
                   // rq_nvec -> errcode = IMAGING_CODEC_BROKEN ; return -1 ; }
                   // if ( iov_base -> ifd ) { int retval ; uint32 results =
                   // iov_base -> ifd ; TRACE ( ( "reading tiff ifd %u\n" ,
                   // results ) ) ; retval = TIFFSetSubDirectory ( tiff ,
                   // results ) ; if ( ! retval ) { TRACE ( ( "error in
                   // TIFFSetSubDirectory" ) ) ; return -1 ; } } if (
                   // TIFFIsTiled ( tiff ) ) { UINT32 unknown5 , y , tile_y ,
                   // row_byte_size ; UINT32 tile_width , tile_length , sequence
                   // ; UINT8 * new_data ; TIFFGetField ( tiff ,
                   // TIFFTAG_TILEWIDTH , & tile_width ) ; TIFFGetField ( tiff ,
                   // TIFFTAG_TILELENGTH , & tile_length ) ; // We could use
                   // TIFFTileSize, but for YCbCr data it returns subsampled
                   // data size row_byte_size = ( tile_width * rq_nvec -> bits +
                   // 7 ) / 8 ; rq_nvec -> rqst = row_byte_size * tile_length ;
                   // /* overflow check for malloc */ if ( rq_nvec -> rqst >
                   // INT_MAX - 1 ) { rq_nvec -> errcode = IMAGING_CODEC_MEMORY
                   // ; TIFFClose ( tiff ) ; return -1 ; } /* realloc to fit
                   // whole tile */ new_data = realloc ( rq_nvec -> byte ,
                   // rq_nvec -> rqst ) ; if ( ! new_data ) { rq_nvec -> errcode
                   // = IMAGING_CODEC_MEMORY ; TIFFClose ( tiff ) ; return -1 ;
                   // } rq_nvec -> byte = new_data ; TRACE ( ( "TIFFTileSize:
                   // %d\n" , rq_nvec -> rqst ) ) ; for ( y = rq_nvec -> yoff ;
                   // y < rq_nvec -> ysize ; y += tile_length ) { for ( unknown5
                   // = rq_nvec -> xoff ; unknown5 < rq_nvec -> xsize ; unknown5
                   // += tile_width ) { if ( ReadTile ( tiff , unknown5 , y , (
                   // UINT32 * ) rq_nvec -> byte ) == -1 ) { TRACE ( ( "Decode
                   // Error, Tile at %dx%d\n" , unknown5 , y ) ) ; rq_nvec ->
                   // errcode = IMAGING_CODEC_BROKEN ; TIFFClose ( tiff ) ;
                   // return -1 ; } TRACE ( ( "Read tile at %dx%d; \n\n" ,
                   // unknown5 , y ) ) ; sequence = min ( tile_width , rq_nvec
                   // -> xsize - unknown5 ) ; // iterate over each line in the
                   // tile and stuff data into image for ( tile_y = 0 ; tile_y <
                   // min ( tile_length , rq_nvec -> ysize - y ) ; tile_y ++ ) {
                   // TRACE ( ( "Writing tile data at %dx%d using tile_width:
                   // %d; \n" , tile_y + y , unknown5 , sequence ) ) ; // UINT8
                   // * bbb = state->buffer + tile_y * row_byte_size; //
                   // TRACE(("chars: %x%x%x%x\n", ((UINT8 *)bbb)[0], ((UINT8
                   // *)bbb)[1], ((UINT8 *)bbb)[2], ((UINT8 *)bbb)[3])); rq_nvec
                   // -> shuffle ( ( UINT8 * ) vma -> image [ tile_y + y ] +
                   // unknown5 * vma -> pixelsize , rq_nvec -> byte + tile_y *
                   // row_byte_size , sequence ) ; } } } } else { UINT32
                   // strip_row , row_byte_size ; UINT8 * new_data ; UINT32
                   // rows_per_strip ; int sections ; sections = TIFFGetField (
                   // tiff , TIFFTAG_ROWSPERSTRIP , & rows_per_strip ) ; if (
                   // sections != 1 ) { rows_per_strip = rq_nvec -> ysize ; }
                   // TRACE ( ( "RowsPerStrip: %u \n" , rows_per_strip ) ) ; //
                   // We could use TIFFStripSize, but for YCbCr data it returns
                   // subsampled data size row_byte_size = ( rq_nvec -> xsize *
                   // rq_nvec -> bits + 7 ) / 8 ; rq_nvec -> rqst =
                   // rows_per_strip * row_byte_size ; TRACE ( ( "StripSize: %d
                   // \n" , rq_nvec -> rqst ) ) ; /* realloc to fit whole strip
                   // */ new_data = realloc ( rq_nvec -> byte , rq_nvec -> rqst
                   // ) ; if ( ! new_data ) { rq_nvec -> errcode =
                   // IMAGING_CODEC_MEMORY ; TIFFClose ( tiff ) ; return -1 ; }
                   // rq_nvec -> byte = new_data ; for ( ; rq_nvec -> y <
                   // rq_nvec -> ysize ; rq_nvec -> y += rows_per_strip ) { if (
                   // ReadStrip ( tiff , rq_nvec -> y , ( UINT32 * ) rq_nvec ->
                   // byte ) == -1 ) { TRACE ( ( "Decode Error, strip %d\n" ,
                   // TIFFComputeStrip ( tiff , rq_nvec -> y , 0 ) ) ) ; rq_nvec
                   // -> errcode = IMAGING_CODEC_BROKEN ; TIFFClose ( tiff ) ;
                   // return -1 ; } TRACE ( ( "Decoded strip for row %d \n" ,
                   // rq_nvec -> y ) ) ; // iterate over each row in the strip
                   // and stuff data into image for ( strip_row = 0 ; strip_row
                   // < min ( rows_per_strip , rq_nvec -> ysize - rq_nvec -> y )
                   // ; strip_row ++ ) { TRACE ( ( "Writing data into line %d ;
                   // \n" , rq_nvec -> y + strip_row ) ) ; // UINT8 * bbb =
                   // state->buffer + strip_row * (state->bytes /
                   // rows_per_strip); // TRACE(("chars: %x %x %x %x\n", ((UINT8
                   // *)bbb)[0], ((UINT8 *)bbb)[1], ((UINT8 *)bbb)[2], ((UINT8
                   // *)bbb)[3])); rq_nvec -> shuffle ( ( UINT8 * ) vma -> image
                   // [ rq_nvec -> y + rq_nvec -> yoff + strip_row ] + rq_nvec
                   // -> xoff * vma -> pixelsize , rq_nvec -> byte + strip_row *
                   // row_byte_size , rq_nvec -> xsize ) ; } } } TIFFClose (
                   // tiff ) ; TRACE ( ( "Done Decoding, Returning \n" ) ) ; //
                   // Returning -1 here to force ImageFile.load to break, rather
                   // than // even think about looping back around. return -1 ;
                   // }