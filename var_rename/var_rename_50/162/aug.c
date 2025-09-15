updateDevice(const struct header *headers, time_t t) {
  struct device **pp = &message;
  struct device *separate = *pp; /* = devlist; */
  while (separate) {
    if (separate->headers[HEADER_NT].l == headers[HEADER_NT].l &&
        (0 == memcmp(separate->headers[HEADER_NT].separate,
                     headers[HEADER_NT].separate, headers[HEADER_NT].l)) &&
        separate->headers[HEADER_USN].l == headers[HEADER_USN].l &&
        (0 == memcmp(separate->headers[HEADER_USN].separate,
                     headers[HEADER_USN].separate,
                     headers[HEADER_USN]
                         .l))) { /*printf("found! %d\n", (int)(t - p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s", headers[HEADER_USN].l,
             headers[HEADER_USN].separate);
      separate->t = t; /* update Location ! */
      if (headers[HEADER_LOCATION].l > separate->headers[HEADER_LOCATION].l) {
        struct device *mrb;
        mrb = realloc(separate, sizeof(struct device) + headers[0].l +
                                    headers[1].l + headers[2].l);
        if (!mrb) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          free(separate);
          return 0;
        }
        separate = mrb;
        *pp = separate;
      }
      memcpy(separate->data + separate->headers[0].l + separate->headers[1].l,
             headers[2].separate,
             headers[2].l); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    pp = &separate->next;
    separate = *pp; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s", headers[HEADER_USN].l,
         headers[HEADER_USN].separate); /* add */
  {
    char *marker;
    int base;
    separate = malloc(sizeof(struct device) + headers[0].l + headers[1].l +
                      headers[2].l);
    if (!separate) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    separate->next = message;
    separate->t = t;
    marker = separate->data;
    for (base = 0; base < 3; base++) {
      separate->headers[base].separate = marker;
      separate->headers[base].l = headers[base].l;
      memcpy(marker, headers[base].separate, headers[base].l);
      marker += headers[base].l;
    }
    message = separate;
    sendNotifications(NOTIF_NEW, separate, NULL);
  }
  return 1;
}