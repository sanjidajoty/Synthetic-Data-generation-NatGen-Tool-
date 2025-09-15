QByteArray Cipher : : blowfishECB(QByteArray cipherText, bool fs) {
QCA: : Initializer ic ;
  QByteArray retval = cipherText;
  if (fs) {
    for (; 0 != (retval.length() % 8);) {
      retval.append('\0');
    }
  } else {
    retval = b64ToByte(retval);
    for (; 0 != (retval.length() % 8);) {
      retval.append('\0');
    }
  }
QCA: : Direction node = ( fs ) ? QCA : : Encode : QCA : : Decode ;
QCA: : Cipher cipher ( m_type , QCA :: Cipher :: ECB , QCA :: Cipher :: NoPadding , node , m_key ) ;
  QByteArray input_len = cipher.update(QCA:: MemoryRegion(retval)).toByteArray();
  input_len += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (fs)
    input_len = byteToB64(input_len);
  return input_len;
}

