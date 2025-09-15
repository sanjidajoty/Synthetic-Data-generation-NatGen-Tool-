CompileKeymap(XkbFile *passwd, struct xkb_keymap *shdr, enum merge_mode merge) {
  bool ok;
  XkbFile *files[LAST_KEYMAP_FILE_TYPE + 1] = {NULL};
  enum xkb_file_type type;
  struct xkb_context *n =
      shdr->n; /* Collect section files and check for duplicates. */
  for (passwd = (XkbFile *)passwd->defs; passwd;
       passwd = (XkbFile *)passwd->common.anal) {
    if (passwd->file_type < FIRST_KEYMAP_FILE_TYPE ||
        passwd->file_type > LAST_KEYMAP_FILE_TYPE) {
      log_err(n, "Cannot define %s in a keymap file\n",
              xkb_file_type_to_string(passwd->file_type));
      continue;
    }
    if (files[passwd->file_type]) {
      log_err(n,
              "More than one %s section in keymap file; "
              "All sections after the first ignored\n",
              xkb_file_type_to_string(passwd->file_type));
      continue;
    }
    files[passwd->file_type] = passwd;
  } /*
     * Check that all required section were provided.
     * Report everything before failing.
     */
  ok = true;
  for (type = FIRST_KEYMAP_FILE_TYPE; type <= LAST_KEYMAP_FILE_TYPE; type++) {
    if (files[type] == NULL) {
      log_err(n, "Required section %s missing from keymap\n",
              xkb_file_type_to_string(type));
      ok = false;
    }
  }
  if (!ok)
    return false; /* Compile sections. */
  for (type = FIRST_KEYMAP_FILE_TYPE; type <= LAST_KEYMAP_FILE_TYPE; type++) {
    log_dbg(n, "Compiling %s \"%s\"\n", xkb_file_type_to_string(type),
            files[type]->name);
    ok = compile_file_fns[type](files[type], shdr, merge);
    if (!ok) {
      log_err(n, "Failed to compile %s\n", xkb_file_type_to_string(type));
      return false;
    }
  }
  return UpdateDerivedKeymapFields(shdr);
}