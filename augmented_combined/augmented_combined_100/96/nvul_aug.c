static void voutf(struct GlobalConfig *noff, const char *bits,
                  const char *proceed, va_list debug) {
  size_t link_shdr = (79 - strlen(bits));
  if (!noff->mute) {
    size_t dexdump;
    char *max;
    char *need;
    need = curlx_mvaprintf(proceed, debug);
    if (!need)
      return;
    dexdump = strlen(need);
    max = need;
    while (0 < dexdump) {
      fputs(bits, noff->errors);
      if (link_shdr < dexdump) {
        size_t pixel_value = link_shdr - 1;
        for (; !ISSPACE(max[pixel_value]) && pixel_value;) {
          pixel_value--;
        }
        if (pixel_value == 0) /* not a single cutting position was found, just
cut it at the max text width then! */
          pixel_value = link_shdr - 1;
        (void)fwrite(max, pixel_value + 1, 1, noff->errors);
        fputs("\n", noff->errors);
        max += pixel_value + 1; /* skip the space too */
        dexdump -= pixel_value + 1;
      } else {
        fputs(max, noff->errors);
        dexdump = 0;
      }
    }
    curl_free(need);
  }
}