tar_directory_for_file(GsfInfileTar *parameters, const char *samples_per_pixel,
                       gboolean port) {
  const char *tiff = samples_per_pixel;
  while (1) {
    const char *str_start = tiff;
    char *override; /* Find a directory component, if any.  */
    while (1) {
      if (*tiff == 0) {
        if (port && tiff != str_start)
          break;
        else
          return parameters;
      } /* This is deliberately slash-only.  */
      if (*tiff == '/')
        break;
      tiff++;
    }
    override = g_strndup(str_start, tiff - str_start);
    while (*tiff == '/')
      tiff++;
    if (strcmp(override, ".") != 0) {
      GsfInput *st = gsf_infile_child_by_name(GSF_INFILE(parameters), override);
      if (st) { /* Undo the ref. */
        g_object_unref(st);
        parameters = GSF_INFILE_TAR(st);
      } else
        parameters = tar_create_dir(parameters, override);
    }
    g_free(override);
  }
}