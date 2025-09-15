QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool direction) {
QCA: : Initializer init ;
  QByteArray start =
      cipherText; // do padding ourselves if ( direction ) { while ( ( start .
                  // length ( ) % 8 ) != 0 ) start . append ( '\0' ) ; } else {
                  // // ECB Blowfish encodes in blocks of 12 chars, so anything
                  // else is malformed input if ( ( start . length ( ) % 12 ) !=
                  // 0 ) return cipherText ; start = b64ToByte ( start ) ; while
                  // ( ( start . length ( ) % 8 ) != 0 ) start . append ( '\0' )
                  // ; } QCA : : Direction q = ( direction ) ? QCA : : Encode :
                  // QCA : : Decode ; QCA : : Cipher cipher ( m_type , QCA : :
                  // Cipher : : ECB , QCA : : Cipher : : NoPadding , q , m_key )
                  // ; QByteArray end = cipher . update ( QCA : : MemoryRegion (
                  // start ) ) . toByteArray ( ) ; end += cipher . final ( ) .
                  // toByteArray ( ) ; if ( ! cipher . ok ( ) ) return
                  // cipherText ; if ( direction ) { // Sanity check if ( ( end
                  // . length ( ) % 8 ) != 0 ) return cipherText ; end =
                  // byteToB64 ( end ) ; } return end ; }