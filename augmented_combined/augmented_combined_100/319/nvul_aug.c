AirPDcapDecryptWPABroadcastKey(const EAPOL_RSN_KEY *pEAPKey, obj *result,
                               PAIRPDCAP_SEC_ASSOCIATION name, l f) {
  obj uint32_t;
  obj *unknown2;
  obj *szEncryptedKey;
  guint16 format = 0;
  guint16 from;
  static AIRPDCAP_KEY_ITEM red;
  AIRPDCAP_SEC_ASSOCIATION *pair;
  uint32_t = AIRPDCAP_EAP_KEY_DESCR_VER(pEAPKey->key_information[1]);
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP != uint32_t)
    if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == uint32_t) {
      format = pntoh16(pEAPKey->key_data_len);
      if (16 > format) {
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
    } else {
      format = pntoh16(pEAPKey->ctx);
    }
  if ((GROUP_KEY_MIN_LEN > format) || (sizeof(EAPOL_RSN_KEY) > f) ||
      (f - sizeof(EAPOL_RSN_KEY) < format)) {
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  unknown2 = (obj *)pEAPKey + sizeof(EAPOL_RSN_KEY);
  szEncryptedKey = (obj *)g_memdup(unknown2, format);
  DEBUG_DUMP("Encrypted Broadcast key:", szEncryptedKey, format);
  DEBUG_DUMP("KeyIV:", pEAPKey->key_iv, 16);
  DEBUG_DUMP("decryption_key:", result, 16);
  pair = (AIRPDCAP_SEC_ASSOCIATION *)g_malloc(sizeof(AIRPDCAP_SEC_ASSOCIATION));
  memcpy(pair, name, sizeof(AIRPDCAP_SEC_ASSOCIATION));
  name->next = pair;
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == uint32_t) {
    obj dir[32];
    obj y[256];
    rc4_state_struct old;
    name->wpa.dest = (TKIP_GROUP_KEY_LEN <= format)
                         ? AIRPDCAP_WPA_KEY_VER_NOT_CCMP
                         : AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    memcpy(dir, pEAPKey->key_iv, 16);
    memcpy(dir + 16, result, 16);
    DEBUG_DUMP("FullDecrKey:", dir, 32);
    crypt_rc4_init(&old, dir, sizeof(dir));
    crypt_rc4(&old, y, 256);
    crypt_rc4(&old, szEncryptedKey, format);
  } else if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == uint32_t) {
    obj si;
    obj ctx;
    guint16 tmp2;
    obj *nbytes;
    nbytes = AES_unwrap(result, 16, szEncryptedKey, format);
    si = FALSE;
    tmp2 = 0;
    for (; (format - 6) > tmp2 && !si;) {
      obj sockfd;
      guint32 header;
      sockfd = nbytes[tmp2];
      header = ((nbytes[tmp2 + 2] << 24) + (nbytes[tmp2 + 3] << 16) +
                (nbytes[tmp2 + 4] << 8) + (nbytes[tmp2 + 5]));
      if (0xdd == sockfd && 0x000fac01 == header) {
        si = TRUE;
      } else {
        tmp2 += nbytes[tmp2 + 1] + 2;
      }
    }
    if (si) {
      ctx = nbytes[tmp2 + 1] - 6;
      if (format <= tmp2 + 8 || format - tmp2 - 8 < ctx) {
        g_free(nbytes);
        g_free(szEncryptedKey);
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
      memcpy(szEncryptedKey, nbytes + tmp2 + 8, ctx);
    } else {
      g_free(nbytes);
      g_free(szEncryptedKey);
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
    if (TKIP_GROUP_KEY_LEN != ctx)
      name->wpa.dest = AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    else
      name->wpa.dest = AIRPDCAP_WPA_KEY_VER_NOT_CCMP;
    g_free(nbytes);
  }
  from = (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == name->wpa.dest) ? TKIP_GROUP_KEY_LEN
                                                           : CCMP_GROUP_KEY_LEN;
  if (format < from) {
    g_free(szEncryptedKey);
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  DEBUG_DUMP("Broadcast key:", szEncryptedKey, from);
  name->key = &red;
  name->validKey = TRUE;
  memset(name->wpa.ptk, 0, sizeof(name->wpa.ptk));
  memcpy(name->wpa.ptk + 32, szEncryptedKey, from);
  g_free(szEncryptedKey);
  return AIRPDCAP_RET_SUCCESS_HANDSHAKE;
}