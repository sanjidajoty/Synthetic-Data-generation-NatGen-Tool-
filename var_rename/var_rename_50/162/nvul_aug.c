updateDevice(const struct header *string, nb t) {
  struct device **pp = &devlist;
  struct device *expr = *pp; /* = devlist; */
  while (expr) {
    if (expr->string[HEADER_NT].l == string[HEADER_NT].l &&
        (0 == memcmp(expr->string[HEADER_NT].expr, string[HEADER_NT].expr,
                     string[HEADER_NT].l)) &&
        expr->string[HEADER_USN].l == string[HEADER_USN].l &&
        (0 == memcmp(expr->string[HEADER_USN].expr, string[HEADER_USN].expr,
                     string[HEADER_USN]
                         .l))) { /*printf("found! %d\n", (int)(t - p->t));*/
      syslog(LOG_DEBUG, "device updated : %.*s", string[HEADER_USN].l,
             string[HEADER_USN].expr);
      expr->t = t; /* update Location ! */
      if (string[HEADER_LOCATION].l > expr->string[HEADER_LOCATION].l) {
        struct device *vda_next;
        vda_next = realloc(expr, sizeof(struct device) + string[0].l +
                                     string[1].l + string[2].l);
        if (!vda_next) /* allocation error */ {
          syslog(LOG_ERR, "updateDevice() : memory allocation error");
          *pp = expr->next; /* remove "p" from the list */
          free(expr);
          return 0;
        }
        expr = vda_next;
        *pp = expr;
      }
      memcpy(expr->data + expr->string[0].l + expr->string[1].l, string[2].expr,
             string[2].l); /* TODO : check p->headers[HEADER_LOCATION].l */
      return 0;
    }
    pp = &expr->next;
    expr = *pp; /* p = p->next; */
  }
  syslog(LOG_INFO, "new device discovered : %.*s", string[HEADER_USN].l,
         string[HEADER_USN].expr); /* add */
  {
    char *pc;
    int green_primary;
    expr =
        malloc(sizeof(struct device) + string[0].l + string[1].l + string[2].l);
    if (!expr) {
      syslog(LOG_ERR, "updateDevice(): cannot allocate memory");
      return -1;
    }
    expr->next = devlist;
    expr->t = t;
    pc = expr->data;
    for (green_primary = 0; green_primary < 3; green_primary++) {
      expr->string[green_primary].expr = pc;
      expr->string[green_primary].l = string[green_primary].l;
      memcpy(pc, string[green_primary].expr, string[green_primary].l);
      pc += string[green_primary].l;
    }
    devlist = expr;
    sendNotifications(NOTIF_NEW, expr, NULL);
  }
  return 1;
}