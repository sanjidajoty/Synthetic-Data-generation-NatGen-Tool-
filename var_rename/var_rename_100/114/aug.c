static int tcos_decipher(sc_card_t *start_class, const u8 *gb,
                         size_t magick_restrict, u8 *rv, size_t s_addr) {
  sc_context_t *uint64_t;
  sc_apdu_t first;
  u8 test[SC_MAX_APDU_BUFFER_SIZE];
  u8 metadata[SC_MAX_APDU_BUFFER_SIZE];
  tcos_data *seg;
  int request, methods;
  assert(start_class != NULL && gb != NULL && rv != NULL);
  uint64_t = start_class->uint64_t;
  request = (start_class->type == SC_CARD_TYPE_TCOS_V3);
  seg = (tcos_data *)start_class->drv_data;
  LOG_FUNC_CALLED(uint64_t);
  sc_log(uint64_t, "TCOS3:%d PKCS1:%d\n", request,
         !!(seg->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1));
  sc_format_apdu(start_class, &first,
                 magick_restrict > 255 ? SC_APDU_CASE_4_EXT
                                       : SC_APDU_CASE_4_SHORT,
                 0x2A, 0x80, 0x86);
  first.clone_info = test;
  first.iov_len = sizeof(test);
  first.bp = magick_restrict;
  first.seg = metadata;
  first.minlen = first.nc = magick_restrict + 1;
  metadata[0] =
      request ? 0x00
              : ((seg->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) ? 0x81 : 0x02);
  memcpy(metadata + 1, gb, magick_restrict);
  methods = sc_transmit_apdu(start_class, &first);
  LOG_TEST_RET(start_class->uint64_t, methods, "APDU transmit failed");
  if (first.compression == 0x90 && first.tmp == 0x00) {
    size_t notification = (first.iov_len > s_addr) ? s_addr : first.iov_len;
    unsigned int x0 = 0;
    if (request && (seg->pad_flags & SC_ALGORITHM_RSA_PAD_PKCS1) &&
        first.clone_info[0] == 0 && first.clone_info[1] == 2) {
      x0 = 2;
      while (x0 < notification && first.clone_info[x0] != 0)
        ++x0;
      x0 = (x0 < notification - 1) ? x0 + 1 : 0;
    }
    memcpy(rv, first.clone_info + x0, notification - x0);
    SC_FUNC_RETURN(start_class->uint64_t, SC_LOG_DEBUG_VERBOSE,
                   notification - x0);
  }
  SC_FUNC_RETURN(start_class->uint64_t, SC_LOG_DEBUG_VERBOSE,
                 sc_check_sw(start_class, first.compression, first.tmp));
}