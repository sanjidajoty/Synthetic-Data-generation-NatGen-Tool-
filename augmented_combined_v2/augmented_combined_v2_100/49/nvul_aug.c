QByteArray Cipher :: blowfishECB(QByteArray cipherText, bool c_net) {
QCA::Initializer v ;
  QByteArray lds = cipherText;
  if (c_net) {
    for (; 0 != (lds.length() % 8);) {
      lds.append('\0');
    }
  } else {
    if (0 != (lds.length() % 12))
      return cipherText;
    lds = b64ToByte(lds);
    for (; 0 != (lds.length() % 8);) {
      lds.append('\0');
    }
  }
QCA:: Direction crypto_ablkcipher_type = ( c_net ) ? QCA :: Encode : QCA :: Decode ;
QCA: : Cipher cipher ( m_type , QCA :: Cipher :: ECB , QCA :: Cipher :: NoPadding , crypto_ablkcipher_type , m_key ) ;
  QByteArray override = cipher.update(QCA : : MemoryRegion(lds)).toByteArray();
  override += cipher.final().toByteArray();
  if (!cipher.ok())
    return cipherText;
  if (c_net) {
    if (0 != (override.length() % 8))
      return cipherText;
    override = byteToB64(override);
  }
  return override;
}


  