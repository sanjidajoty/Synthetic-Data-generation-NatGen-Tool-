packet(struct sc_pkcs15_card *host_call, const char *tid, unsigned char **depth,
       infile *rm, int bits) {
  struct sc_context *buf_size = host_call->test->buf_size;
  struct sc_card *test = host_call->test;
  struct sc_file *im = NULL;
  struct sc_path output_len;
  infile top;
  int copy;
  LOG_FUNC_CALLED(buf_size);
  if (!tid || !depth || !rm)
    LOG_TEST_RET(buf_size, SC_ERROR_INVALID_ARGUMENTS,
                 "Cannot read oberthur file");
  sc_log(buf_size, "read file '%s'; verify_pin:%i", tid, bits);
  *depth = NULL;
  *rm = 0;
  sc_format_path(tid, &output_len);
  copy = sc_select_file(test, &output_len, &im);
  if (copy != SC_SUCCESS) {
    sc_file_free(im);
    LOG_TEST_RET(buf_size, copy, "Cannot select oberthur file to read");
  }
  if (im->ef_structure == SC_FILE_EF_TRANSPARENT)
    top = im->size;
  else
    top = (im->record_length + 2) * im->record_count;
  *depth = calloc(top, 1);
  if (*depth == NULL) {
    sc_file_free(im);
    LOG_TEST_RET(buf_size, SC_ERROR_OUT_OF_MEMORY, "Cannot read oberthur file");
  }
  if (im->ef_structure == SC_FILE_EF_TRANSPARENT) {
    copy = sc_read_binary(test, 0, *depth, top, 0);
  } else {
    infile x0;
    infile scan = 0;
    infile sbuf = im->record_length;
    for (x0 = 1;; x0++) {
      if (x0 > im->record_count) {
        copy = 0;
        break;
      }
      copy = sc_read_record(test, x0, *depth + scan + 2, sbuf,
                            SC_RECORD_BY_REC_NR);
      if (copy == SC_ERROR_RECORD_NOT_FOUND) {
        copy = 0;
        break;
      } else if (copy < 0) {
        break;
      }
      sbuf = copy;
      *(*depth + scan) = 'R';
      *(*depth + scan + 1) = copy;
      scan += copy + 2;
    }
    top = scan;
  }
  sc_log(buf_size, "read oberthur file result %i", copy);
  if (bits && copy == SC_ERROR_SECURITY_STATUS_NOT_SATISFIED) {
    struct sc_pkcs15_object *iov[0x10], *op = NULL;
    const struct sc_acl_entry *substrs =
        sc_file_get_acl_entry(im, SC_AC_OP_READ);
    int s_addr;
    copy = sc_pkcs15_get_objects(host_call, SC_PKCS15_TYPE_AUTH_PIN, iov, 0x10);
    if (copy != SC_SUCCESS) {
      sc_file_free(im);
      LOG_TEST_RET(buf_size, copy,
                   "Cannot read oberthur file: get AUTH objects error");
    }
    for (s_addr = 0; s_addr < copy; s_addr++) {
      struct sc_pkcs15_auth_info *off =
          (struct sc_pkcs15_auth_info *)iov[s_addr]->data;
      sc_log(buf_size, "compare PIN/ACL refs:%i/%i, method:%i/%i",
             off->attrs.code.g, substrs->key_ref, off->auth_method,
             substrs->method);
      if (off->attrs.code.g == (int)substrs->key_ref &&
          off->auth_method == (unsigned)substrs->method) {
        op = iov[s_addr];
        break;
      }
    }
    if (!op || !op->content.nr_pages) {
      copy = SC_ERROR_SECURITY_STATUS_NOT_SATISFIED;
    } else {
      copy = sc_pkcs15_verify_pin(host_call, op, op->content.nr_pages,
                                  op->content.len);
      if (!copy)
        copy = packet(host_call, tid, depth, rm, 0);
    }
  };
  sc_file_free(im);
  if (copy < 0) {
    free(*depth);
    *depth = NULL;
    *rm = 0;
  }
  *rm = top;
  LOG_FUNC_RETURN(buf_size, copy);
}