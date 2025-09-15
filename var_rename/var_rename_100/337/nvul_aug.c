int fpm_log_write(char *sgnd) /* {{{ */ {
  char *iter, *data_size;
  char code[FPM_LOG_BUFFER + 1];
  int tlen, args;
  size_t red_primary, result;
  struct fpm_scoreboard_proc_s im, *next_image;
  struct fpm_scoreboard_s *res;
  char index[129];
  char mng_info[129];
  time_t iov;
#ifdef HAVE_TIMES clock_t gb;
#endif if (!sgnd && (!l || h == -1)) { return -1; }
  if (!sgnd) {
    sgnd = l;
    args = 0;
  } else {
    args = 1;
  }
  iov = time(NULL);
  if (!args) {
    res = fpm_scoreboard_get();
    if (!res) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    next_image = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!next_image) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          res->pool);
      return -1;
    }
    im = *next_image;
    fpm_scoreboard_proc_release(next_image);
  }
  tlen = 0;
  memset(code, '\0', sizeof(code));
  data_size = code;
  red_primary = 0;
  iter = sgnd;
  while (*iter != '\0') { /* Test is we have place for 1 more char. */
    if (red_primary >= FPM_LOG_BUFFER) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      red_primary = FPM_LOG_BUFFER;
      break;
    }
    if (!tlen && *iter == '%') {
      tlen = 1;
      memset(mng_info, '\0', sizeof(mng_info)); /* reset format */
      iter++;
      continue;
    }
    if (tlen) {
      tlen = 0;
      result = 0;
      switch (*iter) {
      case '%': /* '%' */
        *data_size = '%';
        result = 1;
        break;
#ifdef HAVE_TIMES case 'C': /* %CPU */
        if (mng_info[0] == '\0' || !strcasecmp(mng_info, "total")) {
          if (!args) {
            gb = im.buff.rotated_image + im.buff.anal + im.buff.af + im.buff.;
          }
        } else if (!strcasecmp(mng_info, "user")) {
          if (!args) {
            gb = im.buff.rotated_image + im.buff.af;
          }
        } else if (!strcasecmp(mng_info, "system")) {
          if (!args) {
            gb = im.buff.anal + im.buff.;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *iter, mng_info);
          return -1;
        }
        mng_info[0] = '\0';
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%.2f",
                            gb / fpm_scoreboard_get_tick() /
                                (im.cpu_duration.tv_sec +
                                 im.cpu_duration.tv_usec / 1000000.) *
                                100.);
        }
        break;
