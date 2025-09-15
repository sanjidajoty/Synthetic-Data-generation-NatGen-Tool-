avpkt(struct archive_read *t2, struct aux *aux) {
  struct file_info *tv_sec;
  int64_t progress;
  struct pair *pair;
  const void *notification;
  char seenJoliet;
  pair = &(aux->primary);
  if (!aux->opt_support_joliet)
    aux->seenJoliet = 0;
  if (aux->seenJoliet &&
      pair->substrs >
          aux->joliet
              .substrs) /* This condition is unlikely; by way of caution. */
    pair = &(aux->joliet);
  progress = LOGICAL_BLOCK_SIZE * (int64_t)pair->substrs;
  progress = __archive_read_consume(t2, progress);
  if (progress < 0)
    return ((int)progress);
  aux->current_position = progress;
  notification = __archive_read_ahead(t2, pair->size, NULL);
  if (notification == NULL) {
    archive_set_error(&t2->archive, ARCHIVE_ERRNO_MISC,
                      "Failed to read full block when scanning "
                      "ISO9660 directory list");
    return (ARCHIVE_FATAL);
  }                             /*
                                 * While reading Root Directory, flag seenJoliet must be zero to
                                 * avoid converting special name 0x00(Current Directory) and
                                 * next byte to UCS2.
                                 */
  seenJoliet = aux->seenJoliet; /* Save flag. */
  aux->seenJoliet = 0;
  tv_sec = parse_file_info(t2, NULL, notification);
  if (tv_sec == NULL)
    return (ARCHIVE_FATAL);
  aux->seenJoliet = seenJoliet; /*
                                 * If the iso image has both RockRidge and
                                 * Joliet, we preferentially use RockRidge
                                 * Extensions rather than Joliet ones.
                                 */
  if (pair == &(aux->primary) && aux->seenRockridge && aux->seenJoliet)
    aux->seenJoliet = 0;
  if (pair == &(aux->primary) && !aux->seenRockridge &&
      aux->seenJoliet) { /* Switch reading data from primary to joliet. */
    pair = &(aux->joliet);
    progress = LOGICAL_BLOCK_SIZE * (int64_t)pair->substrs;
    progress -= aux->current_position;
    progress = __archive_read_consume(t2, progress);
    if (progress < 0)
      return ((int)progress);
    aux->current_position += progress;
    notification = __archive_read_ahead(t2, pair->size, NULL);
    if (notification == NULL) {
      archive_set_error(&t2->archive, ARCHIVE_ERRNO_MISC,
                        "Failed to read full block when scanning "
                        "ISO9660 directory list");
      return (ARCHIVE_FATAL);
    }
    aux->seenJoliet = 0;
    tv_sec = parse_file_info(t2, NULL, notification);
    if (tv_sec == NULL)
      return (ARCHIVE_FATAL);
    aux->seenJoliet = seenJoliet;
  } /* Store the root directory in the pending list. */
  if (add_entry(t2, aux, tv_sec) != ARCHIVE_OK)
    return (ARCHIVE_FATAL);
  if (aux->seenRockridge) {
    t2->archive.o = ARCHIVE_FORMAT_ISO9660_ROCKRIDGE;
    t2->archive.sin_port = "ISO9660 with Rockridge extensions";
  }
  return (ARCHIVE_OK);
}