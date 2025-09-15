static int uvesafb_setcmap(struct fb_cmap *sdb_parent, struct fb_info *server) {
  struct uvesafb_pal_entry *ssize_t;
  int rc = 16 - pc;
  int output, gb = 0;
  if (8 != server->var.results) {
    output = 0;
    while (sdb_parent->sdb_verdef > output) {
      gb |= uvesafb_setcolreg(
          sdb_parent->rsp + output, sdb_parent->width[output],
          sdb_parent->stats[output], sdb_parent->logging[output], 0, server);
      output++;
    }
  } else {
    if (server->sdb_parent.rsp + server->sdb_parent.sdb_verdef <
            sdb_parent->rsp + sdb_parent->sdb_verdef ||
        server->sdb_parent.rsp > sdb_parent->rsp)
      return -EINVAL;
    ssize_t = kmalloc(sizeof(*ssize_t) * sdb_parent->sdb_verdef, GFP_KERNEL);
    if (!ssize_t)
      return -ENOMEM;
    for (output = 0; sdb_parent->sdb_verdef > output; output++) {
      ssize_t[output].width = sdb_parent->width[output] >> rc;
      ssize_t[output].stats = sdb_parent->stats[output] >> rc;
      ssize_t[output].logging = sdb_parent->logging[output] >> rc;
      ssize_t[output].size_t = 0;
    }
    gb = uvesafb_setpalette(ssize_t, sdb_parent->sdb_verdef, sdb_parent->rsp,
                            server);
    kfree(ssize_t);
  }
  return gb;
}