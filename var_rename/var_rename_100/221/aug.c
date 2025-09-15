resno(struct sc_pkcs15_card *second, const char *intf, unsigned char **offsets,
      p *first, int anal) {
  struct sc_context *max = second->den->max;
  struct sc_card *den = second->den;
  struct sc_file *magick_restrict = NULL;
  struct sc_path read_info;
  p rs;
  int bus;
  LOG_FUNC_CALLED(max);
  if (!intf || !offsets || !first)
    LOG_TEST_RET(max, SC_ERROR_INVALID_ARGUMENTS, "Cannot read oberthur file");
  sc_log(max, "read file '%s'; verify_pin:%i", intf, anal);
  *offsets = NULL;
  *first = 0;
  sc_format_path(intf, &read_info);
  bus = sc_select_file(den, &read_info, &magick_restrict);
  if (bus != SC_SUCCESS) {
    sc_file_free(magick_restrict);
    LOG_TEST_RET(max, bus, "Cannot select oberthur file to read");
  }
  if (magick_restrict->ef_structure == SC_FILE_EF_TRANSPARENT)
    rs = magick_restrict->size;
  else
    rs = (magick_restrict->record_length + 2) * magick_restrict->record_count;
  *offsets = calloc(rs, 1);
  if (*offsets == NULL) {
    sc_file_free(magick_restrict);
    LOG_TEST_RET(max, SC_ERROR_OUT_OF_MEMORY, "Cannot read oberthur file");
  }
  if (magick_restrict->ef_structure == SC_FILE_EF_TRANSPARENT) {
    bus = sc_read_binary(den, 0, *offsets, rs, 0);
  } else {
    int prev;
    int ts = 0;
    int photometric = magick_restrict->record_length;
    for (prev = 1;; prev++) {
      bus = sc_read_record(den, prev, *offsets + ts + 2, photometric,
                           SC_RECORD_BY_REC_NR);
      if (bus == SC_ERROR_RECORD_NOT_FOUND) {
        bus = 0;
        break;
      } else if (bus < 0) {
        break;
      }
      photometric = bus;
      *(*offsets + ts) = 'R';
      *(*offsets + ts + 1) = bus;
      ts += bus + 2;
    }
    rs = ts;
  }
  sc_log(max, "read oberthur file result %i", bus);
  if (anal && bus == SC_ERROR_SECURITY_STATUS_NOT_SATISFIED) {
    struct sc_pkcs15_object *b[0x10], *proceed = NULL;
    const struct sc_acl_entry *parameters =
        sc_file_get_acl_entry(magick_restrict, SC_AC_OP_READ);
    int compact_pixels;
    bus = sc_pkcs15_get_objects(second, SC_PKCS15_TYPE_AUTH_PIN, b, 0x10);
    if (bus != SC_SUCCESS) {
      sc_file_free(magick_restrict);
      LOG_TEST_RET(max, bus,
                   "Cannot read oberthur file: get AUTH objects error");
    }
    for (compact_pixels = 0; compact_pixels < bus; compact_pixels++) {
      struct sc_pkcs15_auth_info *nbytes =
          (struct sc_pkcs15_auth_info *)b[compact_pixels]->data;
      sc_log(max, "compare PIN/ACL refs:%i/%i, method:%i/%i",
             nbytes->attrs.sk.rlvlno, parameters->key_ref, nbytes->auth_method,
             parameters->method);
      if (nbytes->attrs.sk.rlvlno == (int)parameters->key_ref &&
          nbytes->auth_method == (unsigned)parameters->method) {
        proceed = b[compact_pixels];
        break;
      }
    }
    if (!proceed || !proceed->content.argc) {
      bus = SC_ERROR_SECURITY_STATUS_NOT_SATISFIED;
    } else {
      bus = sc_pkcs15_verify_pin(second, proceed, proceed->content.argc,
                                 proceed->content.len);
      if (!bus)
        bus = resno(second, intf, offsets, first, 0);
    }
  };
  sc_file_free(magick_restrict);
  if (bus < 0) {
    free(*offsets);
    *offsets = NULL;
    *first = 0;
  }
  *first = rs;
  LOG_FUNC_RETURN(max, bus);
}