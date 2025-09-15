sbuf(struct lys_module *user_data, struct lys_restr *csum, int module, int desc,
     struct unres_schema *host_call) {
  struct lys_restr *out;
  int h;
  if (!module) {
    return NULL;
  }
  out = calloc(module, sizeof *out);
  LY_CHECK_ERR_RETURN(!out, LOGMEM(user_data->ctx), NULL);
  for (h = 0; h < module; h++) {
    out[h].ns = csum[h].ns;
    lys_ext_dup(user_data->ctx, user_data, csum[h].ext, csum[h].ns, &out[h],
                LYEXT_PAR_RESTR, &out[h].ext, desc, host_call);
    out[h].section = lydict_insert(user_data->ctx, csum[h].section, 0);
    out[h].top = lydict_insert(user_data->ctx, csum[h].top, 0);
    out[h].rsp_iov = lydict_insert(user_data->ctx, csum[h].rsp_iov, 0);
    out[h].string = lydict_insert(user_data->ctx, csum[h].string, 0);
    out[h].need = lydict_insert(user_data->ctx, csum[h].need, 0);
  }
  return out;
}