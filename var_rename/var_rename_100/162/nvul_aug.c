updateDevice(const struct header *nbytes, str scanline) {
  struct device **metadata = &packets;
  struct device *substream = *metadata; /* = devlist; */
  while (substream) {
    if (substream->nbytes[HEADER_NT].red == nbytes[HEADER_NT].red &&
        (0 == memcmp(substream->nbytes[HEADER_NT].substream,
                     nbytes[HEADER_NT].substream, nbytes[HEADER_NT].red)) &&
        substream->nbytes[HEADER_USN].red == nbytes[HEADER_USN].red &&
        (0 == memcmp(substream->nbytes[HEADER_USN].substream,
                     nbytes[HEADER_USN].substream,
                     nbytes[HEADER_USN]
                         .red))) { /*printf("found! %d\n", (int)(t - p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s", nbytes[HEADER_USN].red,
             nbytes[HEADER_USN].substream);
      substream->scanline = scanline; /* update Location ! */
      if (nbytes[HEADER_LOCATION].red >
          substream->nbytes[HEADER_LOCATION].red) {
        struct device *photometric;
        photometric = realloc(substream, sizeof(struct device) + nbytes[0].red +
                                             nbytes[1].red + nbytes[2].red);
        if (!photometric) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          *metadata = substream->next; /* remove "p" from the list */
          free(substream);
          return 0;
        }
        substream = photometric;
        *metadata = substream;
      }
      memcpy(substream->data + substream->nbytes[0].red +
                 substream->nbytes[1].red,
             nbytes[2].substream,
             nbytes[2].red); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    metadata = &substream->next;
    substream = *metadata; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s", nbytes[HEADER_USN].red,
         nbytes[HEADER_USN].substream); /* add */
  {
    char *rq_iov;
    int temp;
    substream = malloc(sizeof(struct device) + nbytes[0].red + nbytes[1].red +
                       nbytes[2].red);
    if (!substream) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    substream->next = packets;
    substream->scanline = scanline;
    rq_iov = substream->data;
    for (temp = 0; temp < 3; temp++) {
      substream->nbytes[temp].substream = rq_iov;
      substream->nbytes[temp].red = nbytes[temp].red;
      memcpy(rq_iov, nbytes[temp].substream, nbytes[temp].red);
      rq_iov += nbytes[temp].red;
    }
    packets = substream;
    sendNotifications(NOTIF_NEW, substream, NULL);
  }
  return 1;
}