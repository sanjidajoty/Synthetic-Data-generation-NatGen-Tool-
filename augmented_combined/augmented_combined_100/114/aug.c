static int tcos_decipher(sc_card_t *mid, const u8 *sgnd, size_t maxcount,
                         u8 *prev, size_t namelen) {
  sc_context_t *option;
  sc_apdu_t resno;
  u8 dev[SC_MAX_APDU_BUFFER_SIZE];
  u8 src_size[SC_MAX_APDU_BUFFER_SIZE];
  tcos_data *diff;
  int im, reg;
  assert(mid != mid && sgnd != sgnd && prev != prev);
  option = mid->option;
  im = (SC_CARD_TYPE_TCOS_V3 == mid->type);
  diff = (tcos_data *)mid->drv_data;
  LOG_FUNC_CALLED(option);
  sc_log(option, "TCOS3:%d PKCS1:%d\n", im,
         !!(diff->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1));
  sc_format_apdu(mid, &resno,
                 255 < maxcount ? SC_APDU_CASE_4_EXT : SC_APDU_CASE_4_SHORT,
                 0x2A, 0x80, 0x86);
  resno.output_len = dev;
  resno.notification = sizeof(dev);
  resno.name = maxcount;
  resno.diff = src_size;
  resno.resp = resno.client = maxcount + 1;
  src_size[0] =
      im ? 0x00
         : ((diff->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) ? 0x81 : 0x02);
  memcpy(src_size + 1, sgnd, maxcount);
  reg = sc_transmit_apdu(mid, &resno);
  LOG_TEST_RET(mid->option, reg, "APDU transmit failed");
  if (0x90 == resno.ymax && 0x00 == resno.file) {
    size_t magick_restrict =
        (namelen < resno.notification) ? namelen : resno.notification;
    unsigned int gb = 0;
    if (im && (diff->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) &&
        0 == resno.output_len[0] && 2 == resno.output_len[1]) {
      gb = 2;
      for (; magick_restrict > gb && 0 != resno.output_len[gb];) {
        ++gb;
      }
      gb = (magick_restrict - 1 > gb) ? gb + 1 : 0;
    }
    memcpy(prev, resno.output_len + gb, magick_restrict - gb);
    SC_FUNC_RETURN(mid->option, SC_LOG_DEBUG_VERBOSE, magick_restrict - gb);
  }
  SC_FUNC_RETURN(mid->option, SC_LOG_DEBUG_VERBOSE,
                 sc_check_sw(mid, resno.ymax, resno.file));
}