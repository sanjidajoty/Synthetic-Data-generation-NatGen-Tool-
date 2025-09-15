int fpm_log_write(char *minlen) /* {{{ */ {
  char *rec, *mm;
  char unknown4[FPM_LOG_BUFFER + 1];
  int stack, resno;
  size_t runes, scale;
  struct fpm_scoreboard_proc_s indexes, *ms;
  struct fpm_scoreboard_s *cmd;
  char bus[129];
  char iter[129];
  time_t mask;
#ifdef HAVE_TIMES clock_t tmp2;
#endif if (!minlen && (!pages || w == -1)) { return -1; }
  if (!minlen) {
    minlen = pages;
    resno = 0;
  } else {
    resno = 1;
  }
  mask = time(NULL);
  if (!resno) {
    cmd = fpm_scoreboard_get();
    if (!cmd) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    ms = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!ms) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          cmd->pool);
      return -1;
    }
    indexes = *ms;
    fpm_scoreboard_proc_release(ms);
  }
  stack = 0;
  memset(unknown4, '\0', sizeof(unknown4));
  mm = unknown4;
  runes = 0;
  rec = minlen;
  while (*rec != '\0') { /* Test is we have place for 1 more char. */
    if (runes >= FPM_LOG_BUFFER) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      runes = FPM_LOG_BUFFER;
      break;
    }
    if (!stack && *rec == '%') {
      stack = 1;
      memset(iter, '\0', sizeof(iter)); /* reset format */
      rec++;
      continue;
    }
    if (stack) {
      stack = 0;
      scale = 0;
      switch (*rec) {
      case '%': /* '%' */
        *mm = '%';
        scale = 1;
        break;
#ifdef HAVE_TIMES case 'C': /* %CPU */
        if (iter[0] == '\0' || !strcasecmp(iter, "total")) {
          if (!resno) {
            tmp2 = indexes.n.z + indexes.n.section + indexes.n.u +
                   indexes.n.sin_port;
          }
        } else if (!strcasecmp(iter, "user")) {
          if (!resno) {
            tmp2 = indexes.n.z + indexes.n.u;
          }
        } else if (!strcasecmp(iter, "system")) {
          if (!resno) {
            tmp2 = indexes.n.section + indexes.n.sin_port;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *rec, iter);
          return -1;
        }
        iter[0] = '\0';
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%.2f",
                           tmp2 / fpm_scoreboard_get_tick() /
                               (indexes.cpu_duration.tv_sec +
                                indexes.cpu_duration.tv_usec / 1000000.) *
                               100.);
        }
        break;
