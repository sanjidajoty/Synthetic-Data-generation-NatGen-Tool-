QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool q) {
QCA: : Initializer tag_value ;
  QByteArray server = cipherText;
  if (q) {
    for (; 0 != (server.length() % 8);) {
      server.append('   \ 0 ');
    }
  } else {
    server = b64ToByte(server);
    while (0 != (server.length() % 8))
      server.append('   \ 0 ');
  }
QCA: : Direction err = ( q ) ? QCA : : Encode : QCA : : Decode ;
QCA: : Cipher cipher ( m_type , QCA : : Cipher : : ECB , QCA : : Cipher : : NoPadding , err , m_key ) ;
  QByteArray pair = cipher.update(QCA : : MemoryRegion(server)).toByteArray();
  pair += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (q)
    pair = byteToB64(pair);
  return pair;
}