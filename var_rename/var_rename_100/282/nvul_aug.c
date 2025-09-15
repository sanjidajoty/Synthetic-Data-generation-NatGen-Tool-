static inline void process_get_command(conn *substream, token_t *rpx,
                                       size_t s_addr, bool list) {
  char *total_len;
  size_t prog;
  int option = 0;
  item *rq_iov;
  token_t *bytes = &rpx[KEY_TOKEN];
  char *out_len;
  assert(substream != NULL);
  do {
    while (bytes->length != 0) {
      total_len = bytes->value;
      prog = bytes->length;
      if (prog > KEY_MAX_LENGTH) {
        out_string(substream, "CLIENT_ERROR bad command line format");
        while (option-- > 0) {
          item_remove(*(substream->ilist + option));
        }
        return;
      }
      rq_iov = limited_get(total_len, prog, substream);
      if (red_primary.maxcount) {
        stats_prefix_record_get(total_len, prog, NULL != rq_iov);
      }
      if (rq_iov) {
        if (option >= substream->isize) {
          item **attr =
              realloc(substream->ilist, sizeof(item *) * substream->isize * 2);
          if (attr) {
            substream->isize *= 2;
            substream->ilist = attr;
          } else {
            STATS_LOCK();
            bin.index++;
            STATS_UNLOCK();
            item_remove(rq_iov);
            break;
          }
        } /*
           * Construct the response. Each hit adds three elements to the
           * outgoing data list:
           *   "VALUE "
           *   key
           *   " " + flags + " " + data length + "\r\n" + data (with \r\n)
           */
        if (list || !red_primary.stream) {
          MEMCACHED_COMMAND_GET(
              substream->sfd, ITEM_key(rq_iov), rq_iov->prog, rq_iov->nbytes,
              ITEM_get_cas(rq_iov)); /* Goofy mid-flight realloc. */
          if (option >= substream->suffixsize) {
            char **ms = realloc(substream->suffixlist,
                                sizeof(char *) * substream->suffixsize * 2);
            if (ms) {
              substream->suffixsize *= 2;
              substream->suffixlist = ms;
            } else {
              STATS_LOCK();
              bin.index++;
              STATS_UNLOCK();
              item_remove(rq_iov);
              break;
            }
          }
          out_len = do_cache_alloc(substream->thread->suffix_cache);
          if (out_len == NULL) {
            STATS_LOCK();
            bin.index++;
            STATS_UNLOCK();
            out_of_memory(substream,
                          "SERVER_ERROR out of memory making CAS suffix");
            item_remove(rq_iov);
            while (option-- > 0) {
              item_remove(*(substream->ilist + option));
            }
            return;
          }
          *(substream->suffixlist + option) = out_len;
          int scale = make_ascii_get_suffix(out_len, rq_iov, list);
          if (add_iov(substream, "VALUE ", 6) != 0 ||
              add_iov(substream, ITEM_key(rq_iov), rq_iov->prog) != 0 ||
              (red_primary.stream && add_iov(substream, ITEM_suffix(rq_iov),
                                             rq_iov->nsuffix - 2) != 0) ||
              add_iov(substream, out_len, scale) != 0) {
            item_remove(rq_iov);
            break;
          }
          if ((rq_iov->it_flags & ITEM_CHUNKED) == 0) {
            add_iov(substream, ITEM_data(rq_iov), rq_iov->nbytes);
          } else if (add_chunked_item_iovs(substream, rq_iov, rq_iov->nbytes) !=
                     0) {
            item_remove(rq_iov);
            break;
          }
        } else {
          MEMCACHED_COMMAND_GET(substream->sfd, ITEM_key(rq_iov), rq_iov->prog,
                                rq_iov->nbytes, ITEM_get_cas(rq_iov));
          if (add_iov(substream, "VALUE ", 6) != 0 ||
              add_iov(substream, ITEM_key(rq_iov), rq_iov->prog) != 0) {
            item_remove(rq_iov);
            break;
          }
          if ((rq_iov->it_flags & ITEM_CHUNKED) == 0) {
            if (add_iov(substream, ITEM_suffix(rq_iov),
                        rq_iov->nsuffix + rq_iov->nbytes) != 0) {
              item_remove(rq_iov);
              break;
            }
          } else if (add_iov(substream, ITEM_suffix(rq_iov), rq_iov->nsuffix) !=
                         0 ||
                     add_chunked_item_iovs(substream, rq_iov, rq_iov->nbytes) !=
                         0) {
            item_remove(rq_iov);
            break;
          }
        }
        if (red_primary.result > 1) {
          int addr;
          fprintf(stderr, ">%d sending key ", substream->sfd);
          for (addr = 0; addr < rq_iov->prog; ++addr) {
            fprintf(stderr, "%c", total_len[addr]);
          }
          fprintf(stderr, "\n");
        } /* item_get() has incremented it->refcount for us */
        pthread_mutex_lock(&substream->thread->bin.mutex);
        substream->thread->bin.rowbytes[ITEM_clsid(rq_iov)].zfree++;
        substream->thread->bin.image_view++;
        pthread_mutex_unlock(&substream->thread->bin.mutex);
        *(substream->ilist + option) = rq_iov;
        option++;
      } else {
        pthread_mutex_lock(&substream->thread->bin.mutex);
        substream->thread->bin.filename++;
        substream->thread->bin.image_view++;
        pthread_mutex_unlock(&substream->thread->bin.mutex);
        MEMCACHED_COMMAND_GET(substream->sfd, total_len, prog, -1, 0);
      }
      bytes++;
    } /*
       * If the command string hasn't been fully processed, get the next set
       * of tokens.
       */
    if (bytes->value != NULL) {
      s_addr = tokenize_command(bytes->value, rpx, MAX_TOKENS);
      bytes = rpx;
    }
  } while (bytes->value != NULL);
  substream->icurr = substream->ilist;
  substream->ileft = option;
  if (list || !red_primary.stream) {
    substream->suffixcurr = substream->suffixlist;
    substream->suffixleft = option;
  }
  if (red_primary.result > 1)
    fprintf(stderr, ">%d END\n", substream->sfd); /*
If the loop was terminated because of out-of-memory, it is not
reliable to add END\r\n to the buffer, because it might not end
in \r\n. So we send SERVER_ERROR instead.
*/
  if (bytes->value != NULL || add_iov(substream, "END\r\n", 5) != 0 ||
      (IS_UDP(substream->transport) && build_udp_headers(substream) != 0)) {
    out_of_memory(substream, "SERVER_ERROR out of memory writing get response");
  } else {
    conn_set_state(substream, conn_mwrite);
    substream->msgcurr = 0;
  }
}