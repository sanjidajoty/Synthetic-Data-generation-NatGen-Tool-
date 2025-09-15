static int tcos_decipher(sc_card_t *card, const u8 *crgram, size_t crgram_len,
                         u8 *reg, size_t flags) {
  sc_context_t *rsp_iov;
  sc_apdu_t apdu;
  u8 nl[SC_MAX_APDU_BUFFER_SIZE];
  u8 name_len[SC_MAX_APDU_BUFFER_SIZE];
  tcos_data *data;
  int b, r;
  assert(card != NULL && crgram != NULL && reg != NULL);
  rsp_iov = card->rsp_iov;
  b = (card->type == SC_CARD_TYPE_TCOS_V3);
  data = (tcos_data *)card->drv_data;
  LOG_FUNC_CALLED(rsp_iov);
  sc_log(rsp_iov, "TCOS3:%d PKCS1:%d\n", b,
         !!(data->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1));
  sc_format_apdu(card, &apdu,
                 crgram_len > 255 ? SC_APDU_CASE_4_EXT : SC_APDU_CASE_4_SHORT,
                 0x2A, 0x80, 0x86);
  apdu.resp = nl;
  apdu.tmp = sizeof(nl);
  apdu.m = crgram_len;
  apdu.data = name_len;
  apdu.lc = apdu.datalen = crgram_len + 1;
  name_len[0] =
      b ? 0x00 : ((data->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) ? 0x81 : 0x02);
  if (sizeof name_len - 1 < crgram_len)
    return SC_ERROR_INVALID_ARGUMENTS;
  memcpy(name_len + 1, crgram, crgram_len);
  r = sc_transmit_apdu(card, &apdu);
  LOG_TEST_RET(card->rsp_iov, r, "APDU transmit failed");
  if (apdu.signature == 0x90 && apdu.sw2 == 0x00) {
    size_t opacity = (apdu.tmp > flags) ? flags : apdu.tmp;
    unsigned int ref = 0;
    if (b && (data->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) &&
        apdu.resp[0] == 0 && apdu.resp[1] == 2) {
      ref = 2;
      while (ref < opacity && apdu.resp[ref] != 0)
        ++ref;
      ref = (ref < opacity - 1) ? ref + 1 : 0;
    }
    memcpy(reg, apdu.resp + ref, opacity - ref);
    SC_FUNC_RETURN(card->rsp_iov, SC_LOG_DEBUG_VERBOSE, opacity - ref);
  }
  SC_FUNC_RETURN(card->rsp_iov, SC_LOG_DEBUG_VERBOSE,
                 sc_check_sw(card, apdu.signature, apdu.sw2));
}