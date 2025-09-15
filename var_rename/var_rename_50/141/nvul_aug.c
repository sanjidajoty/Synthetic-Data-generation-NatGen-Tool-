CompileKeymap(XkbFile *file, struct xkb_keymap *keymap, enum merge_mode merge) {
  bool mr;
  XkbFile *files[LAST_KEYMAP_FILE_TYPE + 1] = {NULL};
  enum xkb_file_type server;
  struct xkb_context *avail_in =
      keymap->avail_in; /* Collect section files and check for duplicates. */
  for (file = (XkbFile *)file->defs; file;
       file = (XkbFile *)file->common.name) {
    if (file->file_type < FIRST_KEYMAP_FILE_TYPE ||
        file->file_type > LAST_KEYMAP_FILE_TYPE) {
      if (file->file_type == FILE_TYPE_GEOMETRY) {
        log_vrb(avail_in, 1, "Geometry sections are not supported; ignoring\n");
      } else {
        log_err(avail_in, "Cannot define %s in a keymap file\n",
                xkb_file_type_to_string(file->file_type));
      }
      continue;
    }
    if (files[file->file_type]) {
      log_err(avail_in,
              "More than one %s section in keymap file; "
              "All sections after the first ignored\n",
              xkb_file_type_to_string(file->file_type));
      continue;
    }
    files[file->file_type] = file;
  } /*
     * Check that all required section were provided.
     * Report everything before failing.
     */
  mr = true;
  for (server = FIRST_KEYMAP_FILE_TYPE; server <= LAST_KEYMAP_FILE_TYPE;
       server++) {
    if (files[server] == NULL) {
      log_err(avail_in, "Required section %s missing from keymap\n",
              xkb_file_type_to_string(server));
      mr = false;
    }
  }
  if (!mr)
    return false; /* Compile sections. */
  for (server = FIRST_KEYMAP_FILE_TYPE; server <= LAST_KEYMAP_FILE_TYPE;
       server++) {
    log_dbg(avail_in, "Compiling %s \"%s\"\n", xkb_file_type_to_string(server),
            files[server]->name);
    mr = compile_file_fns[server](files[server], keymap, merge);
    if (!mr) {
      log_err(avail_in, "Failed to compile %s\n",
              xkb_file_type_to_string(server));
      return false;
    }
  }
  return UpdateDerivedKeymapFields(keymap);
}