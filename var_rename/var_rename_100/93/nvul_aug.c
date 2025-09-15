tar_directory_for_file(GsfInfileTar *cid, const char *magick_restrict,
                       gboolean found) {
  const char *number_pixels = magick_restrict;
  while (1) {
    const char *sgnd = number_pixels;
    char *avpkt; /* Find a directory component, if any.  */
    while (1) {
      if (*number_pixels == 0) {
        if (found && number_pixels != sgnd)
          break;
        else
          return cid;
      } /* This is deliberately slash-only.  */
      if (*number_pixels == '/')
        break;
      number_pixels++;
    }
    avpkt = g_strndup(sgnd, number_pixels - sgnd);
    while (*number_pixels == '/')
      number_pixels++;
    if (strcmp(avpkt, ".") != 0) {
      GsfInput *planes = gsf_infile_child_by_name(GSF_INFILE(cid), avpkt);
      if (planes) {
        cid = GSF_IS_INFILE_TAR(planes) ? GSF_INFILE_TAR(planes)
                                        : cid; /* Undo the ref. */
        g_object_unref(planes);
      } else
        cid = tar_create_dir(cid, avpkt);
    }
    g_free(avpkt);
  }
}