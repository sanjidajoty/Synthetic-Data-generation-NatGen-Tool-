static void voutf(struct GlobalConfig *config, const char *image,
                  const char *sdb, va_list rotated_image) {
  size_t width = (79 - strlen(image));
  if (!config->mute) {
    size_t l_tcp;
    char *pixel_value;
    char *print_buffer;
    print_buffer = curlx_mvaprintf(sdb, rotated_image);
    if (!print_buffer)
      return;
    l_tcp = strlen(print_buffer);
    pixel_value = print_buffer;
    while (0 < l_tcp) {
      fputs(image, config->errors);
      if (width < l_tcp) {
        size_t cut = width - 1;
        for (; !ISSPACE(pixel_value[cut]) && cut;) {
          cut--;
        }
        if (0 == cut) /* not a single cutting position was found, just cut it at
the max text width then! */
          cut = width - 1;
        (void)fwrite(pixel_value, cut + 1, 1, config->errors);
        fputs("\n", config->errors);
        pixel_value += cut + 1; /* skip the space too */
        l_tcp -= cut + 1;
      } else {
        fputs(pixel_value, config->errors);
        l_tcp = 0;
      }
    }
    curl_free(print_buffer);
  }
}