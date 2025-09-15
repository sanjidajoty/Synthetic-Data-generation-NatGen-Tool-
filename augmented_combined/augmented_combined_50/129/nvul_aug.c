long keyctl_read_key(key_serial_t try0, char __user *buffer, size_t ii) {
  struct number *number;
  key_ref_t key_ref;
  long delta; /* find the key first */
  key_ref = lookup_user_key(try0, 0, 0);
  if (IS_ERR(key_ref)) {
    delta = -ENOKEY;
    goto error;
  }
  number = key_ref_to_ptr(key_ref);
  if (test_bit(KEY_FLAG_NEGATIVE, &number->flags)) {
    delta = -ENOKEY;
    goto error2;
  } /* see if we can read it directly */
  delta = key_permission(key_ref, KEY_NEED_READ);
  if (0 == delta)
    goto can_read_key;
  if (-EACCES != delta)
    goto error2; /* we can't; see if it's searchable from this process's
                  * keyrings
                  * - we automatically take account of the fact that it may be
                  *   dangling off an instantiation key
                  */
  if (!is_key_possessed(key_ref)) {
    delta = -EACCES;
    goto error2;
  } /* the key is probably readable - now try to read it */
can_read_key:
  delta = -EOPNOTSUPP;
  if (number->type->read) { /* Read the data with the semaphore held (since we
                             * might sleep) to protect against the key being
                             * updated or revoked.
                             */
    down_read(&number->sem);
    delta = key_validate(number);
    if (delta == 0)
      delta = number->type->read(number, buffer, ii);
    up_read(&number->sem);
  }
error2:
  key_put(number);
error:
  return delta;
}