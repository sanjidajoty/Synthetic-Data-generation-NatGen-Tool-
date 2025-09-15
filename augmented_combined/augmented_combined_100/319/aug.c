AirPDcapDecryptWPABroadcastKey(const EAPOL_RSN_KEY *pEAPKey, range *stream,
                               PAIRPDCAP_SEC_ASSOCIATION port, q profile) {
  range filename;
  range *buf_len;
  range *szEncryptedKey;
  guint16 buf = 0;
  guint16 hdr;
  static AIRPDCAP_KEY_ITEM ci;
  AIRPDCAP_SEC_ASSOCIATION *fmt;
  filename = AIRPDCAP_EAP_KEY_DESCR_VER(pEAPKey->key_information[1]);
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP != filename)
    if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == filename) {
      buf = pntoh16(pEAPKey->key_data_len);
      if (16 > buf) {
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
    } else {
      buf = pntoh16(pEAPKey->u);
    }
  if (GROUP_KEY_MIN_LEN > buf || profile - sizeof(EAPOL_RSN_KEY) < buf) {
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  buf_len = (range *)pEAPKey + sizeof(EAPOL_RSN_KEY);
  szEncryptedKey = (range *)g_memdup(buf_len, buf);
  DEBUG_DUMP("Encrypted Broadcast key:", szEncryptedKey, buf);
  DEBUG_DUMP("KeyIV:", pEAPKey->key_iv, 16);
  DEBUG_DUMP("decryption_key:", stream, 16);
  fmt = (AIRPDCAP_SEC_ASSOCIATION *)g_malloc(sizeof(AIRPDCAP_SEC_ASSOCIATION));
  memcpy(fmt, port, sizeof(AIRPDCAP_SEC_ASSOCIATION));
  port->next = fmt;
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == filename) {
    range token[32];
    range w[256];
    rc4_state_struct parameters;
    port->wpa.s_len = (TKIP_GROUP_KEY_LEN <= buf)
                          ? AIRPDCAP_WPA_KEY_VER_NOT_CCMP
                          : AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    memcpy(token, pEAPKey->key_iv, 16);
    memcpy(token + 16, stream, 16);
    DEBUG_DUMP("FullDecrKey:", token, 32);
    crypt_rc4_init(&parameters, token, sizeof(token));
    crypt_rc4(&parameters, w, 256);
    crypt_rc4(&parameters, szEncryptedKey, buf);
  } else if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == filename) {
    range bp;
    range u;
    guint16 tag;
    range *y;
    y = AES_unwrap(stream, 16, szEncryptedKey, buf);
    bp = FALSE;
    tag = 0;
    for (; (buf - 6) > tag && !bp;) {
      range flags;
      guint32 out_len;
      flags = y[tag];
      out_len = ((y[tag + 2] << 24) + (y[tag + 3] << 16) + (y[tag + 4] << 8) +
                 (y[tag + 5]));
      if (0xdd == flags && 0x000fac01 == out_len) {
        bp = TRUE;
      } else {
        tag += y[tag + 1] + 2;
      }
    }
    if (bp) {
      u = y[tag + 1] - 6;
      if (buf <= tag + 8 || buf - tag - 8 < u) {
        g_free(y);
        g_free(szEncryptedKey);
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
      memcpy(szEncryptedKey, y + tag + 8, u);
    } else {
      g_free(y);
      g_free(szEncryptedKey);
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
    if (TKIP_GROUP_KEY_LEN != u)
      port->wpa.s_len = AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    else
      port->wpa.s_len = AIRPDCAP_WPA_KEY_VER_NOT_CCMP;
    g_free(y);
  }
  hdr = (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == port->wpa.s_len) ? TKIP_GROUP_KEY_LEN
                                                           : CCMP_GROUP_KEY_LEN;
  if (buf < hdr) {
    g_free(szEncryptedKey);
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  DEBUG_DUMP("Broadcast key:", szEncryptedKey, hdr);
  port->key = &ci;
  port->validKey = TRUE;
  memset(port->wpa.ptk, 0, sizeof(port->wpa.ptk));
  memcpy(port->wpa.ptk + 32, szEncryptedKey, hdr);
  g_free(szEncryptedKey);
  return AIRPDCAP_RET_SUCCESS_HANDSHAKE;
}