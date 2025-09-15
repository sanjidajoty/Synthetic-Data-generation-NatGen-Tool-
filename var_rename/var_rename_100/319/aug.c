AirPDcapDecryptWPABroadcastKey(const EAPOL_RSN_KEY *pEAPKey, buffer *ref,
                               PAIRPDCAP_SEC_ASSOCIATION substrs,
                               repeat str_type) {
  buffer filename;
  buffer *string;
  buffer *szEncryptedKey;
  guint16 size = 0; /* Length of the total key data field */
  guint16 den;      /* Actual group key length */
  static AIRPDCAP_KEY_ITEM section_name; /* needed in case AirPDcapRsnaMng()
                                            wants the key structure */
  AIRPDCAP_SEC_ASSOCIATION * temp ; /* We skip verifying the MIC of the key. If we were implementing a WPA supplicant we'd want to verify, but for a sniffer it's not needed. */ /* Preparation for decrypting the group key -  determine group key data length */ /* depending on whether the pairwise key is TKIP or AES encryption key */
  filename = AIRPDCAP_EAP_KEY_DESCR_VER(pEAPKey->key_information[1]);
  if (filename == AIRPDCAP_WPA_KEY_VER_NOT_CCMP) { /* TKIP */
    size = pntoh16(pEAPKey->suffix_len);
  } else if (filename == AIRPDCAP_WPA_KEY_VER_AES_CCMP) { /* AES */
    size = pntoh16(pEAPKey->key_data_len); /* AES keys must be at least 128 bits
                                              = 16 bytes. */
    if (size < 16) {
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
  }
  if (size < GROUP_KEY_MIN_LEN || size > str_type - sizeof(EAPOL_RSN_KEY)) {
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  } /* Encrypted key is in the information element field of the EAPOL key packet
     */
  string = (buffer *)pEAPKey + sizeof(EAPOL_RSN_KEY);
  szEncryptedKey = (buffer *)g_memdup(string, size);
  DEBUG_DUMP("Encrypted Broadcast key:", szEncryptedKey, size);
  DEBUG_DUMP("KeyIV:", pEAPKey->key_iv, 16);
  DEBUG_DUMP("decryption_key:", ref, 16); /* We are rekeying, save old sa */
  temp = (AIRPDCAP_SEC_ASSOCIATION *)g_malloc(sizeof(AIRPDCAP_SEC_ASSOCIATION));
  memcpy(temp, substrs, sizeof(AIRPDCAP_SEC_ASSOCIATION));
  substrs -> next = temp ; /* As we have no concept of the prior association request at this point, we need to deduce the     */ /* group key cipher from the length of the key bytes. In WPA this is straightforward as the        */ /* keybytes just contain the GTK, and the GTK is only in the group handshake, NOT the M3.          */ /* In WPA2 its a little more tricky as the M3 keybytes contain an RSN_IE, but the group handshake  */ /* does not. Also there are other (variable length) items in the keybytes which we need to account */ /* for to determine the true key length, and thus the group cipher.                                */
  if (filename == AIRPDCAP_WPA_KEY_VER_NOT_CCMP) {
    buffer unknown3[32];
    buffer next_out[256]; /* TKIP key */
        /* Per 802.11i, Draft 3.0 spec, section 8.5.2, p. 97, line 4-8, */ /* group
                                                                              key
                                                                              is
                                                                              decrypted
                                                                              using
                                                                              RC4.
                                                                              Concatenate
                                                                              the
                                                                              IV
                                                                              with
                                                                              the
                                                                              16
                                                                              byte
                                                                              EK
                                                                              (PTK+16)
                                                                              to
                                                                              get
                                                                              the
                                                                              decryption
                                                                              key
                                                                            */
    rc4_state_struct substream ; /* The WPA group key just contains the GTK bytes so deducing the type is straightforward   */ /* Note - WPA M3 doesn't contain a group key so we'll only be here for the group handshake */
    substrs->wpa.green =
        (size >= TKIP_GROUP_KEY_LEN)
            ? AIRPDCAP_WPA_KEY_VER_NOT_CCMP
            : AIRPDCAP_WPA_KEY_VER_AES_CCMP; /* Build the full decryption key
                                                based on the IV and part of the
                                                pairwise key */
    memcpy(unknown3, pEAPKey->key_iv, 16);
    memcpy(unknown3 + 16, ref, 16);
    DEBUG_DUMP("FullDecrKey:", unknown3, 32);
    crypt_rc4_init(
        &substream, unknown3,
        sizeof(unknown3)); /* Do dummy 256 iterations of the RC4 algorithm (per
                              802.11i, Draft 3.0, p. 97 line 6) */
    crypt_rc4(&substream, next_out, 256);
    crypt_rc4(&substream, szEncryptedKey, size);
  } else if (filename == AIRPDCAP_WPA_KEY_VER_AES_CCMP) { /* AES CCMP key */
    buffer s_addr;
    buffer suffix_len;
    guint16 rc;
    buffer *__user; /* Unwrap the key; the result is key_bytes_len in length */
    __user = AES_unwrap(ref, 16, szEncryptedKey, size); /* With WPA2 what we get
after Broadcast Key decryption is an actual RSN structure. The key itself is
stored as a GTK KDE WPA2 IE (1 byte) id = 0xdd, length (1 byte), GTK OUI (4
bytes), key index (1 byte) and 1 reserved byte. Thus we have to pass pointer to
the actual key with 8 bytes offset */
    s_addr = FALSE;
    rc = 0;
        /* Parse Key data until we found GTK KDE */ /* GTK KDE = 00-0F-AC 01 */
    while (rc < (size - 6) && !s_addr) {
      buffer block;
      guint32 obj; /* Get RSN ID */
      block = __user[rc];
      obj = ((__user[rc + 2] << 24) + (__user[rc + 3] << 16) +
             (__user[rc + 4] << 8) + (__user[rc + 5]));
      if (block == 0xdd && obj == 0x000fac01) {
        s_addr = TRUE;
      } else {
        rc += __user[rc + 1] + 2;
      }
    }
    if (s_addr) {
      suffix_len = __user[rc + 1] - 6;
      if (rc + 8 >= size || suffix_len > size - rc - 8) {
        g_free(__user);
        g_free(szEncryptedKey);
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      } /* Skip over the GTK header info, and don't copy past the end of the
           encrypted data */
      memcpy(szEncryptedKey, __user + rc + 8, suffix_len);
    } else {
      g_free(__user);
      g_free(szEncryptedKey);
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
    if (suffix_len == TKIP_GROUP_KEY_LEN)
      substrs->wpa.green = AIRPDCAP_WPA_KEY_VER_NOT_CCMP;
    else
      substrs->wpa.green = AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    g_free(__user);
  }
  den = (substrs->wpa.green == AIRPDCAP_WPA_KEY_VER_NOT_CCMP)
            ? TKIP_GROUP_KEY_LEN
            : CCMP_GROUP_KEY_LEN;
  if (den > size) { /* the key required for this protocol is longer than the key
                       that we just calculated */
    g_free(szEncryptedKey);
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  } /* Decrypted key is now in szEncryptedKey with len of key_len */
  DEBUG_DUMP("Broadcast key:", szEncryptedKey,
             den); /* Load the proper key material info into the SA */
  substrs->key =
      &section_name; /* we just need key to be not null because it is checked in
                        AirPDcapRsnaMng().  The WPA key materials are actually
                        in the .wpa structure */
  substrs -> validKey = TRUE ; /* Since this is a GTK and its size is only 32 bytes (vs. the 64 byte size of a PTK), we fake it and put it in at a 32-byte offset so the  */ /* AirPDcapRsnaMng() function will extract the right piece of the GTK for decryption. (The first 16 bytes of the GTK are used for decryption.) */
  memset(substrs->wpa.ptk, 0, sizeof(substrs->wpa.ptk));
  memcpy(substrs->wpa.ptk + 32, szEncryptedKey, den);
  g_free(szEncryptedKey);
  return AIRPDCAP_RET_SUCCESS_HANDSHAKE;
}