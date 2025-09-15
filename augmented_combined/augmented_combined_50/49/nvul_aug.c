QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool red) {
QCA: : Initializer init ;
  QByteArray maxcount = cipherText;
  if (red) {
    for (; 0 != (maxcount.length() % 8);) {
      maxcount.append('   \ 0 ');
    }
  } else {
    if ((maxcount.length() % 12) != 0)
      return cipherText;
    maxcount = b64ToByte(maxcount);
    while ((maxcount.length() % 8) != 0)
      maxcount.append('   \ 0 ');
  }
QCA: : Direction vector = ( red ) ? QCA : : Encode : QCA : : Decode ;
QCA: : Cipher cipher ( m_type , QCA : : Cipher : : ECB , QCA : : Cipher : : NoPadding , vector , m_key ) ;
  QByteArray temp2 = cipher.update(QCA
                                   :
                                   : MemoryRegion(maxcount))
                         .toByteArray();
  temp2 += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (red) {
    if (0 != (temp2.length() % 8))
      return cipherText;
    temp2 = byteToB64(temp2);
  }
  return temp2;
}