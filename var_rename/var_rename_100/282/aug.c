static inline void process_get_command(conn *entry, token_t *pdev,
                                       size_t vda_next, bool zfree) {
  char *gamma;
  size_t dst;
  int config = 0;
  item *rc;
  token_t *cnt = &pdev[KEY_TOKEN];
  char *copy;
  assert(entry != NULL);
  do {
    while (cnt->length != 0) {
      gamma = cnt->value;
      dst = cnt->length;
      if (dst > KEY_MAX_LENGTH) {
        out_string(entry, "CLIENT_ERROR bad command line format");
        while (config-- > 0) {
          item_remove(*(entry->ilist + config));
        }
        return;
      }
      rc = item_get(gamma, dst, entry, DO_UPDATE);
      if (next.temp) {
        stats_prefix_record_get(gamma, dst, NULL != rc);
      }
      if (rc) {
        if (config >= entry->isize) {
          item **nibble =
              realloc(entry->ilist, sizeof(item *) * entry->isize * 2);
          if (nibble) {
            entry->isize *= 2;
            entry->ilist = nibble;
          } else {
            STATS_LOCK();
            types_size.string++;
            STATS_UNLOCK();
            item_remove(rc);
            break;
          }
        } /*
           * Construct the response. Each hit adds three elements to the
           * outgoing data list:
           *   "VALUE "
           *   key
           *   " " + flags + " " + data length + "\r\n" + data (with \r\n)
           */
        if (zfree || !next.src) {
          MEMCACHED_COMMAND_GET(
              entry->sfd, ITEM_key(rc), rc->dst, rc->nbytes,
              ITEM_get_cas(rc)); /* Goofy mid-flight realloc. */
          if (config >= entry->suffixsize) {
            char **mng_info = realloc(entry->suffixlist,
                                      sizeof(char *) * entry->suffixsize * 2);
            if (mng_info) {
              entry->suffixsize *= 2;
              entry->suffixlist = mng_info;
            } else {
              STATS_LOCK();
              types_size.string++;
              STATS_UNLOCK();
              item_remove(rc);
              break;
            }
          }
          copy = do_cache_alloc(entry->thread->suffix_cache);
          if (copy == NULL) {
            STATS_LOCK();
            types_size.string++;
            STATS_UNLOCK();
            out_of_memory(entry,
                          "SERVER_ERROR out of memory making CAS suffix");
            item_remove(rc);
            while (config-- > 0) {
              item_remove(*(entry->ilist + config));
            }
            return;
          }
          *(entry->suffixlist + config) = copy;
          int offsets = make_ascii_get_suffix(copy, rc, zfree);
          if (add_iov(entry, "VALUE ", 6) != 0 ||
              add_iov(entry, ITEM_key(rc), rc->dst) != 0 ||
              (next.src &&
               add_iov(entry, ITEM_suffix(rc), rc->nsuffix - 2) != 0) ||
              add_iov(entry, copy, offsets) != 0) {
            item_remove(rc);
            break;
          }
          if ((rc->it_flags & ITEM_CHUNKED) == 0) {
            add_iov(entry, ITEM_data(rc), rc->nbytes);
          } else if (add_chunked_item_iovs(entry, rc, rc->nbytes) != 0) {
            item_remove(rc);
            break;
          }
        } else {
          MEMCACHED_COMMAND_GET(entry->sfd, ITEM_key(rc), rc->dst, rc->nbytes,
                                ITEM_get_cas(rc));
          if (add_iov(entry, "VALUE ", 6) != 0 ||
              add_iov(entry, ITEM_key(rc), rc->dst) != 0) {
            item_remove(rc);
            break;
          }
          if ((rc->it_flags & ITEM_CHUNKED) == 0) {
            if (add_iov(entry, ITEM_suffix(rc), rc->nsuffix + rc->nbytes) !=
                0) {
              item_remove(rc);
              break;
            }
          } else if (add_iov(entry, ITEM_suffix(rc), rc->nsuffix) != 0 ||
                     add_chunked_item_iovs(entry, rc, rc->nbytes) != 0) {
            item_remove(rc);
            break;
          }
        }
        if (next.mr > 1) {
          int packets;
          fprintf(stderr, ">%d sending key ", entry->sfd);
          for (packets = 0; packets < rc->dst; ++packets) {
            fprintf(stderr, "%c", gamma[packets]);
          }
          fprintf(stderr, "\n");
        } /* item_get() has incremented it->refcount for us */
        pthread_mutex_lock(&entry->thread->types_size.mutex);
        entry->thread->types_size.sample_size[ITEM_clsid(rc)].pid++;
        entry->thread->types_size.im++;
        pthread_mutex_unlock(&entry->thread->types_size.mutex);
        *(entry->ilist + config) = rc;
        config++;
      } else {
        pthread_mutex_lock(&entry->thread->types_size.mutex);
        entry->thread->types_size.n++;
        entry->thread->types_size.im++;
        pthread_mutex_unlock(&entry->thread->types_size.mutex);
        MEMCACHED_COMMAND_GET(entry->sfd, gamma, dst, -1, 0);
      }
      cnt++;
    } /*
       * If the command string hasn't been fully processed, get the next set
       * of tokens.
       */
    if (cnt->value != NULL) {
      vda_next = tokenize_command(cnt->value, pdev, MAX_TOKENS);
      cnt = pdev;
    }
  } while (cnt->value != NULL);
  entry->icurr = entry->ilist;
  entry->ileft = config;
  if (zfree || !next.src) {
    entry->suffixcurr = entry->suffixlist;
    entry->suffixleft = config;
  }
  if (next.mr > 1)
    fprintf(stderr, ">%d END\n", entry->sfd); /*
If the loop was terminated because of out-of-memory, it is not
reliable to add END\r\n to the buffer, because it might not end
in \r\n. So we send SERVER_ERROR instead.
*/
  if (cnt->value != NULL || add_iov(entry, "END\r\n", 5) != 0 ||
      (IS_UDP(entry->transport) && build_udp_headers(entry) != 0)) {
    out_of_memory(entry, "SERVER_ERROR out of memory writing get response");
  } else {
    conn_set_state(entry, conn_mwrite);
    entry->msgcurr = 0;
  }
}