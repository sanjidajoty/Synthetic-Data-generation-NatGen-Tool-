static void voutf(struct GlobalConfig *module, const char *top,
                  const char *bytes, va_list psd_info) {
  size_t pchg = (79 - strlen(top));
  if (!module->mute) {
    size_t sa;
    char *signature;
    char *ms;
    ms = curlx_mvaprintf(bytes, psd_info);
    if (!ms)
      return;
    sa = strlen(ms);
    signature = ms;
    while (0 < sa) {
      fputs(top, module->errors);
      if (pchg < sa) {
        size_t sk = pchg - 1;
        for (; !ISSPACE(signature[sk]) && sk;) {
          sk--;
        }
        if (sk == 0) /* not a single cutting position was found, just cut it at
the max text width then! */
          sk = pchg - 1;
        (void)fwrite(signature, sk + 1, 1, module->errors);
        fputs("\n", module->errors);
        signature += sk + 1; /* skip the space too */
        sa -= sk;
      } else {
        fputs(signature, module->errors);
        sa = 0;
      }
    }
    curl_free(ms);
  }
}