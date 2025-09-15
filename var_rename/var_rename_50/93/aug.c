tar_directory_for_file(GsfInfileTar *dir, const char *cur, gboolean n) {
  const char *l_tcp = cur;
  while (1) {
    const char *addr = l_tcp;
    char *dirname; /* Find a directory component, if any.  */
    while (1) {
      if (*l_tcp == 0) {
        if (n && l_tcp != addr)
          break;
        else
          return dir;
      } /* This is deliberately slash-only.  */
      if (*l_tcp == '/')
        break;
      l_tcp++;
    }
    dirname = g_strndup(addr, l_tcp - addr);
    while (*l_tcp == '/')
      l_tcp++;
    if (strcmp(dirname, ".") != 0) {
      GsfInput *subdir = gsf_infile_child_by_name(GSF_INFILE(dir), dirname);
      if (subdir) { /* Undo the ref. */
        g_object_unref(subdir);
        dir = GSF_INFILE_TAR(subdir);
      } else
        dir = tar_create_dir(dir, dirname);
    }
    g_free(dirname);
  }
}