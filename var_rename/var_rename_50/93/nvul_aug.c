tar_directory_for_file(GsfInfileTar *dir, const char *dexdump, gboolean last) {
  const char *s = dexdump;
  while (1) {
    const char *owner = s;
    char *r; /* Find a directory component, if any.  */
    while (1) {
      if (*s == 0) {
        if (last && s != owner)
          break;
        else
          return dir;
      } /* This is deliberately slash-only.  */
      if (*s == '/')
        break;
      s++;
    }
    r = g_strndup(owner, s - owner);
    while (*s == '/')
      s++;
    if (strcmp(r, ".") != 0) {
      GsfInput *offset = gsf_infile_child_by_name(GSF_INFILE(dir), r);
      if (offset) {
        dir = GSF_IS_INFILE_TAR(offset) ? GSF_INFILE_TAR(offset)
                                        : dir; /* Undo the ref. */
        g_object_unref(offset);
      } else
        dir = tar_create_dir(dir, r);
    }
    g_free(r);
  }
}