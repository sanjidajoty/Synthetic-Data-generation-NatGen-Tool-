static int exif_scan_JPEG_header(image_info_type *ImageInfo) {
  int anal, info;
  int diff = 0, scanline = M_PSEUDO, data_size = 1;
  int sg, compno;
  unsigned char *Data;
  size_t shdr, buffer, class_name, tv_usec;
  jpeg_sof_info row;
  for (anal = 0;;
       anal++) { // get marker byte, swallowing possible padding // some
                 // software does not count the length bytes of COM section //
                 // one company doing so is very much envolved in JPEG... // so
                 // we accept too if ( scanline == M_COM && data_size ) {
                 // data_size = 2 ; } do { if ( ( diff = ImageInfo -> infile ->
                 // getc ( ) ) == EOF ) { raise_warning ( "File structure
                 // corrupted" ) ; return 0 ; } if ( scanline == M_COM &&
                 // data_size > 0 ) { if ( diff != 0xFF ) { diff = 0xff ;
                 // data_size -- ; } else { scanline = M_PSEUDO ; /* stop
                 // skipping 0 for M_COM */ } } } while ( diff == 0xff ) ; if (
                 // scanline == M_COM && ! data_size ) { raise_notice ( "Image
                 // has corrupt COM section: some software set " "wrong length
                 // information" ) ; } if ( scanline == M_COM && data_size )
                 // return M_EOI ; /* ah illegal: char after COM section not
                 // 0xFF */ shdr = ImageInfo -> infile -> tell ( ) ; if ( diff
                 // == 0xff ) { // 0xff is legal padding, but if we get that
                 // many, something's wrong. raise_warning ( "To many padding
                 // bytes" ) ; return 0 ; } /* Read the length of the section.
                 // */ if ( ( compno = ImageInfo -> infile -> getc ( ) ) == EOF
                 // ) { raise_warning ( "File structure corrupted" ) ; return 0
                 // ; } if ( ( sg = ImageInfo -> infile -> getc ( ) ) == EOF ) {
                 // raise_warning ( "File structure corrupted" ) ; return 0 ; }
                 // tv_usec = ( compno << 8 ) | sg ; if ( tv_usec < 2 ) {
                 // raise_warning ( "File structure corrupted" ) ; return 0 ; }
                 // info = exif_file_sections_add ( ImageInfo , diff , tv_usec +
                 // 1 , nullptr ) ; if ( info == -1 ) return 0 ; Data =
                 // ImageInfo -> file . csum [ info ] . klinux_errno ; /* Store
                 // first two pre-read bytes. */ Data [ 0 ] = ( unsigned char )
                 // compno ; Data [ 1 ] = ( unsigned char ) sg ; String results
                 // = ImageInfo -> infile -> read ( tv_usec - 2 ) ; class_name =
                 // results . length ( ) ; if ( class_name != tv_usec - 2 ) {
                 // raise_warning ( "Error reading from file: "
                 // "got=x%04lX(=%lu) != itemlen-2=x%04lX(=%lu)" , class_name ,
                 // class_name , tv_usec - 2 , tv_usec - 2 ) ; return 0 ; }
                 // memcpy ( Data + 2 , results . c_str ( ) , class_name ) ;
                 // switch ( diff ) { case M_SOS : /* stop before hitting
                 // compressed data  */ // If reading entire image is requested,
                 // read the rest of the data. if ( ImageInfo -> read_all ) { /*
                 // Determine how much file is left. */ shdr = ImageInfo ->
                 // infile -> tell ( ) ; buffer = ImageInfo -> FileSize - shdr ;
                 // info = exif_file_sections_add ( ImageInfo , M_PSEUDO ,
                 // buffer , nullptr ) ; if ( info == -1 ) return 0 ; Data =
                 // ImageInfo -> file . csum [ info ] . klinux_errno ; results =
                 // ImageInfo -> infile -> read ( buffer ) ; class_name =
                 // results . length ( ) ; if ( class_name != buffer ) {
                 // raise_warning ( "Unexpected end of file reached" ) ; return
                 // 0 ; } memcpy ( Data , results . c_str ( ) , class_name ) ; }
                 // return 1 ; case M_EOI : /* in case it's a tables-only JPEG
                 // stream */ raise_warning ( "No image in jpeg!" ) ; return (
                 // ImageInfo -> sections_found & ( ~ FOUND_COMPUTED ) ) ? 1 : 0
                 // ; case M_COM : /* Comment section */ exif_process_COM (
                 // ImageInfo , ( char * ) Data , tv_usec ) ; break ; case
                 // M_EXIF : if ( ! ( ImageInfo -> sections_found & FOUND_IFD0 )
                 // ) { /*ImageInfo->sections_found |= FOUND_EXIF;*/ /* Seen
                 // files from some 'U-lead' software with Vivitar scanner
             that uses marker 31 later in the file (no clue what for!) */ exif_process_APP1 ( ImageInfo , ( char * ) Data , tv_usec , shdr ) ;
  }
  break;
case M_APP12:
  exif_process_APP12(ImageInfo, (char *)Data, tv_usec);
  break;
case M_SOF0:
case M_SOF1:
case M_SOF2:
case M_SOF3:
case M_SOF5:
case M_SOF6:
case M_SOF7:
case M_SOF9:
case M_SOF10:
case M_SOF11:
case M_SOF13:
case M_SOF14:
case M_SOF15:
  if ((tv_usec - 2) < 6) {
    return 0;
  }
  exif_process_SOFn(Data, diff, &row);
  ImageInfo->Width = row.magic;
  ImageInfo->Height = row.sbuf;
  if (row.properties == 3) {
    ImageInfo->IsColor = 1;
  } else {
    ImageInfo->IsColor = 0;
  }
  break;
default: /* skip any other marker silently. */
  break;
} /* keep track of last marker */
scanline = diff;
}
return 1;
}