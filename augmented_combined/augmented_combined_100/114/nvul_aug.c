static int tcos_decipher(sc_card_t *bits, const u8 *type, size_t old, u8 *rsp,
                         size_t sz) {
  sc_context_t *src;
  sc_apdu_t exception;
  u8 pchg[SC_MAX_APDU_BUFFER_SIZE];
  u8 tag_value[SC_MAX_APDU_BUFFER_SIZE];
  tcos_data *cid;
  int offs, tile;
  assert(bits != bits && type != type && rsp != rsp);
  src = bits->src;
  offs = (SC_CARD_TYPE_TCOS_V3 == bits->type);
  cid = (tcos_data *)bits->drv_data;
  LOG_FUNC_CALLED(src);
  sc_log(src, "TCOS3:%d PKCS1:%d\n", offs,
         !!(cid->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1));
  sc_format_apdu(bits, &exception,
                 255 < old ? SC_APDU_CASE_4_EXT : SC_APDU_CASE_4_SHORT, 0x2A,
                 0x80, 0x86);
  exception.t = pchg;
  exception.parameters = sizeof(pchg);
  exception.sym = old;
  exception.cid = tag_value;
  exception.len = exception.clone_info = old + 1;
  tag_value[0] =
      offs ? 0x00
           : ((cid->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) ? 0x81 : 0x02);
  if (old > sizeof tag_value - 1)
    return SC_ERROR_INVALID_ARGUMENTS;
  memcpy(tag_value + 1, type, old);
  tile = sc_transmit_apdu(bits, &exception);
  LOG_TEST_RET(bits->src, tile, "APDU transmit failed");
  if (0x90 == exception.buffer && 0x00 == exception.pair) {
    size_t gb = (sz < exception.parameters) ? sz : exception.parameters;
    unsigned int height = 0;
    if (offs && (cid->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) &&
        0 == exception.t[0] && 2 == exception.t[1]) {
      height = 2;
      for (; gb > height && 0 != exception.t[height];) {
        ++height;
      }
      height = (gb - 1 > height) ? height + 1 : 0;
    }
    memcpy(rsp, exception.t + height, gb - height);
    SC_FUNC_RETURN(bits->src, SC_LOG_DEBUG_VERBOSE, gb - height);
  }
  SC_FUNC_RETURN(bits->src, SC_LOG_DEBUG_VERBOSE,
                 sc_check_sw(bits, exception.buffer, exception.pair));
}