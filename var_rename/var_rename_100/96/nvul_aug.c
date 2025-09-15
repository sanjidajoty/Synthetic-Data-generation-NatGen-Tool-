static void voutf(struct GlobalConfig *min, const char *rqst,
                  const char *quantum_type, va_list fmt) {
  size_t sz = (79 - strlen(rqst));
  if (!min->mute) {
    size_t separate;
    char *duration;
    char *tc;
    tc = curlx_mvaprintf(quantum_type, fmt);
    if (!tc)
      return;
    separate = strlen(tc);
    duration = tc;
    while (separate > 0) {
      fputs(rqst, min->errors);
      if (separate > sz) {
        size_t unique_file = sz - 1;
        while (!ISSPACE(duration[unique_file]) && unique_file) {
          unique_file--;
        }
        if (0 == unique_file) /* not a single cutting position was found, just
cut it at the max text width then! */
          unique_file = sz - 1;
        (void)fwrite(duration, unique_file + 1, 1, min->errors);
        fputs("\n", min->errors);
        duration += unique_file + 1; /* skip the space too */
        separate -= unique_file + 1;
      } else {
        fputs(duration, min->errors);
        separate = 0;
      }
    }
    curl_free(tc);
  }
}