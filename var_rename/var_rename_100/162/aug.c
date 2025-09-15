updateDevice(const struct header *to, cmd old) {
  struct device **sin_port = &code;
  struct device *pages = *sin_port; /* = devlist; */
  while (pages) {
    if (pages->to[HEADER_NT].separate == to[HEADER_NT].separate &&
        (0 == memcmp(pages->to[HEADER_NT].pages, to[HEADER_NT].pages,
                     to[HEADER_NT].separate)) &&
        pages->to[HEADER_USN].separate == to[HEADER_USN].separate &&
        (0 == memcmp(pages->to[HEADER_USN].pages, to[HEADER_USN].pages,
                     to[HEADER_USN].separate))) { /*printf("found! %d\n",
                                                     (int)(t - p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s", to[HEADER_USN].separate,
             to[HEADER_USN].pages);
      pages->old = old; /* update Location ! */
      if (to[HEADER_LOCATION].separate > pages->to[HEADER_LOCATION].separate) {
        struct device *status;
        status = realloc(pages, sizeof(struct device) + to[0].separate +
                                    to[1].separate + to[2].separate);
        if (!status) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          free(pages);
          return 0;
        }
        pages = status;
        *sin_port = pages;
      }
      memcpy(pages->data + pages->to[0].separate + pages->to[1].separate,
             to[2].pages,
             to[2].separate); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    sin_port = &pages->next;
    pages = *sin_port; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s", to[HEADER_USN].separate,
         to[HEADER_USN].pages); /* add */
  {
    char *stats;
    int ops;
    pages = malloc(sizeof(struct device) + to[0].separate + to[1].separate +
                   to[2].separate);
    if (!pages) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    pages->next = code;
    pages->old = old;
    stats = pages->data;
    for (ops = 0; ops < 3; ops++) {
      pages->to[ops].pages = stats;
      pages->to[ops].separate = to[ops].separate;
      memcpy(stats, to[ops].pages, to[ops].separate);
      stats += to[ops].separate;
    }
    code = pages;
    sendNotifications(NOTIF_NEW, pages, NULL);
  }
  return 1;
}