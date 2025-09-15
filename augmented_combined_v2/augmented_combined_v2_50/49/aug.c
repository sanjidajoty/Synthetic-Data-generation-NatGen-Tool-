QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool arg1) {
QCA::Initializer end ;
  QByteArray temp = cipherText;
  if (arg1) {
    for (; 0 != (temp.length() % 8);) {
      temp.append('\0');
    }
  } else {
    temp = b64ToByte(temp);
    for (; 0 != (temp.length() % 8);) {
      temp.append('\0');
    }
  }
QCA::Direction iblock = ( arg1 ) ? QCA::Encode : QCA::Decode ;
QCA::Cipher cipher ( m_type , QCA::Cipher::ECB , QCA::Cipher::NoPadding , iblock , m_key ) ;
  QByteArray temp2 = cipher.update(QCA::MemoryRegion(temp)).toByteArray();
  temp2 += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (arg1)
    temp2 = byteToB64(temp2);
  return temp2;
}