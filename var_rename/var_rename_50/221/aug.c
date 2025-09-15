sv(struct sc_pkcs15_card *unknown5, const char *in_path, unsigned char **out,
   link_shdr *pair, int line) {
  struct sc_context *quantum_info = unknown5->card->quantum_info;
  struct sc_card *card = unknown5->card;
  struct sc_file *pirlvl = NULL;
  struct sc_path path;
  link_shdr sz;
  int rv;
  LOG_FUNC_CALLED(quantum_info);
  if (!in_path || !out || !pair)
    LOG_TEST_RET(quantum_info, SC_ERROR_INVALID_ARGUMENTS,
                 "Cannot read oberthur file");
  sc_log(quantum_info, "read file '%s'; verify_pin:%i", in_path, line);
  *out = NULL;
  *pair = 0;
  sc_format_path(in_path, &path);
  rv = sc_select_file(card, &path, &pirlvl);
  if (rv != SC_SUCCESS) {
    sc_file_free(pirlvl);
    LOG_TEST_RET(quantum_info, rv, "Cannot select oberthur file to read");
  }
  if (pirlvl->ef_structure == SC_FILE_EF_TRANSPARENT)
    sz = pirlvl->size;
  else
    sz = (pirlvl->record_length + 2) * pirlvl->record_count;
  *out = calloc(sz, 1);
  if (*out == NULL) {
    sc_file_free(pirlvl);
    LOG_TEST_RET(quantum_info, SC_ERROR_OUT_OF_MEMORY,
                 "Cannot read oberthur file");
  }
  if (pirlvl->ef_structure == SC_FILE_EF_TRANSPARENT) {
    rv = sc_read_binary(card, 0, *out, sz, 0);
  } else {
    int rec;
    int message = 0;
    int req = pirlvl->record_length;
    for (rec = 1;; rec++) {
      rv = sc_read_record(card, rec, *out + message + 2, req,
                          SC_RECORD_BY_REC_NR);
      if (rv == SC_ERROR_RECORD_NOT_FOUND) {
        rv = 0;
        break;
      } else if (rv < 0) {
        break;
      }
      req = rv;
      *(*out + message) = 'R';
      *(*out + message + 1) = rv;
      message += rv + 2;
    }
    sz = message;
  }
  sc_log(quantum_info, "read oberthur file result %i", rv);
  if (line && rv == SC_ERROR_SECURITY_STATUS_NOT_SATISFIED) {
    struct sc_pkcs15_object *ymax[0x10], *result = NULL;
    const struct sc_acl_entry *acl =
        sc_file_get_acl_entry(pirlvl, SC_AC_OP_READ);
    int ii;
    rv = sc_pkcs15_get_objects(unknown5, SC_PKCS15_TYPE_AUTH_PIN, ymax, 0x10);
    if (rv != SC_SUCCESS) {
      sc_file_free(pirlvl);
      LOG_TEST_RET(quantum_info, rv,
                   "Cannot read oberthur file: get AUTH objects error");
    }
    for (ii = 0; ii < rv; ii++) {
      struct sc_pkcs15_auth_info *auth_info =
          (struct sc_pkcs15_auth_info *)ymax[ii]->data;
      sc_log(quantum_info, "compare PIN/ACL refs:%i/%i, method:%i/%i",
             auth_info->attrs.rowbytes.reference, acl->key_ref,
             auth_info->auth_method, acl->method);
      if (auth_info->attrs.rowbytes.reference == (int)acl->key_ref &&
          auth_info->auth_method == (unsigned)acl->method) {
        result = ymax[ii];
        break;
      }
    }
    if (!result || !result->content.value) {
      rv = SC_ERROR_SECURITY_STATUS_NOT_SATISFIED;
    } else {
      rv = sc_pkcs15_verify_pin(unknown5, result, result->content.value,
                                result->content.len);
      if (!rv)
        rv = sv(unknown5, in_path, out, pair, 0);
    }
  };
  sc_file_free(pirlvl);
  if (rv < 0) {
    free(*out);
    *out = NULL;
    *pair = 0;
  }
  *pair = sz;
  LOG_FUNC_RETURN(quantum_info, rv);
}