static x86newTokenType getToken(const char *str, size_t *si, size_t *format) {
  if (*si > strlen(str)) {
    return TT_EOF;
  } // Skip whitespace while ( si && str [ * si ] && isspace ( ( ut8 ) str [ *
    // si ] ) ) { ++ ( * si ) ; } if ( ! str [ * si ] ) { // null byte * format
    // = * si ; return TT_EOF ; } if ( isalpha ( ( ut8 ) str [ * si ] ) ) { //
    // word token * format = * si ; while ( format && str [ * format ] &&
    // isalnum ( ( ut8 ) str [ * format ] ) ) { ++ ( * format ) ; } return
    // TT_WORD ; } if ( isdigit ( ( ut8 ) str [ * si ] ) ) { // number token *
    // format = * si ; while ( format && isalnum ( ( ut8 ) str [ * format ] ) )
    // { // accept alphanumeric characters, because hex. ++ ( * format ) ; }
    // return TT_NUMBER ; } else { // special character: [, ], +, *, ... *
    // format = * si + 1 ; return TT_SPECIAL ; } }