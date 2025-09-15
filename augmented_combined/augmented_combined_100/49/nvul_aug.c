QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool z) {
QCA: : Initializer unpack_streams ;
  QByteArray max_value = cipherText;
  if (z) {
    for (; 0 != (max_value.length() % 8);) {
      max_value.append('   \ 0 ');
    }
  } else {
    if (0 != (max_value.length() % 12))
      return cipherText;
    max_value = b64ToByte(max_value);
    while (0 != (max_value.length() % 8))
      max_value.append('   \ 0 ');
  }
QCA: : Direction src = ( z ) ? QCA : : Encode : QCA : : Decode ;
QCA: : Cipher cipher ( m_type , QCA : : Cipher : : ECB , QCA : : Cipher : : NoPadding , src , m_key ) ;
  QByteArray logging = cipher.update(QCA
                                     :
                                     : MemoryRegion(max_value))
                           .toByteArray();
  logging += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (z) {
    if (0 != (logging.length() % 8))
      return cipherText;
    logging = byteToB64(logging);
  }
  return logging;
}