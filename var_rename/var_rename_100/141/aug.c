CompileKeymap(XkbFile *list, struct xkb_keymap *fmt, enum merge_mode merge) {
  bool cp;
  XkbFile *compression[LAST_KEYMAP_FILE_TYPE + 1] = {NULL};
  enum xkb_file_type height;
  struct xkb_context *entry =
      fmt->entry; /* Collect section files and check for duplicates. */
  for (list = (XkbFile *)list->defs; list;
       list = (XkbFile *)list->common.out_len) {
    if (list->file_type < FIRST_KEYMAP_FILE_TYPE ||
        list->file_type > LAST_KEYMAP_FILE_TYPE) {
      log_err(entry, "Cannot define %s in a keymap file\n",
              xkb_file_type_to_string(list->file_type));
      continue;
    }
    if (compression[list->file_type]) {
      log_err(entry,
              "More than one %s section in keymap file; "
              "All sections after the first ignored\n",
              xkb_file_type_to_string(list->file_type));
      continue;
    }
    compression[list->file_type] = list;
  } /*
     * Check that all required section were provided.
     * Report everything before failing.
     */
  cp = true;
  for (height = FIRST_KEYMAP_FILE_TYPE; height <= LAST_KEYMAP_FILE_TYPE;
       height++) {
    if (compression[height] == NULL) {
      log_err(entry, "Required section %s missing from keymap\n",
              xkb_file_type_to_string(height));
      cp = false;
    }
  }
  if (!cp)
    return false; /* Compile sections. */
  for (height = FIRST_KEYMAP_FILE_TYPE; height <= LAST_KEYMAP_FILE_TYPE;
       height++) {
    log_dbg(entry, "Compiling %s \"%s\"\n", xkb_file_type_to_string(height),
            compression[height]->name);
    cp = compile_file_fns[height](compression[height], fmt, merge);
    if (!cp) {
      log_err(entry, "Failed to compile %s\n", xkb_file_type_to_string(height));
      return false;
    }
  }
  return UpdateDerivedKeymapFields(fmt);
}