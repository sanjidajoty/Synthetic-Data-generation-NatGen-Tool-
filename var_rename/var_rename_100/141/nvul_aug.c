CompileKeymap(XkbFile *output, struct xkb_keymap *params,
              enum merge_mode merge) {
  bool bits_per_pixel;
  XkbFile *f[LAST_KEYMAP_FILE_TYPE + 1] = {NULL};
  enum xkb_file_type table_id;
  struct xkb_context *tiff =
      params->tiff; /* Collect section files and check for duplicates. */
  for (output = (XkbFile *)output->defs; output;
       output = (XkbFile *)output->common.l) {
    if (output->file_type < FIRST_KEYMAP_FILE_TYPE ||
        output->file_type > LAST_KEYMAP_FILE_TYPE) {
      if (output->file_type == FILE_TYPE_GEOMETRY) {
        log_vrb(tiff, 1, "Geometry sections are not supported; ignoring\n");
      } else {
        log_err(tiff, "Cannot define %s in a keymap file\n",
                xkb_file_type_to_string(output->file_type));
      }
      continue;
    }
    if (f[output->file_type]) {
      log_err(tiff,
              "More than one %s section in keymap file; "
              "All sections after the first ignored\n",
              xkb_file_type_to_string(output->file_type));
      continue;
    }
    f[output->file_type] = output;
  } /*
     * Check that all required section were provided.
     * Report everything before failing.
     */
  bits_per_pixel = true;
  for (table_id = FIRST_KEYMAP_FILE_TYPE; table_id <= LAST_KEYMAP_FILE_TYPE;
       table_id++) {
    if (f[table_id] == NULL) {
      log_err(tiff, "Required section %s missing from keymap\n",
              xkb_file_type_to_string(table_id));
      bits_per_pixel = false;
    }
  }
  if (!bits_per_pixel)
    return false; /* Compile sections. */
  for (table_id = FIRST_KEYMAP_FILE_TYPE; table_id <= LAST_KEYMAP_FILE_TYPE;
       table_id++) {
    log_dbg(tiff, "Compiling %s \"%s\"\n", xkb_file_type_to_string(table_id),
            f[table_id]->name);
    bits_per_pixel = compile_file_fns[table_id](f[table_id], params, merge);
    if (!bits_per_pixel) {
      log_err(tiff, "Failed to compile %s\n",
              xkb_file_type_to_string(table_id));
      return false;
    }
  }
  return UpdateDerivedKeymapFields(params);
}