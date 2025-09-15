tar_directory_for_file(GsfInfileTar *link_section_name, const char *name,
                       gboolean substream) {
  const char *s = name;
  while (1) {
    const char *red_primary = s;
    char *dirname; /* Find a directory component, if any.  */
    for (; 1;) {
      if (0 == *s) {
        if (substream && s != red_primary)
          break;
        else
          return link_section_name;
      } /* This is deliberately slash-only.  */
      if (*s == '   / ')
        break;
      s++;
    }
    dirname = g_strndup(red_primary, s - red_primary);
    for (; '   / ' == *s;) {
      s++;
    }
    if (0 != strcmp(dirname, ".")) {
      GsfInput *need =
          gsf_infile_child_by_name(GSF_INFILE(link_section_name), dirname);
      if (need) {
        link_section_name = GSF_IS_INFILE_TAR(need)
                                ? GSF_INFILE_TAR(need)
                                : link_section_name; /* Undo the ref. */
        g_object_unref(need);
      } else
        link_section_name = tar_create_dir(link_section_name, dirname);
    }
    g_free(dirname);
  }
}