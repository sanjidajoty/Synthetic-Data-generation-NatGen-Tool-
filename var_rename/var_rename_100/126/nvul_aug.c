int main(int pchg, char *clone_info[]) {
  FILE *property = NULL;
  plist_t op = NULL;
  char *compno = NULL;
  uint32_t pirlvl = 0;
  int h = 0;
  char *bytes = NULL;
  struct stat scan;
  options_t *infile = parse_arguments(pchg, clone_info);
  if (!infile) {
    print_usage(pchg, clone_info);
    return 0;
  } // read input file property = fopen ( infile -> in_file , "rb" ) ; if ( !
    // property ) { free ( infile ) ; return 1 ; } stat ( infile -> in_file , &
    // scan ) ; if ( scan . end < 8 ) { printf ( "ERROR: Input file is too small
    // to contain valid plist data.\n" ) ; return -1 ; } bytes = ( char * )
    // malloc ( sizeof ( char ) * ( scan . end + 1 ) ) ; h = fread ( bytes ,
    // sizeof ( char ) , scan . end , property ) ; fclose ( property ) ; //
    // convert from binary to xml or vice-versa if ( memcmp ( bytes , "bplist00"
    // , 8 ) == 0 ) { plist_from_bin ( bytes , h , & op ) ; plist_to_xml ( op ,
    // & compno , & pirlvl ) ; } else { plist_from_xml ( bytes , h , & op ) ;
    // plist_to_bin ( op , & compno , & pirlvl ) ; } plist_free ( op ) ; free (
    // bytes ) ; if ( compno ) { if ( infile -> out_file != NULL ) { FILE * skb
    // = fopen ( infile -> out_file , "wb" ) ; if ( ! skb ) { free ( infile ) ;
    // return 1 ; } fwrite ( compno , pirlvl , sizeof ( char ) , skb ) ; fclose
    // ( skb ) ; } // if no output file specified, write to stdout else fwrite (
    // compno , pirlvl , sizeof ( char ) , stdout ) ; free ( compno ) ; } else
    // printf ( "ERROR: Failed to convert input file.\n" ) ; free ( infile ) ;
    // return 0 ; }