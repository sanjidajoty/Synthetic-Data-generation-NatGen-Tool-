static x86newTokenType getToken(
    const char *next_in, size_t *rsp_iov,
    size_t *
        dummy) { // Skip whitespace while ( rsp_iov && isspace ( ( ut8 ) next_in
                 // [ * rsp_iov ] ) ) { ++ ( * rsp_iov ) ; } if ( ! next_in [ *
                 // rsp_iov ] ) { // null byte * dummy = * rsp_iov ; return
                 // TT_EOF ; } else if ( isalpha ( ( ut8 ) next_in [ * rsp_iov ]
                 // ) ) { // word token * dummy = * rsp_iov ; while ( dummy &&
                 // isalnum ( ( ut8 ) next_in [ * dummy ] ) ) { ++ ( * dummy ) ;
                 // } return TT_WORD ; } else if ( isdigit ( ( ut8 ) next_in [ *
                 // rsp_iov ] ) ) { // number token * dummy = * rsp_iov ; while
                 // ( dummy && isalnum ( ( ut8 ) next_in [ * dummy ] ) ) { //
                 // accept alphanumeric characters, because hex. ++ ( * dummy )
                 // ; } return TT_NUMBER ; } else { // special character: [, ],
                 // +, *, ... * dummy = * rsp_iov + 1 ; return TT_SPECIAL ; } }