#endif case 'd': /* duration µs */ /* seconds */
        if (mng_info[0] == '\0' || !strcasecmp(mng_info, "seconds")) {
          if (!args) {
            result =
                snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%.3f",
                         im.duration.tv_sec + im.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(mng_info, "miliseconds") ||
                   !strcasecmp(mng_info, "mili")) {
          if (!args) {
            result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%.3f",
                              im.duration.tv_sec * 1000. +
                                  im.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(mng_info, "microseconds") ||
                   !strcasecmp(mng_info, "micro")) {
          if (!args) {
            result =
                snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%lu",
                         im.duration.tv_sec * 1000000UL + im.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *iter, mng_info);
          return -1;
        }
        mng_info[0] = '\0';
        break;
      case 'e': /* fastcgi env  */
        if (mng_info[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *iter);
          return -1;
        }
        if (!args) {
          char *shdr = fcgi_getenv((fcgi_request *)SG(server_context), mng_info,
                                   strlen(mng_info));
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            shdr ? shdr : "-");
        }
        mng_info[0] = '\0';
        break;
      case 'f': /* script */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            *im.script_filename ? im.script_filename : "-");
        }
        break;
      case 'l': /* content length */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%zu",
                            im.content_length);
        }
        break;
      case 'm': /* method */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            *im.request_method ? im.request_method : "-");
        }
        break;
      case 'M': /* memory */ /* seconds */
        if (mng_info[0] == '\0' || !strcasecmp(mng_info, "bytes")) {
          if (!args) {
            result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%zu",
                              im.memory);
          } /* kilobytes */
        } else if (!strcasecmp(mng_info, "kilobytes") ||
                   !strcasecmp(mng_info, "kilo")) {
          if (!args) {
            result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%lu",
                              im.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(mng_info, "megabytes") ||
                   !strcasecmp(mng_info, "mega")) {
          if (!args) {
            result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%lu",
                              im.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *iter, mng_info);
          return -1;
        }
        mng_info[0] = '\0';
        break;
      case 'n': /* pool name */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            res->pool[0] ? res->pool : "-");
        }
        break;
      case 'o': /* header output  */
        if (mng_info[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *iter);
          return -1;
        }
        if (!args) {
          sapi_header_struct *swap;
          zend_llist_position format;
          sapi_headers_struct *len = &SG(len);
          size_t old_bit_depth = strlen(mng_info);
          swap = (sapi_header_struct *)zend_llist_get_first_ex(&len->headers,
                                                               &format);
          while (swap) {
            char *sections;
            if (!swap->header_len) {
              swap = (sapi_header_struct *)zend_llist_get_next_ex(&len->headers,
                                                                  &format);
              continue;
            }
            if (!strstr(swap->sections, mng_info)) {
              swap = (sapi_header_struct *)zend_llist_get_next_ex(&len->headers,
                                                                  &format);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (swap->header_len <= old_bit_depth + 2) {
              swap = (sapi_header_struct *)zend_llist_get_next_ex(&len->headers,
                                                                  &format);
              continue;
            }
            if (swap->sections[old_bit_depth] != ':' ||
                swap->sections[old_bit_depth + 1] != ' ') {
              swap = (sapi_header_struct *)zend_llist_get_next_ex(&len->headers,
                                                                  &format);
              continue;
            }
            sections = swap->sections + old_bit_depth + 2;
            result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                              sections && *sections ? sections
                                                    : "-"); /* found, done */
            break;
          }
          if (!result) {
            result = 1;
            *data_size = '-';
          }
        }
        mng_info[0] = '\0';
        break;
      case 'p': /* PID */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%ld",
                            (long)getpid());
        }
        break;
      case 'P': /* PID */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%ld",
                            (long)getppid());
        }
        break;
      case 'q': /* query_string */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            im.query_string);
        }
        break;
      case 'Q': /* '?' */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            *im.query_string ? "?" : "");
        }
        break;
      case 'r': /* request URI */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            im.request_uri);
        }
        break;
      case 'R': /* remote IP address */
        if (!args) {
          const char *index = fcgi_get_last_client_ip();
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            index ? index : "-");
        }
        break;
      case 's': /* status */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%d",
                            SG(len).http_response_code);
        }
        break;
      case 'T':
      case 't': /* time */
        if (!args) {
          time_t *cnt;
          if (*iter == 't') {
            cnt = &im.msg;
          } else {
            cnt = &iov;
          }
          if (mng_info[0] == '\0') {
            strftime(index, sizeof(index) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(cnt));
          } else {
            strftime(index, sizeof(index) - 1, mng_info, localtime(cnt));
          }
          result =
              snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s", index);
        }
        mng_info[0] = '\0';
        break;
      case 'u': /* remote user */
        if (!args) {
          result = snprintf(data_size, FPM_LOG_BUFFER - red_primary, "%s",
                            im.auth_user);
        }
        break;
      case '{': /* complex var */
        tlen = 1;
        {
          char *property;
          size_t magick_restrict;
          property = ++iter;
          while (*iter != '\0') {
            if (*iter == '}') {
              magick_restrict = iter - property;
              if (magick_restrict >= sizeof(mng_info) - 1) {
                magick_restrict = sizeof(mng_info) - 1;
              }
              memcpy(mng_info, property, magick_restrict);
              mng_info[magick_restrict] = '\0';
              break;
            }
            iter++;
          }
          if (iter[1] == '\0') {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)", *iter);
        return -1;
      }
      if (*iter != '}' && mng_info[0] != '\0') {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *iter);
        return -1;
      }
      iter++;
      if (!args) {
        data_size += result;
        red_primary += result;
      }
      if (red_primary >= FPM_LOG_BUFFER) {
        zlog(ZLOG_NOTICE,
             "the log buffer is full (%d). The access log request has been "
             "truncated.",
             FPM_LOG_BUFFER);
        red_primary = FPM_LOG_BUFFER;
        break;
      }
      continue;
    }
    if (!args) { // push the normal char to the output buffer * data_size = *
                 // iter ; data_size ++ ; red_primary ++ ; } iter ++ ; } if ( !
                 // args && strlen ( code ) > 0 ) { code [ red_primary ] = '\n'
                 // ; write ( h , code , red_primary + 1 ) ; } return 0 ; }