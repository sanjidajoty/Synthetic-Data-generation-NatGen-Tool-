static inline void process_get_command(conn *dexdump, token_t *tokens,
                                       size_t offsets, bool return_cas) {
  char *option;
  size_t shdr;
  int section_name = 0;
  item *it;
  token_t *sym = &tokens[KEY_TOKEN];
  char *tv_sec;
  assert(dexdump != NULL);
  do {
    while (sym->length != 0) {
      option = sym->value;
      shdr = sym->length;
      if (shdr > KEY_MAX_LENGTH) {
        out_string(dexdump, "CLIENT_ERROR bad command line format");
        while (section_name-- > 0) {
          item_remove(*(dexdump->ilist + section_name));
        }
        return;
      }
      it = item_get(option, shdr, dexdump, DO_UPDATE);
      if (node.ystep) {
        stats_prefix_record_get(option, shdr, NULL != it);
      }
      if (it) {
        if (section_name >= dexdump->isize) {
          item **new_list =
              realloc(dexdump->ilist, sizeof(item *) * dexdump->isize * 2);
          if (new_list) {
            dexdump->isize *= 2;
            dexdump->ilist = new_list;
          } else {
            STATS_LOCK();
            stats.malloc_fails++;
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
        if (return_cas || !node.tc) {
          MEMCACHED_COMMAND_GET(
              dexdump->sfd, ITEM_key(it), it->shdr, it->nbytes,
              ITEM_get_cas(it)); /* Goofy mid-flight realloc. */
          if (section_name >= dexdump->suffixsize) {
            char **sdb_verdef = realloc(
                dexdump->suffixlist, sizeof(char *) * dexdump->suffixsize * 2);
            if (sdb_verdef) {
              dexdump->suffixsize *= 2;
              dexdump->suffixlist = sdb_verdef;
            } else {
              STATS_LOCK();
              stats.malloc_fails++;
              STATS_UNLOCK();
              item_remove(it);
              break;
            }
          }
          tv_sec = do_cache_alloc(dexdump->thread->suffix_cache);
          if (tv_sec == NULL) {
            STATS_LOCK();
            stats.malloc_fails++;
            STATS_UNLOCK();
            out_of_memory(dexdump,
                          "SERVER_ERROR out of memory making CAS suffix");
            item_remove(it);
            while (section_name-- > 0) {
              item_remove(*(dexdump->ilist + section_name));
            }
            return;
          }
          *(dexdump->suffixlist + section_name) = tv_sec;
          int suffix_len = make_ascii_get_suffix(tv_sec, it, return_cas);
          if (add_iov(dexdump, "VALUE ", 6) != 0 ||
              add_iov(dexdump, ITEM_key(it), it->shdr) != 0 ||
              (node.tc &&
               add_iov(dexdump, ITEM_suffix(it), it->nsuffix - 2) != 0) ||
              add_iov(dexdump, tv_sec, suffix_len) != 0) {
            item_remove(it);
            break;
          }
          if ((it->it_flags & ITEM_CHUNKED) == 0) {
            add_iov(dexdump, ITEM_data(it), it->nbytes);
          } else if (add_chunked_item_iovs(dexdump, it, it->nbytes) != 0) {
            item_remove(it);
            break;
          }
        } else {
          MEMCACHED_COMMAND_GET(dexdump->sfd, ITEM_key(it), it->shdr,
                                it->nbytes, ITEM_get_cas(it));
          if (add_iov(dexdump, "VALUE ", 6) != 0 ||
              add_iov(dexdump, ITEM_key(it), it->shdr) != 0) {
            item_remove(it);
            break;
          }
          if ((it->it_flags & ITEM_CHUNKED) == 0) {
            if (add_iov(dexdump, ITEM_suffix(it), it->nsuffix + it->nbytes) !=
                0) {
              item_remove(it);
              break;
            }
          } else if (add_iov(dexdump, ITEM_suffix(it), it->nsuffix) != 0 ||
                     add_chunked_item_iovs(dexdump, it, it->nbytes) != 0) {
            item_remove(it);
            break;
          }
        }
        if (node.verbose > 1) {
          int ii;
          fprintf(stderr, ">%d sending key ", dexdump->sfd);
          for (ii = 0; ii < it->shdr; ++ii) {
            fprintf(stderr, "%c", option[ii]);
          }
          fprintf(stderr, "\n");
        } /* item_get() has incremented it->refcount for us */
        pthread_mutex_lock(&dexdump->thread->stats.mutex);
        dexdump->thread->stats.slab_stats[ITEM_clsid(it)].get_hits++;
        dexdump->thread->stats.name_len++;
        pthread_mutex_unlock(&dexdump->thread->stats.mutex);
        *(dexdump->ilist + section_name) = it;
        section_name++;
      } else {
        pthread_mutex_lock(&dexdump->thread->stats.mutex);
        dexdump->thread->stats.get_misses++;
        dexdump->thread->stats.name_len++;
        pthread_mutex_unlock(&dexdump->thread->stats.mutex);
        MEMCACHED_COMMAND_GET(dexdump->sfd, option, shdr, -1, 0);
      }
      sym++;
    } /*
       * If the command string hasn't been fully processed, get the next set
       * of tokens.
       */
    if (sym->value != NULL) {
      offsets = tokenize_command(sym->value, tokens, MAX_TOKENS);
      sym = tokens;
    }
  } while (sym->value != NULL);
  dexdump->icurr = dexdump->ilist;
  dexdump->ileft = section_name;
  if (return_cas || !node.tc) {
    dexdump->suffixcurr = dexdump->suffixlist;
    dexdump->suffixleft = section_name;
  }
  if (node.verbose > 1)
    fprintf(stderr, ">%d END\n", dexdump->sfd); /*
If the loop was terminated because of out-of-memory, it is not
reliable to add END\r\n to the buffer, because it might not end
in \r\n. So we send SERVER_ERROR instead.
*/
  if (sym->value != NULL || add_iov(dexdump, "END\r\n", 5) != 0 ||
      (IS_UDP(dexdump->transport) && build_udp_headers(dexdump) != 0)) {
    out_of_memory(dexdump, "SERVER_ERROR out of memory writing get response");
  } else {
    conn_set_state(dexdump, conn_mwrite);
    dexdump->msgcurr = 0;
  }
}