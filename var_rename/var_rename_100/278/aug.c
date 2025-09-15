static int exif_scan_JPEG_header(image_info_type *ImageInfo) {
  int d, mod;
  int g = 0, net = M_PSEUDO, field = 1;
  int env, image2;
  unsigned char *Data;
  size_t unknown1, len, sequence, __user;
  jpeg_sof_info input;
  for (d = 0;;
       d++) { // get marker byte, swallowing possible padding // some software
              // does not count the length bytes of COM section // one company
              // doing so is very much envolved in JPEG... // so we accept too
              // if ( net == M_COM && field ) { field = 2 ; } do { if ( ( g =
              // ImageInfo -> infile -> getc ( ) ) == EOF ) { raise_warning (
              // "File structure corrupted" ) ; return 0 ; } if ( net == M_COM
              // && field > 0 ) { if ( g != 0xFF ) { g = 0xff ; field -- ; }
              // else { net = M_PSEUDO ; /* stop skipping 0 for M_COM */ } } }
              // while ( g == 0xff ) ; if ( net == M_COM && ! field ) {
              // raise_notice ( "Image has corrupt COM section: some software
              // set " "wrong length information" ) ; } if ( net == M_COM &&
              // field ) return M_EOI ; /* ah illegal: char after COM section
              // not 0xFF */ unknown1 = ImageInfo -> infile -> tell ( ) ; if ( g
              // == 0xff ) { // 0xff is legal padding, but if we get that many,
              // something's wrong. raise_warning ( "To many padding bytes" ) ;
              // return 0 ; } /* Read the length of the section. */ if ( (
              // image2 = ImageInfo -> infile -> getc ( ) ) == EOF ) {
              // raise_warning ( "File structure corrupted" ) ; return 0 ; } if
              // ( ( env = ImageInfo -> infile -> getc ( ) ) == EOF ) {
              // raise_warning ( "File structure corrupted" ) ; return 0 ; }
              // __user = ( image2 << 8 ) | env ; if ( __user < 2 ) {
              // raise_warning ( "File structure corrupted" ) ; return 0 ; } mod
              // = exif_file_sections_add ( ImageInfo , g , __user + 1 , nullptr
              // ) ; if ( mod == -1 ) return 0 ; Data = ImageInfo -> file . size
              // [ mod ] . prchind ; /* Store first two pre-read bytes. */ Data
              // [ 0 ] = ( unsigned char ) image2 ; Data [ 1 ] = ( unsigned char
              // ) env ; String tlen = ImageInfo -> infile -> read ( __user - 2
              // ) ; sequence = tlen . length ( ) ; if ( sequence != __user - 2
              // ) { raise_warning ( "Error reading from file: "
              // "got=x%04lX(=%lu) != itemlen-2=x%04lX(=%lu)" , sequence ,
              // sequence , __user - 2 , __user - 2 ) ; return 0 ; } memcpy (
              // Data + 2 , tlen . c_str ( ) , sequence ) ; switch ( g ) { case
              // M_SOS : /* stop before hitting compressed data  */ // If
              // reading entire image is requested, read the rest of the data.
              // if ( ImageInfo -> read_all ) { /* Determine how much file is
              // left. */ unknown1 = ImageInfo -> infile -> tell ( ) ; len =
              // ImageInfo -> FileSize - unknown1 ; mod = exif_file_sections_add
              // ( ImageInfo , M_PSEUDO , len , nullptr ) ; if ( mod == -1 )
              // return 0 ; Data = ImageInfo -> file . size [ mod ] . prchind ;
              // tlen = ImageInfo -> infile -> read ( len ) ; sequence = tlen .
              // length ( ) ; if ( sequence != len ) { raise_warning (
              // "Unexpected end of file reached" ) ; return 0 ; } memcpy ( Data
              // , tlen . c_str ( ) , sequence ) ; } return 1 ; case M_EOI : /*
              // in case it's a tables-only JPEG stream */ raise_warning ( "No
              // image in jpeg!" ) ; return ( ImageInfo -> sections_found & ( ~
              // FOUND_COMPUTED ) ) ? 1 : 0 ; case M_COM : /* Comment section */
              // exif_process_COM ( ImageInfo , ( char * ) Data , __user ) ;
              // break ; case M_EXIF : if ( ! ( ImageInfo -> sections_found &
              // FOUND_IFD0 ) ) { /*ImageInfo->sections_found |= FOUND_EXIF;*/
              // /* Seen files from some 'U-lead' software with Vivitar scanner
             that uses marker 31 later in the file (no clue what for!) */ exif_process_APP1 ( ImageInfo , ( char * ) Data , __user , unknown1 ) ;
  }
  break;
case M_APP12:
  exif_process_APP12(ImageInfo, (char *)Data, __user);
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
  exif_process_SOFn(Data, g, &input);
  ImageInfo->Width = input.client;
  ImageInfo->Height = input.rowbytes;
  if (input.old_bit_depth == 3) {
    ImageInfo->IsColor = 1;
  } else {
    ImageInfo->IsColor = 0;
  }
  break;
default: /* skip any other marker silently. */
  break;
} /* keep track of last marker */
net = g;
}
return 1;
}