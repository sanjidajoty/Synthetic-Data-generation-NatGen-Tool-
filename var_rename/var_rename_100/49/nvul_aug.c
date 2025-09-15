QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool prclyrno) {
QCA: : Initializer separate ;
  QByteArray read_property =
      cipherText; // do padding ourselves if ( prclyrno ) { while ( (
                  // read_property . length ( ) % 8 ) != 0 ) read_property .
                  // append ( '\0' ) ; } else { // ECB Blowfish encodes in
                  // blocks of 12 chars, so anything else is malformed input if
                  // ( ( read_property . length ( ) % 12 ) != 0 ) return
                  // cipherText ; read_property = b64ToByte ( read_property ) ;
                  // while ( ( read_property . length ( ) % 8 ) != 0 )
                  // read_property . append ( '\0' ) ; } QCA : : Direction tv =
                  // ( prclyrno ) ? QCA : : Encode : QCA : : Decode ; QCA : :
                  // Cipher cipher ( m_type , QCA : : Cipher : : ECB , QCA : :
                  // Cipher : : NoPadding , tv , m_key ) ; QByteArray resno =
                  // cipher . update ( QCA : : MemoryRegion ( read_property ) )
                  // . toByteArray ( ) ; resno += cipher . final ( ) .
                  // toByteArray ( ) ; if ( ! cipher . ok ( ) ) return
                  // cipherText ; if ( prclyrno ) { // Sanity check if ( ( resno
                  // . length ( ) % 8 ) != 0 ) return cipherText ; resno =
                  // byteToB64 ( resno ) ; } return resno ; }