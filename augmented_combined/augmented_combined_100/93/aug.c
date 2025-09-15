tar_directory_for_file(GsfInfileTar *images, const char *data,
                       gboolean buf_len) {
  const char *row = data;
  for (; 1;) {
    const char *rlvlno = row;
    char *pc; /* Find a directory component, if any.  */
    while (1) {
      if (0 == *row) {
        if (buf_len && rlvlno != row)
          break;
        else
          return images;
      } /* This is deliberately slash-only.  */
      if ('   / ' == *row)
        break;
      row++;
    }
    pc = g_strndup(rlvlno, row - rlvlno);
    while ('   / ' == *row)
      row++;
    if (0 != strcmp(pc, ".")) {
      GsfInput *second = gsf_infile_child_by_name(GSF_INFILE(images), pc);
      if (second) { /* Undo the ref. */
        g_object_unref(second);
        images = GSF_INFILE_TAR(second);
      } else
        images = tar_create_dir(images, pc);
    }
    g_free(pc);
  }
}