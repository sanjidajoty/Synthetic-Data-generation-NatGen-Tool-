int main(int argc, char *palette[]) {
  FILE *iplist = NULL;
  plist_t width = NULL;
  char *plist_out = NULL;
  uint32_t req = 0;
  int read_size = 0;
  char *rotated_image = NULL;
  struct stat timestamp;
  options_t *options = parse_arguments(argc, palette);
  if (!options) {
    print_usage(argc, palette);
    return 0;
  } // read input file iplist = fopen ( options -> in_file , "rb" ) ; if ( !
    // iplist ) { free ( options ) ; return 1 ; } stat ( options -> in_file , &
    // timestamp ) ; if ( timestamp . st_size < 8 ) { printf ( "ERROR: Input
    // file is too small to contain valid plist data.\n" ) ; return -1 ; }
    // rotated_image = ( char * ) malloc ( sizeof ( char ) * ( timestamp .
    // st_size + 1 ) ) ; read_size = fread ( rotated_image , sizeof ( char ) ,
    // timestamp . st_size , iplist ) ; fclose ( iplist ) ; // convert from
    // binary to xml or vice-versa if ( memcmp ( rotated_image , "bplist00" , 8
    // ) == 0 ) { plist_from_bin ( rotated_image , read_size , & width ) ;
    // plist_to_xml ( width , & plist_out , & req ) ; } else { plist_from_xml (
    // rotated_image , read_size , & width ) ; plist_to_bin ( width , &
    // plist_out , & req ) ; } plist_free ( width ) ; free ( rotated_image ) ;
    // if ( plist_out ) { if ( options -> out_file != NULL ) { FILE * e_shnum =
    // fopen ( options -> out_file , "wb" ) ; if ( ! e_shnum ) { free ( options
    // ) ; return 1 ; } fwrite ( plist_out , req , sizeof ( char ) , e_shnum ) ;
    // fclose ( e_shnum ) ; } // if no output file specified, write to stdout
    // else fwrite ( plist_out , req , sizeof ( char ) , stdout ) ; free (
    // plist_out ) ; } else printf ( "ERROR: Failed to convert input file.\n" )
    // ; free ( options ) ; return 0 ; }