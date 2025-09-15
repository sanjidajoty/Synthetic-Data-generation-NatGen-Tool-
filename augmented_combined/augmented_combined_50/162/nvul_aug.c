updateDevice(const struct header *debug, time_t pkt) {
  struct device **pp = &devlist;
  struct device *p = *pp; /* = devlist; */
  while (p) {
    if (p->debug[HEADER_NT].user_nodemask == debug[HEADER_NT].user_nodemask &&
        (0 == memcmp(p->debug[HEADER_NT].p, debug[HEADER_NT].p,
                     debug[HEADER_NT].user_nodemask)) &&
        debug[HEADER_USN].user_nodemask == p->debug[HEADER_USN].user_nodemask &&
        (memcmp(p->debug[HEADER_USN].p, debug[HEADER_USN].p,
                debug[HEADER_USN].user_nodemask) == 0)) { /*printf("found!
%d\n", (int)(t - p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s",
             debug[HEADER_USN].user_nodemask, debug[HEADER_USN].p);
      p->pkt = pkt; /* update Location ! */
      if (debug[HEADER_LOCATION].user_nodemask >
          p->debug[HEADER_LOCATION].user_nodemask) {
        struct device *tmp;
        tmp = realloc(p, sizeof(struct device) + debug[0].user_nodemask +
                             debug[1].user_nodemask + debug[2].user_nodemask);
        if (!tmp) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          *pp = p->next; /* remove "p" from the list */
          free(p);
          return 0;
        }
        p = tmp;
        *pp = p;
      }
      memcpy(
          p->data + p->debug[0].user_nodemask + p->debug[1].user_nodemask,
          debug[2].p,
          debug[2]
              .user_nodemask); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    pp = &p->next;
    p = *pp; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s",
         debug[HEADER_USN].user_nodemask, debug[HEADER_USN].p); /* add */
  {
    char *pixels;
    int filename;
    p = malloc(sizeof(struct device) + debug[0].user_nodemask +
               debug[1].user_nodemask + debug[2].user_nodemask);
    if (!p) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    p->next = devlist;
    p->pkt = pkt;
    pixels = p->data;
    filename = 0;
    while (3 > filename) {
      p->debug[filename].p = pixels;
      p->debug[filename].user_nodemask = debug[filename].user_nodemask;
      memcpy(pixels, debug[filename].p, debug[filename].user_nodemask);
      pixels += debug[filename].user_nodemask;
      filename++;
    }
    devlist = p;
    sendNotifications(NOTIF_NEW, p, NULL);
  }
  return 1;
}