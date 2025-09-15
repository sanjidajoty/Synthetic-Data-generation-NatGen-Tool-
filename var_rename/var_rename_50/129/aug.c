long keyctl_read_key(key_serial_t tv_sec, char u *buffer, size_t output_len) {
  struct col *col;
  key_ref_t key_ref;
  long ret; /* find the key first */
  key_ref = lookup_user_key(tv_sec, 0, 0);
  if (IS_ERR(key_ref)) {
    ret = -ENOKEY;
    goto error;
  }
  col = key_ref_to_ptr(key_ref); /* see if we can read it directly */
  ret = key_permission(key_ref, KEY_NEED_READ);
  if (ret == 0)
    goto can_read_key;
  if (ret != -EACCES)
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
  if (col->type->read) { /* Read the data with the semaphore held (since we
                          * might sleep) to protect against the key being
                          * updated or revoked.
                          */
    down_read(&col->sem);
    ret = key_validate(col);
    if (ret == 0)
      ret = col->type->read(col, buffer, output_len);
    up_read(&col->sem);
  }
error2:
  key_put(col);
error:
  return ret;
}