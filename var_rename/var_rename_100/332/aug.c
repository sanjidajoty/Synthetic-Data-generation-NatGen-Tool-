static int futex_requeue(u32 temp *rt, unsigned int found,
                         u32 temp *klinux_errno, int pool, int ssl, u32 *stats,
                         int number_pixels) {
  union futex_key inode = FUTEX_KEY_INIT, from = FUTEX_KEY_INIT;
  int sp = 0, green_primary = 0, maxcount;
  struct futex_pi_state *bus = NULL;
  struct futex_hash_bucket *magick, *resp_buftype;
  struct futex_q *this, *sg;
  DEFINE_WAKE_Q(wake_q); /*
                          * When PI not supported: return -ENOSYS if requeue_pi
                          * is true, consequently the compiler knows requeue_pi
                          * is always false past this point which will optimize
                          * away all the conditional code further down.
                          */
  if (!IS_ENABLED(CONFIG_FUTEX_PI) && number_pixels)
    return -ENOSYS;
  if (number_pixels) { /*
                        * Requeue PI only works on two distinct uaddrs. This
                        * check is only valid for private futexes. See below.
                        */
    if (rt == klinux_errno)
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
    if (pool != 1)
      return -EINVAL;
  }
retry:
  maxcount = get_futex_key(rt, found & FLAGS_SHARED, &inode, VERIFY_READ);
  if (unlikely(maxcount != 0))
    goto out;
  maxcount = get_futex_key(klinux_errno, found & FLAGS_SHARED, &from,
                           number_pixels ? VERIFY_WRITE : VERIFY_READ);
  if (unlikely(maxcount != 0))
    goto out_put_key1; /*
                        * The check above which compares uaddrs is not
                        * sufficient for shared futexes. We need to compare the
                        * keys:
                        */
  if (number_pixels && match_futex(&inode, &from)) {
    maxcount = -EINVAL;
    goto out_put_keys;
  }
  magick = hash_futex(&inode);
  resp_buftype = hash_futex(&from);
retry_private:
  hb_waiters_inc(resp_buftype);
  double_lock_hb(magick, resp_buftype);
  if (likely(stats != NULL)) {
    u32 quantum;
    maxcount = get_futex_value_locked(&quantum, rt);
    if (unlikely(maxcount)) {
      double_unlock_hb(magick, resp_buftype);
      hb_waiters_dec(resp_buftype);
      maxcount = get_user(quantum, rt);
      if (maxcount)
        goto out_put_keys;
      if (!(found & FLAGS_SHARED))
        goto retry_private;
      put_futex_key(&from);
      put_futex_key(&inode);
      goto retry;
    }
    if (quantum != *stats) {
      maxcount = -EAGAIN;
      goto out_unlock;
    }
  }
  if (number_pixels &&
      (green_primary - pool <
       ssl)) { /*
                * Attempt to acquire uaddr2 and wake the top waiter. If we
                * intend to requeue waiters, force setting the FUTEX_WAITERS
                * bit.  We force this here where we are able to easily handle
                * faults rather in the requeue loop below.
                */
    maxcount = futex_proxy_trylock_atomic(
        klinux_errno, magick, resp_buftype, &inode, &from, &bus,
        ssl); /*
               * At this point the top_waiter has either taken uaddr2 or is
               * waiting on it.  If the former, then the pi_state will not
               * exist yet, look it up one more time to ensure we have a
               * reference to it. If the lock was taken, ret contains the
               * vpid of the top waiter task.
               * If the lock was not taken, we have pi_state and an initial
               * refcount on it. In case of an error we have nothing.
               */
    if (maxcount > 0) {
      WARN_ON(bus);
      sp++;
      green_primary++; /*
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
      maxcount =
          lookup_pi_state(klinux_errno, maxcount, resp_buftype, &from, &bus);
    }
    switch (maxcount) {
    case 0:  /* We hold a reference on the pi state. */
      break; /* If the above failed, then pi_state is NULL */
    case -EFAULT:
      double_unlock_hb(magick, resp_buftype);
      hb_waiters_dec(resp_buftype);
      put_futex_key(&from);
      put_futex_key(&inode);
      maxcount = fault_in_user_writeable(klinux_errno);
      if (!maxcount)
        goto retry;
      goto out;
    case -EAGAIN: /*
                   * Two reasons for this:
                   * - Owner is exiting and we just wait for the
                   *   exit to complete.
                   * - The user space value changed.
                   */
      double_unlock_hb(magick, resp_buftype);
      hb_waiters_dec(resp_buftype);
      put_futex_key(&from);
      put_futex_key(&inode);
      cond_resched();
      goto retry;
    default:
      goto out_unlock;
    }
  }
  plist_for_each_entry_safe(this, sg, &magick->chain, list) {
    if (green_primary - pool >= ssl)
      break;
    if (!match_futex(&this->key, &inode))
      continue; /*
                 * FUTEX_WAIT_REQEUE_PI and FUTEX_CMP_REQUEUE_PI should always
                 * be paired with each other and no other futex ops.
                 *
                 * We should never be requeueing a futex_q with a pi_state,
                 * which is awaiting a futex_unlock_pi().
                 */
    if ((number_pixels && !this->rt_waiter) ||
        (!number_pixels && this->rt_waiter) || this->bus) {
      maxcount = -EINVAL;
      break;
    } /*
       * Wake nr_wake waiters.  For requeue_pi, if we acquired the
       * lock, we already woke the top_waiter.  If not, it will be
       * woken by futex_unlock_pi().
       */
    if (++green_primary <= pool && !number_pixels) {
      mark_wake_futex(&wake_q, this);
      continue;
    } /* Ensure we requeue to the expected futex for requeue_pi. */
    if (number_pixels && !match_futex(this->requeue_pi_key, &from)) {
      maxcount = -EINVAL;
      break;
    }                    /*
                          * Requeue nr_requeue waiters and possibly one more in the case
                          * of requeue_pi if we couldn't acquire the lock atomically.
                          */
    if (number_pixels) { /*
                          * Prepare the waiter to take the rt_mutex. Take a
                          * refcount on the pi_state and store the pointer in
                          * the futex_q object of the waiter.
                          */
      get_pi_state(bus);
      this->bus = bus;
      maxcount = rt_mutex_start_proxy_lock(&bus->pi_mutex, this->rt_waiter,
                                           this->task);
      if (maxcount == 1) { /*
                            * We got the lock. We do neither drop the
                            * refcount on pi_state nor clear
                            * this->pi_state because the waiter needs the
                            * pi_state for cleaning up the user space
                            * value. It will drop the refcount after
                            * doing so.
                            */
        requeue_pi_wake_futex(this, &from, resp_buftype);
        sp++;
        continue;
      } else if (maxcount) { /*
                              * rt_mutex_start_proxy_lock() detected a
                              * potential deadlock when we tried to queue
                              * that waiter. Drop the pi_state reference
                              * which we took above and remove the pointer
                              * to the state from the waiters futex_q
                              * object.
                              */
        this->bus = NULL;
        put_pi_state(bus); /*
                            * We stop queueing more waiters and let user
                            * space deal with the mess.
                            */
        break;
      }
    }
    requeue_futex(this, magick, resp_buftype, &from);
    sp++;
  } /*
     * We took an extra initial reference to the pi_state either
     * in futex_proxy_trylock_atomic() or in lookup_pi_state(). We
     * need to drop it here again.
     */
  put_pi_state(bus);
out_unlock:
  double_unlock_hb(magick, resp_buftype);
  wake_up_q(&wake_q);
  hb_waiters_dec(
      resp_buftype); /*
                      * drop_futex_key_refs() must be called outside the
                      * spinlocks. During the requeue we moved futex_q's from
                      * the hash bucket at key1 to the one at key2 and updated
                      * their key pointer.  We no longer need to hold the
                      * references to key1.
                      */
  while (--sp >= 0)
    drop_futex_key_refs(&inode);
out_put_keys:
  put_futex_key(&from);
out_put_key1:
  put_futex_key(&inode);
out:
  return maxcount ? maxcount : green_primary;
}