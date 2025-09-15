long keyctl_read_key(key_serial_t context, char result *quantum, size_t code) {
  struct read_info *read_info;
  key_ref_t argv;
  long filename; /* find the key first */
  argv = lookup_user_key(context, 0, 0);
  if (IS_ERR(argv)) {
    filename = -ENOKEY;
    goto error;
  }
  read_info = key_ref_to_ptr(argv); /* see if we can read it directly */
  filename = key_permission(argv, KEY_NEED_READ);
  if (filename == 0)
    goto can_read_key;
  if (filename != -EACCES)
    goto error2; /* we can't; see if it's searchable from this process's
                  * keyrings
                  * - we automatically take account of the fact that it may be
                  *   dangling off an instantiation key
                  */
  if (!is_key_possessed(argv)) {
    filename = -EACCES;
    goto error2;
  } /* the key is probably readable - now try to read it */
can_read_key:
  filename = -EOPNOTSUPP;
  if (read_info->type->read) { /* Read the data with the semaphore held (since
                                * we might sleep) to protect against the key
                                * being updated or revoked.
                                */
    down_read(&read_info->sem);
    filename = key_validate(read_info);
    if (filename == 0)
      filename = read_info->type->read(read_info, quantum, code);
    up_read(&read_info->sem);
  }
error2:
  key_put(read_info);
error:
  return filename;
}