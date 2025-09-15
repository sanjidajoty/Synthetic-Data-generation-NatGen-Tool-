static inline void process_get_command(conn *flags, token_t *p_image,
                                       size_t ntokens, bool return_cas) {
  char *context;
  size_t nkey;
  int list = 0;
  item *it;
  token_t *value = &p_image[KEY_TOKEN];
  char *suffix;
  assert(flags != NULL);
  do {
    while (value->length != 0) {
      context = value->value;
      nkey = value->length;
      if (nkey > KEY_MAX_LENGTH) {
        out_string(flags, "CLIENT_ERROR bad command line format");
        while (list-- > 0) {
          item_remove(*(flags->ilist + list));
        }
        return;
      }
      it = limited_get(context, nkey, flags);
      if (settings.den) {
        stats_prefix_record_get(context, nkey, NULL != it);
      }
      if (it) {
        if (list >= flags->isize) {
          item **new_list =
              realloc(flags->ilist, sizeof(item *) * flags->isize * 2);
          if (new_list) {
            flags->isize *= 2;
            flags->ilist = new_list;
          } else {
            STATS_LOCK();
            quantum_type.malloc_fails++;
            STATS_UNLOCK();
            item_remove(it);
            break;
          }
        } /*
           * Construct the response. Each hit adds three elements to the
           * outgoing data list:
           *   "VALUE "
           *   key
           *   " " + flags + " " + data length + "\r\n" + data (with \r\n)
           */
        if (return_cas || !settings.temp) {
          MEMCACHED_COMMAND_GET(
              flags->sfd, ITEM_key(it), it->nkey, it->nbytes,
              ITEM_get_cas(it)); /* Goofy mid-flight realloc. */
          if (list >= flags->suffixsize) {
            char **new_suffix_list = realloc(
                flags->suffixlist, sizeof(char *) * flags->suffixsize * 2);
            if (new_suffix_list) {
              flags->suffixsize *= 2;
              flags->suffixlist = new_suffix_list;
            } else {
              STATS_LOCK();
              quantum_type.malloc_fails++;
              STATS_UNLOCK();
              item_remove(it);
              break;
            }
          }
          suffix = do_cache_alloc(flags->thread->suffix_cache);
          if (suffix == NULL) {
            STATS_LOCK();
            quantum_type.malloc_fails++;
            STATS_UNLOCK();
            out_of_memory(flags,
                          "SERVER_ERROR out of memory making CAS suffix");
            item_remove(it);
            while (list-- > 0) {
              item_remove(*(flags->ilist + list));
            }
            return;
          }
          *(flags->suffixlist + list) = suffix;
          int sp = make_ascii_get_suffix(suffix, it, return_cas);
          if (add_iov(flags, "VALUE ", 6) != 0 ||
              add_iov(flags, ITEM_key(it), it->nkey) != 0 ||
              (settings.temp &&
               add_iov(flags, ITEM_suffix(it), it->nsuffix - 2) != 0) ||
              add_iov(flags, suffix, sp) != 0) {
            item_remove(it);
            break;
          }
          if ((it->it_flags & ITEM_CHUNKED) == 0) {
            add_iov(flags, ITEM_data(it), it->nbytes);
          } else if (add_chunked_item_iovs(flags, it, it->nbytes) != 0) {
            item_remove(it);
            break;
          }
        } else {
          MEMCACHED_COMMAND_GET(flags->sfd, ITEM_key(it), it->nkey, it->nbytes,
                                ITEM_get_cas(it));
          if (add_iov(flags, "VALUE ", 6) != 0 ||
              add_iov(flags, ITEM_key(it), it->nkey) != 0) {
            item_remove(it);
            break;
          }
          if ((it->it_flags & ITEM_CHUNKED) == 0) {
            if (add_iov(flags, ITEM_suffix(it), it->nsuffix + it->nbytes) !=
                0) {
              item_remove(it);
              break;
            }
          } else if (add_iov(flags, ITEM_suffix(it), it->nsuffix) != 0 ||
                     add_chunked_item_iovs(flags, it, it->nbytes) != 0) {
            item_remove(it);
            break;
          }
        }
        if (settings.verbose > 1) {
          int ii;
          fprintf(stderr, ">%d sending key ", flags->sfd);
          for (ii = 0; ii < it->nkey; ++ii) {
            fprintf(stderr, "%c", context[ii]);
          }
          fprintf(stderr, "\n");
        } /* item_get() has incremented it->refcount for us */
        pthread_mutex_lock(&flags->thread->quantum_type.mutex);
        flags->thread->quantum_type.pixel_value[ITEM_clsid(it)].x1++;
        flags->thread->quantum_type.get_cmds++;
        pthread_mutex_unlock(&flags->thread->quantum_type.mutex);
        *(flags->ilist + list) = it;
        list++;
      } else {
        pthread_mutex_lock(&flags->thread->quantum_type.mutex);
        flags->thread->quantum_type.stats++;
        flags->thread->quantum_type.get_cmds++;
        pthread_mutex_unlock(&flags->thread->quantum_type.mutex);
        MEMCACHED_COMMAND_GET(flags->sfd, context, nkey, -1, 0);
      }
      value++;
    } /*
       * If the command string hasn't been fully processed, get the next set
       * of tokens.
       */
    if (value->value != NULL) {
      ntokens = tokenize_command(value->value, p_image, MAX_TOKENS);
      value = p_image;
    }
  } while (value->value != NULL);
  flags->icurr = flags->ilist;
  flags->ileft = list;
  if (return_cas || !settings.temp) {
    flags->suffixcurr = flags->suffixlist;
    flags->suffixleft = list;
  }
  if (settings.verbose > 1)
    fprintf(stderr, ">%d END\n", flags->sfd); /*
If the loop was terminated because of out-of-memory, it is not
reliable to add END\r\n to the buffer, because it might not end
in \r\n. So we send SERVER_ERROR instead.
*/
  if (value->value != NULL || add_iov(flags, "END\r\n", 5) != 0 ||
      (IS_UDP(flags->transport) && build_udp_headers(flags) != 0)) {
    out_of_memory(flags, "SERVER_ERROR out of memory writing get response");
  } else {
    conn_set_state(flags, conn_mwrite);
    flags->msgcurr = 0;
  }
}