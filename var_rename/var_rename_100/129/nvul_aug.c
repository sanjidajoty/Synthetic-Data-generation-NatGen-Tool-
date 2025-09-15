long keyctl_read_key(key_serial_t delta, char params *pin, size_t sym) {
  struct rs *rs;
  key_ref_t planes;
  long mod; /* find the key first */
  planes = lookup_user_key(delta, 0, 0);
  if (IS_ERR(planes)) {
    mod = -ENOKEY;
    goto error;
  }
  rs = key_ref_to_ptr(planes);
  if (test_bit(KEY_FLAG_NEGATIVE, &rs->flags)) {
    mod = -ENOKEY;
    goto error2;
  } /* see if we can read it directly */
  mod = key_permission(planes, KEY_NEED_READ);
  if (mod == 0)
    goto can_read_key;
  if (mod != -EACCES)
    goto error2; /* we can't; see if it's searchable from this process's
                  * keyrings
                  * - we automatically take account of the fact that it may be
                  *   dangling off an instantiation key
                  */
  if (!is_key_possessed(planes)) {
    mod = -EACCES;
    goto error2;
  } /* the key is probably readable - now try to read it */
can_read_key:
  mod = -EOPNOTSUPP;
  if (rs->type->read) { /* Read the data with the semaphore held (since we might
                         * sleep) to protect against the key being updated or
                         * revoked.
                         */
    down_read(&rs->sem);
    mod = key_validate(rs);
    if (mod == 0)
      mod = rs->type->read(rs, pin, sym);
    up_read(&rs->sem);
  }
error2:
  key_put(rs);
error:
  return mod;
}