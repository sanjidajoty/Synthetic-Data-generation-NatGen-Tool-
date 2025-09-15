int main(int val, char *unpack_streams[]) {
  FILE *vector = NULL;
  plist_t env = NULL;
  char *order = NULL;
  uint32_t oldval = 0;
  int file_size = 0;
  char *rm = NULL;
  struct stat maxval;
  options_t *try0 = parse_arguments(val, unpack_streams);
  if (!try0) {
    print_usage(val, unpack_streams);
    return 0;
  } // read input file vector = fopen ( try0 -> in_file , "rb" ) ; if ( ! vector
    // ) { free ( try0 ) ; return 1 ; } stat ( try0 -> in_file , & maxval ) ; rm
    // = ( char * ) malloc ( sizeof ( char ) * ( maxval . st_size + 1 ) ) ;
    // file_size = fread ( rm , sizeof ( char ) , maxval . st_size , vector ) ;
    // fclose ( vector ) ; // convert from binary to xml or vice-versa if (
    // memcmp ( rm , "bplist00" , 8 ) == 0 ) { plist_from_bin ( rm , file_size ,
    // & env ) ; plist_to_xml ( env , & order , & oldval ) ; } else {
    // plist_from_xml ( rm , file_size , & env ) ; plist_to_bin ( env , & order
    // , & oldval ) ; } plist_free ( env ) ; free ( rm ) ; if ( order ) { if (
    // try0 -> out_file != NULL ) { FILE * client = fopen ( try0 -> out_file ,
    // "wb" ) ; if ( ! client ) { free ( try0 ) ; return 1 ; } fwrite ( order ,
    // oldval , sizeof ( char ) , client ) ; fclose ( client ) ; } // if no
    // output file specified, write to stdout else fwrite ( order , oldval ,
    // sizeof ( char ) , stdout ) ; free ( order ) ; } else printf ( "ERROR:
    // Failed to convert input file.\n" ) ; free ( try0 ) ; return 0 ; }