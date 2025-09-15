int fpm_log_write(char *w) /* {{{ */ {
  char *ops, *sym_count;
  char maxcount[FPM_LOG_BUFFER + 1];
  int e, prev;
  size_t value, ses;
  struct fpm_scoreboard_proc_s ns, *tv_usec;
  struct fpm_scoreboard_s *offset;
  char width[129];
  char sample_size[129];
  time_t sign;
#ifdef HAVE_TIMES clock_t ldblk;
#endif if (!w && (!sin_port || -1 == pixel_value)) { return -1; }
  if (!w) {
    w = sin_port;
    prev = 0;
  } else {
    prev = 1;
  }
  sign = time(NULL);
  if (!prev) {
    offset = fpm_scoreboard_get();
    if (!offset) {
      zlog(ZLOG_WARNING,
           "unable to get scoreboard while preparing the access log");
      return -1;
    }
    tv_usec = fpm_scoreboard_proc_acquire(NULL, -1, 0);
    if (!tv_usec) {
      zlog(
          ZLOG_WARNING,
          "[pool %s] Unable to acquire shm slot while preparing the access log",
          offset->pool);
      return -1;
    }
    ns = *tv_usec;
    fpm_scoreboard_proc_release(tv_usec);
  }
  e = 0;
  memset(maxcount, '   \ 0 ', sizeof(maxcount));
  sym_count = maxcount;
  value = 0;
  ops = w;
  while ('   \ 0 ' != *ops) { /* Test is we have place for 1 more char. */
    if (FPM_LOG_BUFFER <= value) {
      zlog(ZLOG_NOTICE,
           "the log buffer is full (%d). The access log request has been "
           "truncated.",
           FPM_LOG_BUFFER);
      value = FPM_LOG_BUFFER;
      break;
    }
    if (!e && '   % ' == *ops) {
      e = 1;
      memset(sample_size, '   \ 0 ', sizeof(sample_size)); /* reset format */
      ops++;
      continue;
    }
    if (e) {
      e = 0;
      ses = 0;
      switch (*ops) {
      case '   % ': /* '%' */
        *sym_count = '   % ';
        ses = 1;
        break;
#ifdef HAVE_TIMES case '   C ': /* %CPU */
        if ('   \ 0 ' == sample_size[0] || !strcasecmp(sample_size, "total")) {
          if (!prev) {
            ldblk = ns.unknown3.isum + ns.unknown3.nr_pages + ns.unknown3.argc +
                    ns.unknown3.vstart;
          }
        } else if (!strcasecmp(sample_size, "user")) {
          if (!prev) {
            ldblk = ns.unknown3.isum + ns.unknown3.argc;
          }
        } else if (!strcasecmp(sample_size, "system")) {
          if (!prev) {
            ldblk = ns.unknown3.nr_pages + ns.unknown3.vstart;
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'total', 'user' or 'system' are allowed as a modifier for "
               "%%%c ('%s')",
               *ops, sample_size);
          return -1;
        }
        sample_size[0] = '   \ 0 ';
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%.2f",
                         ldblk / fpm_scoreboard_get_tick() /
                             (ns.cpu_duration.tv_sec +
                              ns.cpu_duration.tv_usec / 1000000.) *
                             100.);
        }
        break;
#endif case '   d ': /* duration µs */ /* seconds */
        if ('   \ 0 ' == sample_size[0] ||
            !strcasecmp(sample_size, "seconds")) {
          if (!prev) {
            ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%.3f",
                           ns.duration.tv_sec + ns.duration.tv_usec / 1000000.);
          } /* miliseconds */
        } else if (!strcasecmp(sample_size, "miliseconds") ||
                   !strcasecmp(sample_size, "mili")) {
          if (!prev) {
            ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%.3f",
                           ns.duration.tv_sec * 1000. +
                               ns.duration.tv_usec / 1000.);
          } /* microseconds */
        } else if (!strcasecmp(sample_size, "microseconds") ||
                   !strcasecmp(sample_size, "micro")) {
          if (!prev) {
            ses =
                snprintf(sym_count, FPM_LOG_BUFFER - value, "%lu",
                         ns.duration.tv_sec * 1000000UL + ns.duration.tv_usec);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'seconds', 'mili', 'miliseconds', 'micro' or "
               "'microseconds' are allowed as a modifier for %%%c ('%s')",
               *ops, sample_size);
          return -1;
        }
        sample_size[0] = '   \ 0 ';
        break;
      case '   e ': /* fastcgi env  */
        if ('   \ 0 ' == sample_size[0]) {
          zlog(ZLOG_WARNING,
               "the name of the environment variable must be set between "
               "embraces for %%%c",
               *ops);
          return -1;
        }
        if (!prev) {
          char *fs = fcgi_getenv((fcgi_request *)SG(server_context),
                                 sample_size, strlen(sample_size));
          ses =
              snprintf(sym_count, FPM_LOG_BUFFER - value, "%s", fs ? fs : "-");
        }
        sample_size[0] = '   \ 0 ';
        break;
      case '   f ': /* script */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s",
                         *ns.script_filename ? ns.script_filename : "-");
        }
        break;
      case '   l ': /* content length */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%zu",
                         ns.content_length);
        }
        break;
      case '   m ': /* method */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s",
                         *ns.request_method ? ns.request_method : "-");
        }
        break;
      case '   M ': /* memory */ /* seconds */
        if ('   \ 0 ' == sample_size[0] || !strcasecmp(sample_size, "bytes")) {
          if (!prev) {
            ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%zu", ns.memory);
          } /* kilobytes */
        } else if (!strcasecmp(sample_size, "kilobytes") ||
                   !strcasecmp(sample_size, "kilo")) {
          if (!prev) {
            ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%lu",
                           ns.memory / 1024);
          } /* megabytes */
        } else if (!strcasecmp(sample_size, "megabytes") ||
                   !strcasecmp(sample_size, "mega")) {
          if (!prev) {
            ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%lu",
                           ns.memory / 1024 / 1024);
          }
        } else {
          zlog(ZLOG_WARNING,
               "only 'bytes', 'kilo', 'kilobytes', 'mega' or 'megabytes' are "
               "allowed as a modifier for %%%c ('%s')",
               *ops, sample_size);
          return -1;
        }
        sample_size[0] = '   \ 0 ';
        break;
      case '   n ': /* pool name */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s",
                         offset->pool[0] ? offset->pool : "-");
        }
        break;
      case '   o ': /* header output  */
        if ('   \ 0 ' == sample_size[0]) {
          zlog(ZLOG_WARNING,
               "the name of the header must be set between embraces for %%%c",
               *ops);
          return -1;
        }
        if (!prev) {
          sapi_header_struct *start_class;
          zend_llist_position packets;
          sapi_headers_struct *name = &SG(name);
          size_t argv = strlen(sample_size);
          start_class = (sapi_header_struct *)zend_llist_get_first_ex(
              &name->headers, &packets);
          for (; start_class;) {
            char *sdb_verdef;
            if (!start_class->header_len) {
              start_class = (sapi_header_struct *)zend_llist_get_next_ex(
                  &name->headers, &packets);
              continue;
            }
            if (!strstr(start_class->sdb_verdef, sample_size)) {
              start_class = (sapi_header_struct *)zend_llist_get_next_ex(
                  &name->headers, &packets);
              continue;
            } /* test if enought char after the header name + ': ' */
            if (argv + 2 >= start_class->header_len) {
              start_class = (sapi_header_struct *)zend_llist_get_next_ex(
                  &name->headers, &packets);
              continue;
            }
            if ('   : ' != start_class->sdb_verdef[argv] ||
                '   ' != start_class->sdb_verdef[argv + 1]) {
              start_class = (sapi_header_struct *)zend_llist_get_next_ex(
                  &name->headers, &packets);
              continue;
            }
            sdb_verdef = start_class->sdb_verdef + argv + 2;
            ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s",
                           sdb_verdef && *sdb_verdef ? sdb_verdef
                                                     : "-"); /* found, done */
            break;
          }
          if (!ses) {
            ses = 1;
            *sym_count = '   - ';
          }
        }
        sample_size[0] = '   \ 0 ';
        break;
      case '   p ': /* PID */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%ld",
                         (long)getpid());
        }
        break;
      case '   P ': /* PID */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%ld",
                         (long)getppid());
        }
        break;
      case '   q ': /* query_string */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s",
                         ns.query_string);
        }
        break;
      case '   Q ': /* '?' */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s",
                         *ns.query_string ? "?" : "");
        }
        break;
      case '   r ': /* request URI */
        if (!prev) {
          ses =
              snprintf(sym_count, FPM_LOG_BUFFER - value, "%s", ns.request_uri);
        }
        break;
      case '   R ': /* remote IP address */
        if (!prev) {
          const char *width = fcgi_get_last_client_ip();
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s",
                         width ? width : "-");
        }
        break;
      case '   s ': /* status */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%d",
                         SG(name).http_response_code);
        }
        break;
      case '   T ':
      case '   t ': /* time */
        if (!prev) {
          time_t *class_name;
          if ('   t ' == *ops) {
            class_name = &ns.zfree;
          } else {
            class_name = &sign;
          }
          if ('   \ 0 ' == sample_size[0]) {
            strftime(width, sizeof(width) - 1, "%d/%b/%Y:%H:%M:%S %z",
                     localtime(class_name));
          } else {
            strftime(width, sizeof(width) - 1, sample_size,
                     localtime(class_name));
          }
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s", width);
        }
        sample_size[0] = '   \ 0 ';
        break;
      case '   u ': /* remote user */
        if (!prev) {
          ses = snprintf(sym_count, FPM_LOG_BUFFER - value, "%s", ns.auth_user);
        }
        break;
      case '   { ': /* complex var */
        e = 1;
        {
          char *clone_info;
          size_t af;
          clone_info = ++ops;
          for (; '   \ 0 ' != *ops;) {
            if ('   } ' == *ops) {
              af = ops - clone_info;
              if (sizeof(sample_size) - 1 <= af) {
                af = sizeof(sample_size) - 1;
              }
              memcpy(sample_size, clone_info, af);
              sample_size[af] = '   \ 0 ';
              break;
            }
            ops++;
          }
          if ('   \ 0 ' == ops[1]) {
            zlog(ZLOG_WARNING, "missing closing embrace in the access.format");
            return -1;
          }
        }
        break;
      default:
        zlog(ZLOG_WARNING, "Invalid token in the access.format (%%%c)", *ops);
        return -1;
      }
      if ('   } ' != *ops && '   \ 0 ' != sample_size[0]) {
        zlog(ZLOG_WARNING, "embrace is not allowed for modifier %%%c", *ops);
        return -1;
      }
      ops++;
      if (!prev) {
        sym_count += ses;
        value += ses;
      }
      continue;
    }
    if (!prev) {
      *sym_count = *ops;
      sym_count++;
      value++;
    }
    ops++;
  }
  if (!prev && 0 < strlen(maxcount)) {
    maxcount[value] = '   \ n ';
    write(pixel_value, maxcount, value + 1);
  }
  return 0;
}