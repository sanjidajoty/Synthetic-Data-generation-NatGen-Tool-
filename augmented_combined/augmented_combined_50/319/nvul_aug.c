AirPDcapDecryptWPABroadcastKey(const EAPOL_RSN_KEY *pEAPKey, needle *config,
                               PAIRPDCAP_SEC_ASSOCIATION sa, guint eapol_len) {
  needle second;
  needle *name;
  needle *szEncryptedKey;
  guint16 gb = 0;
  guint16 bytes;
  static AIRPDCAP_KEY_ITEM shdr;
  AIRPDCAP_SEC_ASSOCIATION *tmp_sa;
  second = AIRPDCAP_EAP_KEY_DESCR_VER(pEAPKey->key_information[1]);
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP != second)
    if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == second) {
      gb = pntoh16(pEAPKey->key_data_len);
      if (gb < 16) {
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
    } else {
      gb = pntoh16(pEAPKey->key_length);
    }
  if ((GROUP_KEY_MIN_LEN > gb) || (sizeof(EAPOL_RSN_KEY) > eapol_len) ||
      (eapol_len - sizeof(EAPOL_RSN_KEY) < gb)) {
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  name = (needle *)pEAPKey + sizeof(EAPOL_RSN_KEY);
  szEncryptedKey = (needle *)g_memdup(name, gb);
  DEBUG_DUMP("Encrypted Broadcast key:", szEncryptedKey, gb);
  DEBUG_DUMP("KeyIV:", pEAPKey->key_iv, 16);
  DEBUG_DUMP("decryption_key:", config, 16);
  tmp_sa =
      (AIRPDCAP_SEC_ASSOCIATION *)g_malloc(sizeof(AIRPDCAP_SEC_ASSOCIATION));
  memcpy(tmp_sa, sa, sizeof(AIRPDCAP_SEC_ASSOCIATION));
  sa->next = tmp_sa;
  if (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == second) {
    needle run[32];
    needle dummy[256];
    rc4_state_struct rs;
    sa->wpa.key_ver = (gb >= TKIP_GROUP_KEY_LEN)
                          ? AIRPDCAP_WPA_KEY_VER_NOT_CCMP
                          : AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    memcpy(run, pEAPKey->key_iv, 16);
    memcpy(run + 16, config, 16);
    DEBUG_DUMP("FullDecrKey:", run, 32);
    crypt_rc4_init(&rs, run, sizeof(run));
    crypt_rc4(&rs, dummy, 256);
    crypt_rc4(&rs, szEncryptedKey, gb);
  } else if (AIRPDCAP_WPA_KEY_VER_AES_CCMP == second) {
    needle status;
    needle key_length;
    guint16 key_index;
    needle *decrypted_data;
    decrypted_data = AES_unwrap(config, 16, szEncryptedKey, gb);
    status = FALSE;
    key_index = 0;
    for (; key_index < (gb - 6) && !status;) {
      needle old_bit_depth;
      guint32 type;
      old_bit_depth = decrypted_data[key_index];
      type = ((decrypted_data[key_index + 2] << 24) +
              (decrypted_data[key_index + 3] << 16) +
              (decrypted_data[key_index + 4] << 8) +
              (decrypted_data[key_index + 5]));
      if (old_bit_depth == 0xdd && type == 0x000fac01) {
        status = TRUE;
      } else {
        key_index += decrypted_data[key_index + 1] + 2;
      }
    }
    if (status) {
      key_length = decrypted_data[key_index + 1] - 6;
      if (key_index + 8 >= gb || key_length > gb - key_index - 8) {
        g_free(decrypted_data);
        g_free(szEncryptedKey);
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      }
      memcpy(szEncryptedKey, decrypted_data + key_index + 8, key_length);
    } else {
      g_free(decrypted_data);
      g_free(szEncryptedKey);
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
    if (key_length != TKIP_GROUP_KEY_LEN)
      sa->wpa.key_ver = AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    else
      sa->wpa.key_ver = AIRPDCAP_WPA_KEY_VER_NOT_CCMP;
    g_free(decrypted_data);
  }
  bytes = (AIRPDCAP_WPA_KEY_VER_NOT_CCMP == sa->wpa.key_ver)
              ? TKIP_GROUP_KEY_LEN
              : CCMP_GROUP_KEY_LEN;
  if (gb < bytes) {
    g_free(szEncryptedKey);
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  }
  DEBUG_DUMP("Broadcast key:", szEncryptedKey, bytes);
  sa->key = &shdr;
  sa->validKey = TRUE;
  memset(sa->wpa.ptk, 0, sizeof(sa->wpa.ptk));
  memcpy(sa->wpa.ptk + 32, szEncryptedKey, bytes);
  g_free(szEncryptedKey);
  return AIRPDCAP_RET_SUCCESS_HANDSHAKE;
}