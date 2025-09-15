QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool sp) {
QCA: : Initializer ns ;
  QByteArray temp = cipherText;
  if (sp) {
    for (; 0 != (temp.length() % 8);) {
      temp.append('   \ 0 ');
    }
  } else {
    temp = b64ToByte(temp);
    while ((temp.length() % 8) != 0)
      temp.append('   \ 0 ');
  }
QCA: : Direction stride = ( sp ) ? QCA : : Encode : QCA : : Decode ;
QCA: : Cipher cipher ( m_type , QCA : : Cipher : : ECB , QCA : : Cipher : : NoPadding , stride , m_key ) ;
  QByteArray temp2 = cipher.update(QCA : : MemoryRegion(temp)).toByteArray();
  temp2 += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (sp)
    temp2 = byteToB64(temp2);
  return temp2;
}