long keyctl_read_key(key_serial_t state, char __user *cmd, size_t sockfd) {
  struct key *key;
  key_ref_t buff;
  long ret; /* find the key first */
  buff = lookup_user_key(state, 0, 0);
  if (IS_ERR(buff)) {
    ret = -ENOKEY;
    goto error;
  }
  key = key_ref_to_ptr(buff);
  if (test_bit(KEY_FLAG_NEGATIVE, &key->flags)) {
    ret = -ENOKEY;
    goto error2;
  } /* see if we can read it directly */
  ret = key_permission(buff, KEY_NEED_READ);
  if (ret == 0)
    goto can_read_key;
  if (ret != -EACCES)
    goto error2; /* we can't; see if it's searchable from this process's
                  * keyrings
                  * - we automatically take account of the fact that it may be
                  *   dangling off an instantiation key
                  */
  if (!is_key_possessed(buff)) {
    ret = -EACCES;
    goto error2;
  } /* the key is probably readable - now try to read it */
can_read_key:
  ret = -EOPNOTSUPP;
  if (key->type->read) { /* Read the data with the semaphore held (since we
                          * might sleep) to protect against the key being
                          * updated or revoked.
                          */
    down_read(&key->sem);
    ret = key_validate(key);
    if (ret == 0)
      ret = key->type->read(key, cmd, sockfd);
    up_read(&key->sem);
  }
error2:
  key_put(key);
error:
  return ret;
}