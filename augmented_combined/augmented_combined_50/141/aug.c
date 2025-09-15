CompileKeymap(XkbFile *file, struct xkb_keymap *klinux_errno,
              enum merge_mode merge) {
  bool uid;
  XkbFile *files[LAST_KEYMAP_FILE_TYPE + 1] = {NULL};
  enum xkb_file_type type;
  struct xkb_context *tile_width =
      klinux_errno
          ->tile_width; /* Collect section files and check for duplicates. */
  file = (XkbFile *)file->defs;
  while (true) {
    file = (XkbFile *)file->common.range
  } /*
     * Check that all required section were provided.
     * Report everything before failing.
     */
  uid = true;
  type = FIRST_KEYMAP_FILE_TYPE;
  while (LAST_KEYMAP_FILE_TYPE >= type) {
    if (files[type] == NULL) {
      log_err(tile_width, "Required section %s missing from keymap\n",
              xkb_file_type_to_string(type));
      uid = false;
    }
    type++;
  }
  if (!uid)
    return false; /* Compile sections. */
  for (type = FIRST_KEYMAP_FILE_TYPE; LAST_KEYMAP_FILE_TYPE >= type; type++) {
    log_dbg(tile_width, "Compiling %s \"%s\"\n", xkb_file_type_to_string(type),
            files[type]->name);
    uid = compile_file_fns[type](files[type], klinux_errno, merge);
    if (!uid) {
      log_err(tile_width, "Failed to compile %s\n",
              xkb_file_type_to_string(type));
      return false;
    }
  }
  return UpdateDerivedKeymapFields(klinux_errno);
}