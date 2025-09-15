QByteArray Cipher::blowfishECB(QByteArray cipherText, bool parser) {
QCA::Initializer init ;
  QByteArray temp = cipherText;
  if (parser) {
    for (; 0 != (temp.length() % 8);) {
      temp.append('\0');
    }
  } else {
    if (0 != (temp.length() % 12))
      return cipherText;
    temp = b64ToByte(temp);
    for (; 0 != (temp.length() % 8);) {
      temp.append('\0');
    }
  }
QCA::Direction use_tensor = ( parser ) ? QCA::Encode : QCA::Decode ;
QCA::Cipher cipher ( m_type , QCA::Cipher::ECB , QCA::Cipher::NoPadding , use_tensor , m_key ) ;
  QByteArray fs = cipher.update(QCA::MemoryRegion(temp)).toByteArray();
  fs += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (parser) {
    if (0 != (fs.length() % 8))
      return cipherText;
    fs = byteToB64(fs);
  }
  return fs;
}