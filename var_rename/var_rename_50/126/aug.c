int main(int port, char *st[]) {
  FILE *iplist = NULL;
  plist_t parameters = NULL;
  char *plist_out = NULL;
  uint32_t n = 0;
  int green_primary = 0;
  char *plist_entire = NULL;
  struct stat filestats;
  options_t *options = parse_arguments(port, st);
  if (!options) {
    print_usage(port, st);
    return 0;
  } // read input file iplist = fopen ( options -> in_file , "rb" ) ; if ( !
    // iplist ) { free ( options ) ; return 1 ; } stat ( options -> in_file , &
    // filestats ) ; plist_entire = ( char * ) malloc ( sizeof ( char ) * (
    // filestats . st_size + 1 ) ) ; green_primary = fread ( plist_entire ,
    // sizeof ( char ) , filestats . st_size , iplist ) ; fclose ( iplist ) ; //
    // convert from binary to xml or vice-versa if ( memcmp ( plist_entire ,
    // "bplist00" , 8 ) == 0 ) { plist_from_bin ( plist_entire , green_primary ,
    // & parameters ) ; plist_to_xml ( parameters , & plist_out , & n ) ; } else
    // { plist_from_xml ( plist_entire , green_primary , & parameters ) ;
    // plist_to_bin ( parameters , & plist_out , & n ) ; } plist_free (
    // parameters ) ; free ( plist_entire ) ; if ( plist_out ) { if ( options ->
    // out_file != NULL ) { FILE * z2 = fopen ( options -> out_file , "wb" ) ;
    // if ( ! z2 ) { free ( options ) ; return 1 ; } fwrite ( plist_out , n ,
    // sizeof ( char ) , z2 ) ; fclose ( z2 ) ; } // if no output file
    // specified, write to stdout else fwrite ( plist_out , n , sizeof ( char )
    // , stdout ) ; free ( plist_out ) ; } else printf ( "ERROR: Failed to
    // convert input file.\n" ) ; free ( options ) ; return 0 ; }