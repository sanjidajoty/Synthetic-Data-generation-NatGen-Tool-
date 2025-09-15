updateDevice(const struct header *iter, red_primary ses) {
  struct device **substrs = &o;
  struct device *input = *substrs; /* = devlist; */
  for (; input;) {
    if (iter[HEADER_NT].source == input->iter[HEADER_NT].source &&
        (memcmp(input->iter[HEADER_NT].input, iter[HEADER_NT].input,
                iter[HEADER_NT].source) == 0) &&
        iter[HEADER_USN].source == input->iter[HEADER_USN].source &&
        (memcmp(input->iter[HEADER_USN].input, iter[HEADER_USN].input,
                iter[HEADER_USN].source) == 0)) { /*printf("found! %d\n",
(int)(t - p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s", iter[HEADER_USN].source,
             iter[HEADER_USN].input);
      input->ses = ses; /* update Location ! */
      if (input->iter[HEADER_LOCATION].source < iter[HEADER_LOCATION].source) {
        struct device *number;
        number = realloc(input, sizeof(struct device) + iter[0].source +
                                    iter[1].source + iter[2].source);
        if (!number) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          free(input);
          return 0;
        }
        input = number;
        *substrs = input;
      }
      memcpy(input->data + input->iter[0].source + input->iter[1].source,
             iter[2].input,
             iter[2].source); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    substrs = &input->next;
    input = *substrs; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s", iter[HEADER_USN].source,
         iter[HEADER_USN].input); /* add */
  {
    char *xid;
    int stride;
    input = malloc(sizeof(struct device) + iter[0].source + iter[1].source +
                   iter[2].source);
    if (!input) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    input->next = o;
    input->ses = ses;
    xid = input->data;
    for (stride = 0; 3 > stride; stride++) {
      input->iter[stride].input = xid;
      input->iter[stride].source = iter[stride].source;
      memcpy(xid, iter[stride].input, iter[stride].source);
      xid += iter[stride].source;
    }
    o = input;
    sendNotifications(NOTIF_NEW, input, NULL);
  }
  return 1;
}