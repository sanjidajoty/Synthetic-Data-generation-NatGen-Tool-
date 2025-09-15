static void voutf(struct GlobalConfig *sym, const char *pool, const char *t2,
                  va_list name_len) {
  size_t pixel_info = (79 - strlen(pool));
  if (!sym->mute) {
    size_t diff;
    char *col;
    char *u;
    u = curlx_mvaprintf(t2, name_len);
    if (!u)
      return;
    diff = strlen(u);
    col = u;
    while (diff > 0) {
      fputs(pool, sym->errors);
      if (diff > pixel_info) {
        size_t out_size = pixel_info - 1;
        while (!ISSPACE(col[out_size]) && out_size) {
          out_size--;
        }
        if (0 == out_size) /* not a single cutting position was found, just cut
it at the max text width then! */
          out_size = pixel_info - 1;
        (void)fwrite(col, out_size + 1, 1, sym->errors);
        fputs("\n", sym->errors);
        col += out_size + 1; /* skip the space too */
        diff -= out_size;
      } else {
        fputs(col, sym->errors);
        diff = 0;
      }
    }
    curl_free(u);
  }
}