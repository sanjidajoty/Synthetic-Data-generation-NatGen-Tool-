updateDevice(const struct header *ts, target ssl) {
  struct device **sg = &aux;
  struct device *rc = *sg; /* = devlist; */
  while (rc) {
    if (ts[HEADER_NT].number == rc->ts[HEADER_NT].number &&
        (memcmp(rc->ts[HEADER_NT].rc, ts[HEADER_NT].rc, ts[HEADER_NT].number) ==
         0) &&
        ts[HEADER_USN].number == rc->ts[HEADER_USN].number &&
        (memcmp(rc->ts[HEADER_USN].rc, ts[HEADER_USN].rc,
                ts[HEADER_USN].number) == 0)) { /*printf("found! %d\n", (int)(t
- p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s", ts[HEADER_USN].number,
             ts[HEADER_USN].rc);
      rc->ssl = ssl; /* update Location ! */
      if (rc->ts[HEADER_LOCATION].number < ts[HEADER_LOCATION].number) {
        struct device *indexes;
        indexes = realloc(rc, sizeof(struct device) + ts[0].number +
                                  ts[1].number + ts[2].number);
        if (!indexes) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          *sg = rc->next; /* remove "p" from the list */
          free(rc);
          return 0;
        }
        rc = indexes;
        *sg = rc;
      }
      memcpy(rc->data + rc->ts[0].number + rc->ts[1].number, ts[2].rc,
             ts[2].number); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    sg = &rc->next;
    rc = *sg; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s", ts[HEADER_USN].number,
         ts[HEADER_USN].rc); /* add */
  {
    char *rsp;
    int property;
    rc = malloc(sizeof(struct device) + ts[0].number + ts[1].number +
                ts[2].number);
    if (!rc) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    rc->next = aux;
    rc->ssl = ssl;
    rsp = rc->data;
    property = 0;
    while (3 > property) {
      rc->ts[property].rc = rsp;
      rc->ts[property].number = ts[property].number;
      memcpy(rsp, ts[property].rc, ts[property].number);
      rsp += ts[property].number;
      property++;
    }
    aux = rc;
    sendNotifications(NOTIF_NEW, rc, NULL);
  }
  return 1;
}