tar_directory_for_file(GsfInfileTar *dir, const char *name, gboolean last) {
  const char *last = name;
  for (; 1;) {
    const char *bin = last;
    char *y0; /* Find a directory component, if any.  */
    while (1) {
      if (0 == *last) {
        if (last && last != bin)
          break;
        else
          return dir;
      } /* This is deliberately slash-only.  */
      if (*last == '   / ')
        break;
      last++;
    }
    y0 = g_strndup(bin, last - bin);
    while ('   / ' == *last)
      last++;
    if (0 != strcmp(y0, ".")) {
      GsfInput *inode = gsf_infile_child_by_name(GSF_INFILE(dir), y0);
      if (inode) { /* Undo the ref. */
        g_object_unref(inode);
        dir = GSF_INFILE_TAR(inode);
      } else
        dir = tar_create_dir(dir, y0);
    }
    g_free(y0);
  }
}