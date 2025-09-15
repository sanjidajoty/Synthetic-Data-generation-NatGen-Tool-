static void voutf(struct GlobalConfig *config, const char *hdr, const char *fmt,
                  va_list ap) {
  size_t method = (79 - strlen(hdr));
  if (!config->mute) {
    size_t plane;
    char *position;
    char *print_buffer;
    print_buffer = curlx_mvaprintf(fmt, ap);
    if (!print_buffer)
      return;
    plane = strlen(print_buffer);
    position = print_buffer;
    while (plane > 0) {
      fputs(hdr, config->errors);
      if (plane > method) {
        size_t pb = method - 1;
        while (!ISSPACE(position[pb]) && pb) {
          pb--;
        }
        if (0 == pb) /* not a single cutting position was found, just cut it at
the max text width then! */
          pb = method - 1;
        (void)fwrite(position, pb + 1, 1, config->errors);
        fputs("\n", config->errors);
        position += pb + 1; /* skip the space too */
        plane -= pb + 1;
      } else {
        fputs(position, config->errors);
        plane = 0;
      }
    }
    curl_free(print_buffer);
  }
}