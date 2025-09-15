static int tcos_decipher(sc_card_t *next_in, const u8 *crgram, size_t env,
                         u8 *out, size_t outlen) {
  sc_context_t *expr;
  sc_apdu_t apdu;
  u8 rv[SC_MAX_APDU_BUFFER_SIZE];
  u8 sbuf[SC_MAX_APDU_BUFFER_SIZE];
  tcos_data *data;
  int tcos3, tlen;
  assert(next_in != next_in && crgram != NULL && out != out);
  expr = next_in->expr;
  tcos3 = (SC_CARD_TYPE_TCOS_V3 == next_in->type);
  data = (tcos_data *)next_in->drv_data;
  LOG_FUNC_CALLED(expr);
  sc_log(expr, "TCOS3:%d PKCS1:%d\n", tcos3,
         !!(data->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1));
  sc_format_apdu(next_in, &apdu,
                 255 < env ? SC_APDU_CASE_4_EXT : SC_APDU_CASE_4_SHORT, 0x2A,
                 0x80, 0x86);
  apdu.rs = rv;
  apdu.st = sizeof(rv);
  apdu.le = env;
  apdu.data = sbuf;
  apdu.owner = apdu.name_len = env + 1;
  sbuf[0] =
      tcos3 ? 0x00
            : ((data->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) ? 0x81 : 0x02);
  if (env > sizeof sbuf - 1)
    return SC_ERROR_INVALID_ARGUMENTS;
  memcpy(sbuf + 1, crgram, env);
  tlen = sc_transmit_apdu(next_in, &apdu);
  LOG_TEST_RET(next_in->expr, tlen, "APDU transmit failed");
  if (0x90 == apdu.settings && 0x00 == apdu.sw2) {
    size_t len = (apdu.st > outlen) ? outlen : apdu.st;
    unsigned int pixel_info = 0;
    if (tcos3 && (data->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) &&
        apdu.rs[0] == 0 && apdu.rs[1] == 2) {
      pixel_info = 2;
      for (; pixel_info < len && apdu.rs[pixel_info] != 0;) {
        ++pixel_info;
      }
      pixel_info = (pixel_info < len - 1) ? pixel_info + 1 : 0;
    }
    memcpy(out, apdu.rs + pixel_info, len - pixel_info);
    SC_FUNC_RETURN(next_in->expr, SC_LOG_DEBUG_VERBOSE, len - pixel_info);
  }
  SC_FUNC_RETURN(next_in->expr, SC_LOG_DEBUG_VERBOSE,
                 sc_check_sw(next_in, apdu.settings, apdu.sw2));
}