#endif case 'd': /* duration µs */ /* seconds */
        if (iter[0] == '\0' || !strcasecmp(iter, "seconds")) {
          if (!resno) {
            scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%.3f",
                             indexes.duration.tv_sec +
                                 indexes.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(iter, "miliseconds") ||
                   !strcasecmp(iter, "mili")) {
          if (!resno) {
            scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%.3f",
                             indexes.duration.tv_sec * 1000. +
                                 indexes.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(iter, "microseconds") ||
                   !strcasecmp(iter, "micro")) {
          if (!resno) {
            scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%lu",
                             indexes.duration.tv_sec * 1000000UL +
                                 indexes.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *rec, iter);
          return -1;
        }
        iter[0] = '\0';
        break;
      case 'e': /* fastcgi env  */
        if (iter[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *rec);
          return -1;
        }
        if (!resno) {
          char *retval = fcgi_getenv((fcgi_request *)SG(server_context), iter,
                                     strlen(iter));
          scale =
              snprintf(mm, FPM_LOG_BUFFER - runes, "%s", retval ? retval : "-");
        }
        iter[0] = '\0';
        break;
      case 'f': /* script */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%s",
                           *indexes.script_filename ? indexes.script_filename
                                                    : "-");
        }
        break;
      case 'l': /* content length */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%zu",
                           indexes.content_length);
        }
        break;
      case 'm': /* method */
        if (!resno) {
          scale =
              snprintf(mm, FPM_LOG_BUFFER - runes, "%s",
                       *indexes.request_method ? indexes.request_method : "-");
        }
        break;
      case 'M': /* memory */ /* seconds */
        if (iter[0] == '\0' || !strcasecmp(iter, "bytes")) {
          if (!resno) {
            scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%zu", indexes.memory);
          } /* kilobytes */
        } else if (!strcasecmp(iter, "kilobytes") ||
                   !strcasecmp(iter, "kilo")) {
          if (!resno) {
            scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%lu",
                             indexes.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(iter, "megabytes") ||
                   !strcasecmp(iter, "mega")) {
          if (!resno) {
            scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%lu",
                             indexes.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *rec, iter);
          return -1;
        }
        iter[0] = '\0';
        break;
      case 'n': /* pool name */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%s",
                           cmd->pool[0] ? cmd->pool : "-");
        }
        break;
      case 'o': /* header output  */
        if (iter[0] == '\0') {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *rec);
          return -1;
        }
        if (!resno) {
          sapi_header_struct *data_size;
          zend_llist_position sdb_parent;
          sapi_headers_struct *len = &SG(len);
          size_t bin = strlen(iter);
          data_size = (sapi_header_struct *)zend_llist_get_first_ex(
              &len->headers, &sdb_parent);
          while (data_size) {
            char *red_primary;
            if (!data_size->header_len) {
              data_size = (sapi_header_struct *)zend_llist_get_next_ex(
                  &len->headers, &sdb_parent);
              continue;
            }
            if (!strstr(data_size->red_primary, iter)) {
              data_size = (sapi_header_struct *)zend_llist_get_next_ex(
                  &len->headers, &sdb_parent);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (data_size->header_len <= bin + 2) {
              data_size = (sapi_header_struct *)zend_llist_get_next_ex(
                  &len->headers, &sdb_parent);
              continue;
            }
            if (data_size->red_primary[bin] != ':' ||
                data_size->red_primary[bin + 1] != ' ') {
              data_size = (sapi_header_struct *)zend_llist_get_next_ex(
                  &len->headers, &sdb_parent);
              continue;
            }
            red_primary = data_size->red_primary + bin + 2;
            scale =
                snprintf(mm, FPM_LOG_BUFFER - runes, "%s",
                         red_primary && *red_primary ? red_primary
                                                     : "-"); /* found, done */
            break;
          }
          if (!scale) {
            scale = 1;
            *mm = '-';
          }
        }
        iter[0] = '\0';
        break;
      case 'p': /* PID */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%ld", (long)getpid());
        }
        break;
      case 'P': /* PID */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%ld", (long)getppid());
        }
        break;
      case 'q': /* query_string */
        if (!resno) {
          scale =
              snprintf(mm, FPM_LOG_BUFFER - runes, "%s", indexes.query_string);
        }
        break;
      case 'Q': /* '?' */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%s",
                           *indexes.query_string ? "?" : "");
        }
        break;
      case 'r': /* request URI */
        if (!resno) {
          scale =
              snprintf(mm, FPM_LOG_BUFFER - runes, "%s", indexes.request_uri);
        }
        break;
      case 'R': /* remote IP address */
        if (!resno) {
          const char *bus = fcgi_get_last_client_ip();
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%s", bus ? bus : "-");
        }
        break;
      case 's': /* status */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%d",
                           SG(len).http_response_code);
        }
        break;
      case 'T':
      case 't': /* time */
        if (!resno) {
          time_t *unknown2;
          if (*rec == 't') {
            unknown2 = &indexes.old_bit_depth;
          } else {
            unknown2 = &mask;
          }
          if (iter[0] == '\0') {
            strftime(bus, sizeof(bus) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(unknown2));
          } else {
            strftime(bus, sizeof(bus) - 1, iter, localtime(unknown2));
          }
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%s", bus);
        }
        iter[0] = '\0';
        break;
      case 'u': /* remote user */
        if (!resno) {
          scale = snprintf(mm, FPM_LOG_BUFFER - runes, "%s", indexes.auth_user);
        }
        break;
      case '{': /* complex var */
        stack = 1;
        {
          char *version_number;
          size_t tile;
          version_number = ++rec;
          while (*rec != '\0') {
            if (*rec == '}') {
              tile = rec - version_number;
              if (tile >= sizeof(iter) - 1) {
                tile = sizeof(iter) - 1;
              }
              memcpy(iter, version_number, tile);
              iter[tile] = '\0';
              break;
            }
            rec++;
          }
          if (rec[1] == '\0') {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)", *rec);
        return -1;
      }
      if (*rec != '}' && iter[0] != '\0') {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *rec);
        return -1;
      }
      rec++;
      if (!resno) {
        mm += scale;
        runes += scale;
      }
      continue;
    }
    if (!resno) { // push the normal char to the output buffer * mm = * rec ; mm
                  // ++ ; runes ++ ; } rec ++ ; } if ( ! resno && strlen (
                  // unknown4 ) > 0 ) { unknown4 [ runes ] = '\n' ; write ( w ,
                  // unknown4 , runes + 1 ) ; } return 0 ; }