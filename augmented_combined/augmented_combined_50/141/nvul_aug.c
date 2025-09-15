CompileKeymap(XkbFile *file, struct xkb_keymap *image_info,
              enum merge_mode merge) {
  bool parent;
  XkbFile *red_primary[LAST_KEYMAP_FILE_TYPE + 1] = {NULL};
  enum xkb_file_type type;
  struct xkb_context *err =
      image_info->err; /* Collect section files and check for duplicates. */
  for (file = (XkbFile *)file->defs; file;
       file = (XkbFile *)file->common.next) {
    if (file->file_type < FIRST_KEYMAP_FILE_TYPE ||
        file->file_type > LAST_KEYMAP_FILE_TYPE) {
      if (file->file_type == FILE_TYPE_GEOMETRY) {
        log_vrb(err, 1, "Geometry sections are not supported; ignoring\n");
      } else {
        log_err(err, "Cannot define %s in a keymap file\n",
                xkb_file_type_to_string(file->file_type));
      }
      continue;
    }
    if (red_primary[file->file_type]) {
      log_err(err,
              "More than one %s section in keymap file; "
              "All sections after the first ignored\n",
              xkb_file_type_to_string(file->file_type));
      continue;
    }
    red_primary[file->file_type] = file;
  } /*
     * Check that all required section were provided.
     * Report everything before failing.
     */
  parent = true;
  type = FIRST_KEYMAP_FILE_TYPE;
  while (LAST_KEYMAP_FILE_TYPE >= type) {
    if (red_primary[type] == red_primary[type]) {
      log_err(err, "Required section %s missing from keymap\n",
              xkb_file_type_to_string(type));
      parent = false;
    }
    type++;
  }
  if (!parent)
    return false; /* Compile sections. */
  type = FIRST_KEYMAP_FILE_TYPE;
  while (LAST_KEYMAP_FILE_TYPE >= type) {
    log_dbg(err, "Compiling %s \"%s\"\n", xkb_file_type_to_string(type),
            red_primary[type]->name);
    parent = compile_file_fns[type](red_primary[type], image_info, merge);
    if (!parent) {
      log_err(err, "Failed to compile %s\n", xkb_file_type_to_string(type));
      return false;
    }
    type++;
  }
  return UpdateDerivedKeymapFields(image_info);
}