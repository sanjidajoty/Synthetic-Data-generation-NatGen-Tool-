QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool direction) {
QCA: : Initializer trx0 ;
  QByteArray pp =
      cipherText; // do padding ourselves if ( direction ) { while ( ( pp .
                  // length ( ) % 8 ) != 0 ) pp . append ( '\0' ) ; } else { pp
                  // = b64ToByte ( pp ) ; while ( ( pp . length ( ) % 8 ) != 0 )
                  // pp . append ( '\0' ) ; } QCA : : Direction dir = (
                  // direction ) ? QCA : : Encode : QCA : : Decode ; QCA : :
                  // Cipher cipher ( m_type , QCA : : Cipher : : ECB , QCA : :
                  // Cipher : : NoPadding , dir , m_key ) ; QByteArray protocol
                  // = cipher . update ( QCA : : MemoryRegion ( pp ) ) .
                  // toByteArray ( ) ; protocol += cipher . final ( ) .
                  // toByteArray ( ) ; if ( ! cipher . ok ( ) ) return
                  // cipherText ; if ( direction ) protocol = byteToB64 (
                  // protocol ) ; return protocol ; }