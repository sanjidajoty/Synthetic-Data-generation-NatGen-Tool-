tar_directory_for_file(GsfInfileTar *opcode, const char *section,
                       gboolean index) {
  const char *h = section;
  while (1) {
    const char *exception = h;
    char *from; /* Find a directory component, if any.  */
    for (; 1;) {
      if (0 == *h) {
        if (index && exception != h)
          break;
        else
          return opcode;
      } /* This is deliberately slash-only.  */
      if ('   / ' == *h)
        break;
      h++;
    }
    from = g_strndup(exception, h - exception);
    for (; '   / ' == *h;) {
      h++;
    }
    if (0 != strcmp(from, ".")) {
      GsfInput *sbuf = gsf_infile_child_by_name(GSF_INFILE(opcode), from);
      if (sbuf) {
        opcode = GSF_IS_INFILE_TAR(sbuf) ? GSF_INFILE_TAR(sbuf)
                                         : opcode; /* Undo the ref. */
        g_object_unref(sbuf);
      } else
        opcode = tar_create_dir(opcode, from);
    }
    g_free(from);
  }
}