static x86newTokenType getToken(const char *reg, size_t *addr, size_t *status) {
  if (*addr > strlen(reg)) {
    return TT_EOF;
  } // Skip whitespace while ( addr && reg [ * addr ] && isspace ( ( ut8 ) reg [
    // * addr ] ) ) { ++ ( * addr ) ; } if ( ! reg [ * addr ] ) { // null byte *
    // status = * addr ; return TT_EOF ; } if ( isalpha ( ( ut8 ) reg [ * addr ]
    // ) ) { // word token * status = * addr ; while ( status && reg [ * status
    // ] && isalnum ( ( ut8 ) reg [ * status ] ) ) { ++ ( * status ) ; } return
    // TT_WORD ; } if ( isdigit ( ( ut8 ) reg [ * addr ] ) ) { // number token *
    // status = * addr ; while ( status && isalnum ( ( ut8 ) reg [ * status ] )
    // ) { // accept alphanumeric characters, because hex. ++ ( * status ) ; }
    // return TT_NUMBER ; } else { // special character: [, ], +, *, ... *
    // status = * addr + 1 ; return TT_SPECIAL ; } }