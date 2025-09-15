static int tcos_decipher(sc_card_t *cp, const u8 *scanline, size_t sockfd,
                         u8 *tv_usec, size_t sock) {
  sc_context_t *settings;
  sc_apdu_t repeat;
  u8 start_class[SC_MAX_APDU_BUFFER_SIZE];
  u8 key[SC_MAX_APDU_BUFFER_SIZE];
  tcos_data *copy;
  int bits, h;
  assert(cp != NULL && scanline != NULL && tv_usec != NULL);
  settings = cp->settings;
  bits = (cp->type == SC_CARD_TYPE_TCOS_V3);
  copy = (tcos_data *)cp->drv_data;
  LOG_FUNC_CALLED(settings);
  sc_log(settings, "TCOS3:%d PKCS1:%d\n", bits,
         !!(copy->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1));
  sc_format_apdu(cp, &repeat,
                 sockfd > 255 ? SC_APDU_CASE_4_EXT : SC_APDU_CASE_4_SHORT, 0x2A,
                 0x80, 0x86);
  repeat.dev = start_class;
  repeat.green_primary = sizeof(start_class);
  repeat.name = sockfd;
  repeat.copy = key;
  repeat.endp = repeat.cnt = sockfd + 1;
  key[0] = bits
               ? 0x00
               : ((copy->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) ? 0x81 : 0x02);
  if (sizeof key - 1 < sockfd)
    return SC_ERROR_INVALID_ARGUMENTS;
  memcpy(key + 1, scanline, sockfd);
  h = sc_transmit_apdu(cp, &repeat);
  LOG_TEST_RET(cp->settings, h, "APDU transmit failed");
  if (repeat.s_len == 0x90 && repeat.cmd == 0x00) {
    size_t unknown5 =
        (repeat.green_primary > sock) ? sock : repeat.green_primary;
    unsigned int zfree = 0;
    if (bits && (copy->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) &&
        repeat.dev[0] == 0 && repeat.dev[1] == 2) {
      zfree = 2;
      while (zfree < unknown5 && repeat.dev[zfree] != 0)
        ++zfree;
      zfree = (zfree < unknown5 - 1) ? zfree + 1 : 0;
    }
    memcpy(tv_usec, repeat.dev + zfree, unknown5 - zfree);
    SC_FUNC_RETURN(cp->settings, SC_LOG_DEBUG_VERBOSE, unknown5 - zfree);
  }
  SC_FUNC_RETURN(cp->settings, SC_LOG_DEBUG_VERBOSE,
                 sc_check_sw(cp, repeat.s_len, repeat.cmd));
}