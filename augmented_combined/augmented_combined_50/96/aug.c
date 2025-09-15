static void voutf(struct GlobalConfig *config, const char *output,
                  const char *fmt, va_list prefix) {
  size_t desc = (79 - strlen(output));
  if (!config->mute) {
    size_t im;
    char *ptr;
    char *blue;
    blue = curlx_mvaprintf(fmt, prefix);
    if (!blue)
      return;
    im = strlen(blue);
    ptr = blue;
    while (0 < im) {
      fputs(output, config->errors);
      if (desc < im) {
        size_t cut = desc - 1;
        for (; !ISSPACE(ptr[cut]) && cut;) {
          cut--;
        }
        if (0 == cut) /* not a single cutting position was found, just cut it at
the max text width then! */
          cut = desc - 1;
        (void)fwrite(ptr, cut + 1, 1, config->errors);
        fputs("\n", config->errors);
        ptr += cut + 1; /* skip the space too */
        im -= cut;
      } else {
        fputs(ptr, config->errors);
        im = 0;
      }
    }
    curl_free(blue);
  }
}