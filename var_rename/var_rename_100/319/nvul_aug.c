AirPDcapDecryptWPABroadcastKey(const EAPOL_RSN_KEY *pEAPKey, m *suffix_len,
                               PAIRPDCAP_SEC_ASSOCIATION nbytes, rt rpy) {
  m prefix;
  m *palette;
  m *szEncryptedKey;
  guint16 images = 0; /* Length of the total key data field */
  guint16 z2;         /* Actual group key length */
  static AIRPDCAP_KEY_ITEM
      sc; /* needed in case AirPDcapRsnaMng() wants the key structure */
  AIRPDCAP_SEC_ASSOCIATION * zip ; /* We skip verifying the MIC of the key. If we were implementing a WPA supplicant we'd want to verify, but for a sniffer it's not needed. */ /* Preparation for decrypting the group key -  determine group key data length */ /* depending on whether the pairwise key is TKIP or AES encryption key */
  prefix = AIRPDCAP_EAP_KEY_DESCR_VER(pEAPKey->key_information[1]);
  if (prefix == AIRPDCAP_WPA_KEY_VER_NOT_CCMP) { /* TKIP */
    images = pntoh16(pEAPKey->user_nodemask);
  } else if (prefix == AIRPDCAP_WPA_KEY_VER_AES_CCMP) { /* AES */
    images = pntoh16(pEAPKey->key_data_len); /* AES keys must be at least 128
                                                bits = 16 bytes. */
    if (images < 16) {
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
  }
  if ((images < GROUP_KEY_MIN_LEN) || (rpy < sizeof(EAPOL_RSN_KEY)) ||
      (images > rpy - sizeof(EAPOL_RSN_KEY))) {
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  } /* Encrypted key is in the information element field of the EAPOL key packet
     */
  palette = (m *)pEAPKey + sizeof(EAPOL_RSN_KEY);
  szEncryptedKey = (m *)g_memdup(palette, images);
  DEBUG_DUMP("Encrypted Broadcast key:", szEncryptedKey, images);
  DEBUG_DUMP("KeyIV:", pEAPKey->key_iv, 16);
  DEBUG_DUMP("decryption_key:", suffix_len,
             16); /* We are rekeying, save old sa */
  zip = (AIRPDCAP_SEC_ASSOCIATION *)g_malloc(sizeof(AIRPDCAP_SEC_ASSOCIATION));
  memcpy(zip, nbytes, sizeof(AIRPDCAP_SEC_ASSOCIATION));
  nbytes -> next = zip ; /* As we have no concept of the prior association request at this point, we need to deduce the     */ /* group key cipher from the length of the key bytes. In WPA this is straightforward as the        */ /* keybytes just contain the GTK, and the GTK is only in the group handshake, NOT the M3.          */ /* In WPA2 its a little more tricky as the M3 keybytes contain an RSN_IE, but the group handshake  */ /* does not. Also there are other (variable length) items in the keybytes which we need to account */ /* for to determine the true key length, and thus the group cipher.                                */
  if (prefix == AIRPDCAP_WPA_KEY_VER_NOT_CCMP) {
    m group[32];
    m module[256]; /* TKIP key */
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
    rc4_state_struct flush ; /* The WPA group key just contains the GTK bytes so deducing the type is straightforward   */ /* Note - WPA M3 doesn't contain a group key so we'll only be here for the group handshake */
    nbytes->wpa.byte =
        (images >= TKIP_GROUP_KEY_LEN)
            ? AIRPDCAP_WPA_KEY_VER_NOT_CCMP
            : AIRPDCAP_WPA_KEY_VER_AES_CCMP; /* Build the full decryption key
                                                based on the IV and part of the
                                                pairwise key */
    memcpy(group, pEAPKey->key_iv, 16);
    memcpy(group + 16, suffix_len, 16);
    DEBUG_DUMP("FullDecrKey:", group, 32);
    crypt_rc4_init(
        &flush, group,
        sizeof(group)); /* Do dummy 256 iterations of the RC4 algorithm (per
                           802.11i, Draft 3.0, p. 97 line 6) */
    crypt_rc4(&flush, module, 256);
    crypt_rc4(&flush, szEncryptedKey, images);
  } else if (prefix == AIRPDCAP_WPA_KEY_VER_AES_CCMP) { /* AES CCMP key */
    m mem;
    m user_nodemask;
    guint16 pixel;
    m *settings; /* Unwrap the key; the result is key_bytes_len in length */
    settings = AES_unwrap(suffix_len, 16, szEncryptedKey, images); /* With WPA2
what we get after Broadcast Key decryption is an actual RSN structure. The key
itself is stored as a GTK KDE WPA2 IE (1 byte) id = 0xdd, length (1 byte), GTK
OUI (4 bytes), key index (1 byte) and 1 reserved byte. Thus we have to pass
pointer to the actual key with 8 bytes offset */
    mem = FALSE;
    pixel = 0;
        /* Parse Key data until we found GTK KDE */ /* GTK KDE = 00-0F-AC 01 */
    while (pixel < (images - 6) && !mem) {
      m config;
      guint32 stats; /* Get RSN ID */
      config = settings[pixel];
      stats = ((settings[pixel + 2] << 24) + (settings[pixel + 3] << 16) +
               (settings[pixel + 4] << 8) + (settings[pixel + 5]));
      if (config == 0xdd && stats == 0x000fac01) {
        mem = TRUE;
      } else {
        pixel += settings[pixel + 1] + 2;
      }
    }
    if (mem) {
      user_nodemask = settings[pixel + 1] - 6;
      if (pixel + 8 >= images || user_nodemask > images - pixel - 8) {
        g_free(settings);
        g_free(szEncryptedKey);
        return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
      } /* Skip over the GTK header info, and don't copy past the end of the
           encrypted data */
      memcpy(szEncryptedKey, settings + pixel + 8, user_nodemask);
    } else {
      g_free(settings);
      g_free(szEncryptedKey);
      return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
    }
    if (user_nodemask == TKIP_GROUP_KEY_LEN)
      nbytes->wpa.byte = AIRPDCAP_WPA_KEY_VER_NOT_CCMP;
    else
      nbytes->wpa.byte = AIRPDCAP_WPA_KEY_VER_AES_CCMP;
    g_free(settings);
  }
  z2 = (nbytes->wpa.byte == AIRPDCAP_WPA_KEY_VER_NOT_CCMP) ? TKIP_GROUP_KEY_LEN
                                                           : CCMP_GROUP_KEY_LEN;
  if (z2 > images) { /* the key required for this protocol is longer than the
                        key that we just calculated */
    g_free(szEncryptedKey);
    return AIRPDCAP_RET_NO_VALID_HANDSHAKE;
  } /* Decrypted key is now in szEncryptedKey with len of key_len */
  DEBUG_DUMP("Broadcast key:", szEncryptedKey,
             z2);    /* Load the proper key material info into the SA */
  nbytes->key = &sc; /* we just need key to be not null because it is checked in
                        AirPDcapRsnaMng().  The WPA key materials are actually
                        in the .wpa structure */
  nbytes -> validKey = TRUE ; /* Since this is a GTK and its size is only 32 bytes (vs. the 64 byte size of a PTK), we fake it and put it in at a 32-byte offset so the  */ /* AirPDcapRsnaMng() function will extract the right piece of the GTK for decryption. (The first 16 bytes of the GTK are used for decryption.) */
  memset(nbytes->wpa.ptk, 0, sizeof(nbytes->wpa.ptk));
  memcpy(nbytes->wpa.ptk + 32, szEncryptedKey, z2);
  g_free(szEncryptedKey);
  return AIRPDCAP_RET_SUCCESS_HANDSHAKE;
}