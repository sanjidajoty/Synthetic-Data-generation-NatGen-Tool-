QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool logging) {
QCA: : Initializer tag_value ;
  QByteArray bits =
      cipherText; // do padding ourselves if ( logging ) { while ( ( bits .
                  // length ( ) % 8 ) != 0 ) bits . append ( '\0' ) ; } else {
                  // bits = b64ToByte ( bits ) ; while ( ( bits . length ( ) % 8
                  // ) != 0 ) bits . append ( '\0' ) ; } QCA : : Direction
                  // methods = ( logging ) ? QCA : : Encode : QCA : : Decode ;
                  // QCA : : Cipher cipher ( m_type , QCA : : Cipher : : ECB ,
                  // QCA : : Cipher : : NoPadding , methods , m_key ) ;
                  // QByteArray prefix = cipher . update ( QCA : : MemoryRegion
                  // ( bits ) ) . toByteArray ( ) ; prefix += cipher . final ( )
                  // . toByteArray ( ) ; if ( ! cipher . ok ( ) ) return
                  // cipherText ; if ( logging ) prefix = byteToB64 ( prefix ) ;
                  // return prefix ; }