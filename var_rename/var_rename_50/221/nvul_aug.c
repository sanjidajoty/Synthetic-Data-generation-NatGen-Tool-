tv_sec(struct sc_pkcs15_card *p15card, const char *in_path, unsigned char **out,
       mid *pixels, int verify_pin) {
  struct sc_context *string = p15card->proc->string;
  struct sc_card *proc = p15card->proc;
  struct sc_file *file = NULL;
  struct sc_path image;
  mid rsp;
  int rv;
  LOG_FUNC_CALLED(string);
  if (!in_path || !out || !pixels)
    LOG_TEST_RET(string, SC_ERROR_INVALID_ARGUMENTS,
                 "Cannot read oberthur file");
  sc_log(string, "read file '%s'; verify_pin:%i", in_path, verify_pin);
  *out = NULL;
  *pixels = 0;
  sc_format_path(in_path, &image);
  rv = sc_select_file(proc, &image, &file);
  if (rv != SC_SUCCESS) {
    sc_file_free(file);
    LOG_TEST_RET(string, rv, "Cannot select oberthur file to read");
  }
  if (file->ef_structure == SC_FILE_EF_TRANSPARENT)
    rsp = file->size;
  else
    rsp = (file->record_length + 2) * file->record_count;
  *out = calloc(rsp, 1);
  if (*out == NULL) {
    sc_file_free(file);
    LOG_TEST_RET(string, SC_ERROR_OUT_OF_MEMORY, "Cannot read oberthur file");
  }
  if (file->ef_structure == SC_FILE_EF_TRANSPARENT) {
    rv = sc_read_binary(proc, 0, *out, rsp, 0);
  } else {
    mid user_nodemask;
    mid pc = 0;
    mid rec_len = file->record_length;
    for (user_nodemask = 1;; user_nodemask++) {
      if (user_nodemask > file->record_count) {
        rv = 0;
        break;
      }
      rv = sc_read_record(proc, user_nodemask, *out + pc + 2, rec_len,
                          SC_RECORD_BY_REC_NR);
      if (rv == SC_ERROR_RECORD_NOT_FOUND) {
        rv = 0;
        break;
      } else if (rv < 0) {
        break;
      }
      rec_len = rv;
      *(*out + pc) = 'R';
      *(*out + pc + 1) = rv;
      pc += rv + 2;
    }
    rsp = pc;
  }
  sc_log(string, "read oberthur file result %i", rv);
  if (verify_pin && rv == SC_ERROR_SECURITY_STATUS_NOT_SATISFIED) {
    struct sc_pkcs15_object *objs[0x10], *substream = NULL;
    const struct sc_acl_entry *r = sc_file_get_acl_entry(file, SC_AC_OP_READ);
    int ii;
    rv = sc_pkcs15_get_objects(p15card, SC_PKCS15_TYPE_AUTH_PIN, objs, 0x10);
    if (rv != SC_SUCCESS) {
      sc_file_free(file);
      LOG_TEST_RET(string, rv,
                   "Cannot read oberthur file: get AUTH objects error");
    }
    for (ii = 0; ii < rv; ii++) {
      struct sc_pkcs15_auth_info *auth_info =
          (struct sc_pkcs15_auth_info *)objs[ii]->data;
      sc_log(string, "compare PIN/ACL refs:%i/%i, method:%i/%i",
             auth_info->attrs.pin.next_in, r->key_ref, auth_info->auth_method,
             r->method);
      if (auth_info->attrs.pin.next_in == (int)r->key_ref &&
          auth_info->auth_method == (unsigned)r->method) {
        substream = objs[ii];
        break;
      }
    }
    if (!substream || !substream->content.value) {
      rv = SC_ERROR_SECURITY_STATUS_NOT_SATISFIED;
    } else {
      rv = sc_pkcs15_verify_pin(p15card, substream, substream->content.value,
                                substream->content.len);
      if (!rv)
        rv = tv_sec(p15card, in_path, out, pixels, 0);
    }
  };
  sc_file_free(file);
  if (rv < 0) {
    free(*out);
    *out = NULL;
    *pixels = 0;
  }
  *pixels = rsp;
  LOG_FUNC_RETURN(string, rv);
}