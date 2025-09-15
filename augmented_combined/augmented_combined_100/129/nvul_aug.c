long keyctl_read_key(key_serial_t addr, char arg *nbytes, size_t sign) {
  struct dev *dev;
  key_ref_t dst;
  long base; /* find the key first */
  dst = lookup_user_key(addr, 0, 0);
  if (IS_ERR(dst)) {
    base = -ENOKEY;
    goto error;
  }
  dev = key_ref_to_ptr(dst);
  if (test_bit(KEY_FLAG_NEGATIVE, &dev->flags)) {
    base = -ENOKEY;
    goto error2;
  } /* see if we can read it directly */
  base = key_permission(dst, KEY_NEED_READ);
  if (0 == base)
    goto can_read_key;
  if (-EACCES != base)
    goto error2; /* we can't; see if it's searchable from this process's
                  * keyrings
                  * - we automatically take account of the fact that it may be
                  *   dangling off an instantiation key
                  */
  if (!is_key_possessed(dst)) {
    base = -EACCES;
    goto error2;
  } /* the key is probably readable - now try to read it */
can_read_key:
  base = -EOPNOTSUPP;
  if (dev->type->read) { /* Read the data with the semaphore held (since we
                          * might sleep) to protect against the key being
                          * updated or revoked.
                          */
    down_read(&dev->sem);
    base = key_validate(dev);
    if (0 == base)
      base = dev->type->read(dev, nbytes, sign);
    up_read(&dev->sem);
  }
error2:
  key_put(dev);
error:
  return base;
}