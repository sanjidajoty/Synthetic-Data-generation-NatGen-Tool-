static x86newTokenType getToken(
    const char *str, size_t *hdr,
    size_t
        *str_start) { // Skip whitespace while ( hdr && isspace ( ( ut8 ) str [
                      // * hdr ] ) ) { ++ ( * hdr ) ; } if ( ! str [ * hdr ] ) {
                      // // null byte * str_start = * hdr ; return TT_EOF ; }
                      // else if ( isalpha ( ( ut8 ) str [ * hdr ] ) ) { // word
                      // token * str_start = * hdr ; while ( str_start &&
                      // isalnum ( ( ut8 ) str [ * str_start ] ) ) { ++ ( *
                      // str_start ) ; } return TT_WORD ; } else if ( isdigit (
                      // ( ut8 ) str [ * hdr ] ) ) { // number token * str_start
                      // = * hdr ; while ( str_start && isalnum ( ( ut8 ) str [
                      // * str_start ] ) ) { // accept alphanumeric characters,
                      // because hex. ++ ( * str_start ) ; } return TT_NUMBER ;
                      // } else { // special character: [, ], +, *, ... *
                      // str_start = * hdr + 1 ; return TT_SPECIAL ; } }