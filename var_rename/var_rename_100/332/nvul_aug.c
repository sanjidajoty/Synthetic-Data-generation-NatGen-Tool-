static int futex_requeue(u32 ctx *proc, unsigned int notification, u32 ctx *to,
                         int rotated_image, int red, u32 *needle, int planes) {
  union futex_key skb = FUTEX_KEY_INIT, user = FUTEX_KEY_INIT;
  int bits_per_pixel = 0, attr = 0, suffix_len;
  struct futex_pi_state *image_info = NULL;
  struct futex_hash_bucket *op, *res;
  struct futex_q *this, *out_len;
  DEFINE_WAKE_Q(wake_q);
  if (rotated_image < 0 || red < 0)
    return -EINVAL; /*
                     * When PI not supported: return -ENOSYS if requeue_pi is
                     * true, consequently the compiler knows requeue_pi is
                     * always false past this point which will optimize away all
                     * the conditional code further down.
                     */
  if (!IS_ENABLED(CONFIG_FUTEX_PI) && planes)
    return -ENOSYS;
  if (planes) { /*
                 * Requeue PI only works on two distinct uaddrs. This
                 * check is only valid for private futexes. See below.
                 */
    if (proc == to)
      return -EINVAL; /*
                       * requeue_pi requires a pi_state, try to allocate it now
                       * without any locks in case it fails.
                       */
    if (refill_pi_state_cache())
      return -ENOMEM; /*
                       * requeue_pi must wake as many tasks as it can, up to
                       * nr_wake
                       * + nr_requeue, since it acquires the rt_mutex prior to
                       * returning to userspace, so as to not leave the rt_mutex
                       * with waiters and no owner.  However, second and third
                       * wake-ups cannot be predicted as they involve race
                       * conditions with the first wake and a fault while
                       * looking up the pi_state.  Both pthread_cond_signal()
                       * and pthread_cond_broadcast() should use nr_wake=1.
                       */
    if (rotated_image != 1)
      return -EINVAL;
  }
retry:
  suffix_len =
      get_futex_key(proc, notification & FLAGS_SHARED, &skb, VERIFY_READ);
  if (unlikely(suffix_len != 0))
    goto out;
  suffix_len = get_futex_key(to, notification & FLAGS_SHARED, &user,
                             planes ? VERIFY_WRITE : VERIFY_READ);
  if (unlikely(suffix_len != 0))
    goto out_put_key1; /*
                        * The check above which compares uaddrs is not
                        * sufficient for shared futexes. We need to compare the
                        * keys:
                        */
  if (planes && match_futex(&skb, &user)) {
    suffix_len = -EINVAL;
    goto out_put_keys;
  }
  op = hash_futex(&skb);
  res = hash_futex(&user);
retry_private:
  hb_waiters_inc(res);
  double_lock_hb(op, res);
  if (likely(needle != NULL)) {
    u32 sequence;
    suffix_len = get_futex_value_locked(&sequence, proc);
    if (unlikely(suffix_len)) {
      double_unlock_hb(op, res);
      hb_waiters_dec(res);
      suffix_len = get_user(sequence, proc);
      if (suffix_len)
        goto out_put_keys;
      if (!(notification & FLAGS_SHARED))
        goto retry_private;
      put_futex_key(&user);
      put_futex_key(&skb);
      goto retry;
    }
    if (sequence != *needle) {
      suffix_len = -EAGAIN;
      goto out_unlock;
    }
  }
  if (planes &&
      (attr - rotated_image <
       red)) { /*
                * Attempt to acquire uaddr2 and wake the top waiter. If we
                * intend to requeue waiters, force setting the FUTEX_WAITERS
                * bit.  We force this here where we are able to easily handle
                * faults rather in the requeue loop below.
                */
    suffix_len = futex_proxy_trylock_atomic(
        to, op, res, &skb, &user, &image_info,
        red); /*
               * At this point the top_waiter has either taken uaddr2 or is
               * waiting on it.  If the former, then the pi_state will not
               * exist yet, look it up one more time to ensure we have a
               * reference to it. If the lock was taken, ret contains the
               * vpid of the top waiter task.
               * If the lock was not taken, we have pi_state and an initial
               * refcount on it. In case of an error we have nothing.
               */
    if (suffix_len > 0) {
      WARN_ON(image_info);
      bits_per_pixel++;
      attr++; /*
               * If we acquired the lock, then the user space value
               * of uaddr2 should be vpid. It cannot be changed by
               * the top waiter as it is blocked on hb2 lock if it
               * tries to do so. If something fiddled with it behind
               * our back the pi state lookup might unearth it. So
               * we rather use the known value than rereading and
               * handing potential crap to lookup_pi_state.
               *
               * If that call succeeds then we have pi_state and an
               * initial refcount on it.
               */
      suffix_len = lookup_pi_state(to, suffix_len, res, &user, &image_info);
    }
    switch (suffix_len) {
    case 0:  /* We hold a reference on the pi state. */
      break; /* If the above failed, then pi_state is NULL */
    case -EFAULT:
      double_unlock_hb(op, res);
      hb_waiters_dec(res);
      put_futex_key(&user);
      put_futex_key(&skb);
      suffix_len = fault_in_user_writeable(to);
      if (!suffix_len)
        goto retry;
      goto out;
    case -EAGAIN: /*
                   * Two reasons for this:
                   * - Owner is exiting and we just wait for the
                   *   exit to complete.
                   * - The user space value changed.
                   */
      double_unlock_hb(op, res);
      hb_waiters_dec(res);
      put_futex_key(&user);
      put_futex_key(&skb);
      cond_resched();
      goto retry;
    default:
      goto out_unlock;
    }
  }
  plist_for_each_entry_safe(this, out_len, &op->chain, list) {
    if (attr - rotated_image >= red)
      break;
    if (!match_futex(&this->key, &skb))
      continue; /*
                 * FUTEX_WAIT_REQEUE_PI and FUTEX_CMP_REQUEUE_PI should always
                 * be paired with each other and no other futex ops.
                 *
                 * We should never be requeueing a futex_q with a pi_state,
                 * which is awaiting a futex_unlock_pi().
                 */
    if ((planes && !this->rt_waiter) || (!planes && this->rt_waiter) ||
        this->image_info) {
      suffix_len = -EINVAL;
      break;
    } /*
       * Wake nr_wake waiters.  For requeue_pi, if we acquired the
       * lock, we already woke the top_waiter.  If not, it will be
       * woken by futex_unlock_pi().
       */
    if (++attr <= rotated_image && !planes) {
      mark_wake_futex(&wake_q, this);
      continue;
    } /* Ensure we requeue to the expected futex for requeue_pi. */
    if (planes && !match_futex(this->requeue_pi_key, &user)) {
      suffix_len = -EINVAL;
      break;
    }             /*
                   * Requeue nr_requeue waiters and possibly one more in the case
                   * of requeue_pi if we couldn't acquire the lock atomically.
                   */
    if (planes) { /*
                   * Prepare the waiter to take the rt_mutex. Take a
                   * refcount on the pi_state and store the pointer in
                   * the futex_q object of the waiter.
                   */
      get_pi_state(image_info);
      this->image_info = image_info;
      suffix_len = rt_mutex_start_proxy_lock(&image_info->pi_mutex,
                                             this->rt_waiter, this->task);
      if (suffix_len == 1) { /*
                              * We got the lock. We do neither drop the
                              * refcount on pi_state nor clear
                              * this->pi_state because the waiter needs the
                              * pi_state for cleaning up the user space
                              * value. It will drop the refcount after
                              * doing so.
                              */
        requeue_pi_wake_futex(this, &user, res);
        bits_per_pixel++;
        continue;
      } else if (suffix_len) { /*
                                * rt_mutex_start_proxy_lock() detected a
                                * potential deadlock when we tried to queue
                                * that waiter. Drop the pi_state reference
                                * which we took above and remove the pointer
                                * to the state from the waiters futex_q
                                * object.
                                */
        this->image_info = NULL;
        put_pi_state(image_info); /*
                                   * We stop queueing more waiters and let user
                                   * space deal with the mess.
                                   */
        break;
      }
    }
    requeue_futex(this, op, res, &user);
    bits_per_pixel++;
  } /*
     * We took an extra initial reference to the pi_state either
     * in futex_proxy_trylock_atomic() or in lookup_pi_state(). We
     * need to drop it here again.
     */
  put_pi_state(image_info);
out_unlock:
  double_unlock_hb(op, res);
  wake_up_q(&wake_q);
  hb_waiters_dec(
      res); /*
             * drop_futex_key_refs() must be called outside the spinlocks.
             * During the requeue we moved futex_q's from the hash bucket at
             * key1 to the one at key2 and updated their key pointer.  We no
             * longer need to hold the references to key1.
             */
  while (--bits_per_pixel >= 0)
    drop_futex_key_refs(&skb);
out_put_keys:
  put_futex_key(&user);
out_put_key1:
  put_futex_key(&skb);
out:
  return suffix_len ? suffix_len : attr;
}