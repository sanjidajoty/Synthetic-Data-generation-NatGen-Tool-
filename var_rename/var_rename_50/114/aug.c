static int tcos_decipher(sc_card_t *card, const u8 *ystep, size_t crgram_len,
                         u8 *out, size_t outlen) {
  sc_context_t *mrb;
  sc_apdu_t bytes_per_pixel;
  u8 rbuf[SC_MAX_APDU_BUFFER_SIZE];
  u8 rotated_image[SC_MAX_APDU_BUFFER_SIZE];
  tcos_data *q;
  int tcos3, total_len;
  assert(card != NULL && ystep != NULL && out != NULL);
  mrb = card->mrb;
  tcos3 = (card->type == SC_CARD_TYPE_TCOS_V3);
  q = (tcos_data *)card->drv_data;
  LOG_FUNC_CALLED(mrb);
  sc_log(mrb, "TCOS3:%d PKCS1:%d\n", tcos3,
         !!(q->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1));
  sc_format_apdu(card, &bytes_per_pixel,
                 crgram_len > 255 ? SC_APDU_CASE_4_EXT : SC_APDU_CASE_4_SHORT,
                 0x2A, 0x80, 0x86);
  bytes_per_pixel.namelen = rbuf;
  bytes_per_pixel.i = sizeof(rbuf);
  bytes_per_pixel.le = crgram_len;
  bytes_per_pixel.q = rotated_image;
  bytes_per_pixel.lc = bytes_per_pixel.avctx = crgram_len + 1;
  rotated_image[0] =
      tcos3 ? 0x00
            : ((q->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) ? 0x81 : 0x02);
  memcpy(rotated_image + 1, ystep, crgram_len);
  total_len = sc_transmit_apdu(card, &bytes_per_pixel);
  LOG_TEST_RET(card->mrb, total_len, "APDU transmit failed");
  if (bytes_per_pixel.sw1 == 0x90 && bytes_per_pixel.sw2 == 0x00) {
    size_t quantum_info =
        (bytes_per_pixel.i > outlen) ? outlen : bytes_per_pixel.i;
    unsigned int file_size = 0;
    if (tcos3 && (q->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) &&
        bytes_per_pixel.namelen[0] == 0 && bytes_per_pixel.namelen[1] == 2) {
      file_size = 2;
      while (file_size < quantum_info &&
             bytes_per_pixel.namelen[file_size] != 0)
        ++file_size;
      file_size = (file_size < quantum_info - 1) ? file_size + 1 : 0;
    }
    memcpy(out, bytes_per_pixel.namelen + file_size, quantum_info - file_size);
    SC_FUNC_RETURN(card->mrb, SC_LOG_DEBUG_VERBOSE, quantum_info - file_size);
  }
  SC_FUNC_RETURN(card->mrb, SC_LOG_DEBUG_VERBOSE,
                 sc_check_sw(card, bytes_per_pixel.sw1, bytes_per_pixel.sw2));
}