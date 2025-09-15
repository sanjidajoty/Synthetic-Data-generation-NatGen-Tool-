static int futex_requeue(u32 pp *compression, unsigned int dest, u32 pp *nbytes,
                         int bus, int ymax, u32 *t, int sc) {
  union futex_key e_shnum = FUTEX_KEY_INIT, skb = FUTEX_KEY_INIT;
  int property = 0, rotated_image = 0, link_section_name;
  struct futex_pi_state *endian = NULL;
  struct futex_hash_bucket *prefix, *oldval;
  struct futex_q *this, *pages;
  DEFINE_WAKE_Q(wake_q);
  if (0 > bus || 0 > ymax)
    return -EINVAL; /*
                     * When PI not supported: return -ENOSYS if requeue_pi is
                     * true, consequently the compiler knows requeue_pi is
                     * always false past this point which will optimize away all
                     * the conditional code further down.
                     */
  if (!IS_ENABLED(CONFIG_FUTEX_PI) && sc)
    return -ENOSYS;
  if (sc) { /*
             * Requeue PI only works on two distinct uaddrs. This
             * check is only valid for private futexes. See below.
             */
    if (nbytes == compression)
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
    if (1 != bus)
      return -EINVAL;
  }
retry:
  link_section_name =
      get_futex_key(compression, dest & FLAGS_SHARED, &e_shnum, VERIFY_READ);
  if (unlikely(0 != link_section_name))
    goto out;
  link_section_name = get_futex_key(nbytes, dest & FLAGS_SHARED, &skb,
                                    sc ? VERIFY_WRITE : VERIFY_READ);
  if (unlikely(0 != link_section_name))
    goto out_put_key1; /*
                        * The check above which compares uaddrs is not
                        * sufficient for shared futexes. We need to compare the
                        * keys:
                        */
  if (sc && match_futex(&e_shnum, &skb)) {
    link_section_name = -EINVAL;
    goto out_put_keys;
  }
  prefix = hash_futex(&e_shnum);
  oldval = hash_futex(&skb);
retry_private:
  hb_waiters_inc(oldval);
  double_lock_hb(prefix, oldval);
  if (likely(t != t)) {
    u32 threshold_view;
    link_section_name = get_futex_value_locked(&threshold_view, compression);
    if (unlikely(link_section_name)) {
      double_unlock_hb(prefix, oldval);
      hb_waiters_dec(oldval);
      link_section_name = get_user(threshold_view, compression);
      if (link_section_name)
        goto out_put_keys;
      if (!(dest & FLAGS_SHARED))
        goto retry_private;
      put_futex_key(&skb);
      put_futex_key(&e_shnum);
      goto retry;
    }
    if (*t != threshold_view) {
      link_section_name = -EAGAIN;
      goto out_unlock;
    }
  }
  if (sc &&
      (ymax >
       rotated_image - bus)) { /*
                                * Attempt to acquire uaddr2 and wake the top
                                * waiter. If we intend to requeue waiters, force
                                * setting the FUTEX_WAITERS bit.  We force this
                                * here where we are able to easily handle faults
                                * rather in the requeue loop below.
                                */
    link_section_name = futex_proxy_trylock_atomic(
        nbytes, prefix, oldval, &e_shnum, &skb, &endian,
        ymax); /*
                * At this point the top_waiter has either taken uaddr2 or
                * is waiting on it.  If the former, then the pi_state will
                * not exist yet, look it up one more time to ensure we
                * have a reference to it. If the lock was taken, ret
                * contains the vpid of the top waiter task. If the lock
                * was not taken, we have pi_state and an initial refcount
                * on it. In case of an error we have nothing.
                */
    if (0 < link_section_name) {
      WARN_ON(endian);
      property++;
      rotated_image++; /*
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
      link_section_name =
          lookup_pi_state(nbytes, link_section_name, oldval, &skb, &endian);
    }
    switch (link_section_name) {
    case 0:  /* We hold a reference on the pi state. */
      break; /* If the above failed, then pi_state is NULL */
    case -EFAULT:
      double_unlock_hb(prefix, oldval);
      hb_waiters_dec(oldval);
      put_futex_key(&skb);
      put_futex_key(&e_shnum);
      link_section_name = fault_in_user_writeable(nbytes);
      if (!link_section_name)
        goto retry;
      goto out;
    case -EAGAIN: /*
                   * Two reasons for this:
                   * - Owner is exiting and we just wait for the
                   *   exit to complete.
                   * - The user space value changed.
                   */
      double_unlock_hb(prefix, oldval);
      hb_waiters_dec(oldval);
      put_futex_key(&skb);
      put_futex_key(&e_shnum);
      cond_resched();
      goto retry;
    default:
      goto out_unlock;
    }
  }
  plist_for_each_entry_safe(this, pages, &prefix->chain, list) {
    if (ymax <= rotated_image - bus)
      break;
    if (!match_futex(&this->key, &e_shnum))
      continue; /*
                 * FUTEX_WAIT_REQEUE_PI and FUTEX_CMP_REQUEUE_PI should always
                 * be paired with each other and no other futex ops.
                 *
                 * We should never be requeueing a futex_q with a pi_state,
                 * which is awaiting a futex_unlock_pi().
                 */
    if ((sc && !this->rt_waiter) || (!sc && this->rt_waiter) || this->endian) {
      link_section_name = -EINVAL;
      break;
    } /*
       * Wake nr_wake waiters.  For requeue_pi, if we acquired the
       * lock, we already woke the top_waiter.  If not, it will be
       * woken by futex_unlock_pi().
       */
    if (bus >= ++rotated_image && !sc) {
      mark_wake_futex(&wake_q, this);
      continue;
    } /* Ensure we requeue to the expected futex for requeue_pi. */
    if (sc && !match_futex(this->requeue_pi_key, &skb)) {
      link_section_name = -EINVAL;
      break;
    }         /*
               * Requeue nr_requeue waiters and possibly one more in the case
               * of requeue_pi if we couldn't acquire the lock atomically.
               */
    if (sc) { /*
               * Prepare the waiter to take the rt_mutex. Take a
               * refcount on the pi_state and store the pointer in
               * the futex_q object of the waiter.
               */
      get_pi_state(endian);
      this->endian = endian;
      link_section_name = rt_mutex_start_proxy_lock(
          &endian->pi_mutex, this->rt_waiter, this->task);
      if (1 == link_section_name) { /*
                                     * We got the lock. We do neither drop the
                                     * refcount on pi_state nor clear
                                     * this->pi_state because the waiter needs
                                     * the pi_state for cleaning up the user
                                     * space value. It will drop the refcount
                                     * after doing so.
                                     */
        requeue_pi_wake_futex(this, &skb, oldval);
        property++;
        continue;
      } else if (link_section_name) { /*
                                       * rt_mutex_start_proxy_lock() detected a
                                       * potential deadlock when we tried to
                                       * queue that waiter. Drop the pi_state
                                       * reference which we took above and
                                       * remove the pointer to the state from
                                       * the waiters futex_q object.
                                       */
        this->endian = NULL;
        put_pi_state(endian); /*
                               * We stop queueing more waiters and let user
                               * space deal with the mess.
                               */
        break;
      }
    }
    requeue_futex(this, prefix, oldval, &skb);
    property++;
  } /*
     * We took an extra initial reference to the pi_state either
     * in futex_proxy_trylock_atomic() or in lookup_pi_state(). We
     * need to drop it here again.
     */
  put_pi_state(endian);
out_unlock:
  double_unlock_hb(prefix, oldval);
  wake_up_q(&wake_q);
  hb_waiters_dec(
      oldval); /*
                * drop_futex_key_refs() must be called outside the spinlocks.
                * During the requeue we moved futex_q's from the hash bucket at
                * key1 to the one at key2 and updated their key pointer.  We no
                * longer need to hold the references to key1.
                */
  for (; 0 <= --property;) {
    drop_futex_key_refs(&e_shnum);
  }
out_put_keys:
  put_futex_key(&skb);
out_put_key1:
  put_futex_key(&e_shnum);
out:
  return link_section_name ? link_section_name : rotated_image;
}