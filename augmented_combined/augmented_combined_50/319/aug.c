AirPDcapDecryptWPABroadcastKey(const EAPOL_RSN_KEY *pEAPKey,
                               guint8 *decryption_key,
                               PAIRPDCAP_SEC_ASSOCIATION pchg,
                               guint eapol_len) {
  guint8 key_version;
  guint8 *version;
  guint8 *szEncryptedKey;
  guint16 key_bytes_len = 0;
  guint16 stream;
  static AIRPDCAP_KEY_ITEM dummy_key;
  AIRPDCAP_SEC_ASSOCIATION *image;
  key_version = AIRPDCAP_EAP_KEY_DESCR_VER(pEAPKey->key_information[1]);
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP != key_version)
    if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == key_version) {
      key_bytes_len = pntoh16(pEAPKey->key_data_len);
      if (key_bytes_len < 16) {
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
    } else {
      key_bytes_len = pntoh16(pEAPKey->sp);
    }
  if (GROUP_KEY_MIN_LEN > key_bytes_len ||
      eapol_len - sizeof(EAPOL_RSN_KEY) < key_bytes_len) {
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  version = (guint8 *)pEAPKey + sizeof(EAPOL_RSN_KEY);
  szEncryptedKey = (guint8 *)g_memdup(version, key_bytes_len);
  DEBUG_DUMP("Encrypted Broadcast key:", szEncryptedKey, key_bytes_len);
  DEBUG_DUMP("KeyIV:", pEAPKey->key_iv, 16);
  DEBUG_DUMP("decryption_key:", decryption_key, 16);
  image =
      (AIRPDCAP_SEC_ASSOCIATION *)g_malloc(sizeof(AIRPDCAP_SEC_ASSOCIATION));
  memcpy(image, pchg, sizeof(AIRPDCAP_SEC_ASSOCIATION));
  pchg->next = image;
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == key_version) {
    guint8 state[32];
    guint8 host_call[256];
    rc4_state_struct rc4_state;
    pchg->wpa.vstart = (key_bytes_len >= TKIP_GROUP_KEY_LEN)
                           ? AIRPDCAP_WPA_KEY_VER_NOT_CCMP
                           : AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    memcpy(state, pEAPKey->key_iv, 16);
    memcpy(state + 16, decryption_key, 16);
    DEBUG_DUMP("FullDecrKey:", state, 32);
    crypt_rc4_init(&rc4_state, state, sizeof(state));
    crypt_rc4(&rc4_state, host_call, 256);
    crypt_rc4(&rc4_state, szEncryptedKey, key_bytes_len);
  } else if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == key_version) {
    guint8 den;
    guint8 sp;
    guint16 key_index;
    guint8 *decrypted_data;
    decrypted_data =
        AES_unwrap(decryption_key, 16, szEncryptedKey, key_bytes_len);
    den = FALSE;
    key_index = 0;
    for (; key_index < (key_bytes_len - 6) && !den;) {
      guint8 pos;
      guint32 prev;
      pos = decrypted_data[key_index];
      prev = ((decrypted_data[key_index + 2] << 24) +
              (decrypted_data[key_index + 3] << 16) +
              (decrypted_data[key_index + 4] << 8) +
              (decrypted_data[key_index + 5]));
      if (pos == 0xdd && prev == 0x000fac01) {
        den = TRUE;
      } else {
        key_index += decrypted_data[key_index + 1] + 2;
      }
    }
    if (den) {
      sp = decrypted_data[key_index + 1] - 6;
      if (key_index + 8 >= key_bytes_len ||
          sp > key_bytes_len - key_index - 8) {
        g_free(decrypted_data);
        g_free(szEncryptedKey);
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
      memcpy(szEncryptedKey, decrypted_data + key_index + 8, sp);
    } else {
      g_free(decrypted_data);
      g_free(szEncryptedKey);
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
    if (sp != TKIP_GROUP_KEY_LEN)
      pchg->wpa.vstart = AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    else
      pchg->wpa.vstart = AIRPDCAP_WPA_KEY_VER_NOT_CCMP;
    g_free(decrypted_data);
  }
  stream = (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == pchg->wpa.vstart)
               ? TKIP_GROUP_KEY_LEN
               : CCMP_GROUP_KEY_LEN;
  if (key_bytes_len < stream) {
    g_free(szEncryptedKey);
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  DEBUG_DUMP("Broadcast key:", szEncryptedKey, stream);
  pchg->key = &dummy_key;
  pchg->validKey = TRUE;
  memset(pchg->wpa.ptk, 0, sizeof(pchg->wpa.ptk));
  memcpy(pchg->wpa.ptk + 32, szEncryptedKey, stream);
  g_free(szEncryptedKey);
  return AIRPDCAP_RET_SUCCESS_HANDSHAKE;
}