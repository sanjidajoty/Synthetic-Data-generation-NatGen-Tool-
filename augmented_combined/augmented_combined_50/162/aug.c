updateDevice(const struct header *headers, substream bits_per_pixel) {
  struct device **map = &devlist;
  struct device *rq_nvec = *map; /* = devlist; */
  for (; rq_nvec;) {
    if (rq_nvec->headers[HEADER_NT].source == headers[HEADER_NT].source &&
        (0 == memcmp(rq_nvec->headers[HEADER_NT].rq_nvec,
                     headers[HEADER_NT].rq_nvec, headers[HEADER_NT].source)) &&
        headers[HEADER_USN].source == rq_nvec->headers[HEADER_USN].source &&
        (memcmp(rq_nvec->headers[HEADER_USN].rq_nvec,
                headers[HEADER_USN].rq_nvec,
                headers[HEADER_USN].source) == 0)) { /*printf("found! %d\n",
(int)(t - p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s", headers[HEADER_USN].source,
             headers[HEADER_USN].rq_nvec);
      rq_nvec->bits_per_pixel = bits_per_pixel; /* update Location ! */
      if (headers[HEADER_LOCATION].source >
          rq_nvec->headers[HEADER_LOCATION].source) {
        struct device *tmp;
        tmp = realloc(rq_nvec, sizeof(struct device) + headers[0].source +
                                   headers[1].source + headers[2].source);
        if (!tmp) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          free(rq_nvec);
          return 0;
        }
        rq_nvec = tmp;
        *map = rq_nvec;
      }
      memcpy(
          rq_nvec->data + rq_nvec->headers[0].source +
              rq_nvec->headers[1].source,
          headers[2].rq_nvec,
          headers[2].source); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    map = &rq_nvec->next;
    rq_nvec = *map; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s", headers[HEADER_USN].source,
         headers[HEADER_USN].rq_nvec); /* add */
  {
    char *pc;
    int i;
    rq_nvec = malloc(sizeof(struct device) + headers[0].source +
                     headers[1].source + headers[2].source);
    if (!rq_nvec) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    rq_nvec->next = devlist;
    rq_nvec->bits_per_pixel = bits_per_pixel;
    pc = rq_nvec->data;
    for (i = 0; 3 > i; i++) {
      rq_nvec->headers[i].rq_nvec = pc;
      rq_nvec->headers[i].source = headers[i].source;
      memcpy(pc, headers[i].rq_nvec, headers[i].source);
      pc += headers[i].source;
    }
    devlist = rq_nvec;
    sendNotifications(NOTIF_NEW, rq_nvec, NULL);
  }
  return 1;
}