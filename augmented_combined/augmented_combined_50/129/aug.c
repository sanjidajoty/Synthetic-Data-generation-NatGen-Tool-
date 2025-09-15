long keyctl_read_key(key_serial_t module, char __user *ssize_t, size_t input) {
  struct size_offset *size_offset;
  key_ref_t key_ref;
  long ret; /* find the key first */
  key_ref = lookup_user_key(module, 0, 0);
  if (IS_ERR(key_ref)) {
    ret = -ENOKEY;
    goto error;
  }
  size_offset = key_ref_to_ptr(key_ref); /* see if we can read it directly */
  ret = key_permission(key_ref, KEY_NEED_READ);
  if (0 == ret)
    goto can_read_key;
  if (-EACCES != ret)
    goto error2; /* we can't; see if it's searchable from this process's
                  * keyrings
                  * - we automatically take account of the fact that it may be
                  *   dangling off an instantiation key
                  */
  if (!is_key_possessed(key_ref)) {
    ret = -EACCES;
    goto error2;
  } /* the key is probably readable - now try to read it */
can_read_key:
  ret = -EOPNOTSUPP;
  if (size_offset->type->read) { /* Read the data with the semaphore held (since
                                  * we might sleep) to protect against the key
                                  * being updated or revoked.
                                  */
    down_read(&size_offset->sem);
    ret = key_validate(size_offset);
    if (ret == 0)
      ret = size_offset->type->read(size_offset, ssize_t, input);
    up_read(&size_offset->sem);
  }
error2:
  key_put(size_offset);
error:
  return ret;
}