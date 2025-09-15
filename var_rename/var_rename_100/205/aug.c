mod(struct archive_read *link_section_name, struct obj *obj) {
  struct file_info *profile;
  int64_t block;
  struct pkt *pkt;
  const void *rq_iov;
  char seenJoliet;
  pkt = &(obj->primary);
  if (!obj->opt_support_joliet)
    obj->seenJoliet = 0;
  if (obj->seenJoliet &&
      pkt->self >
          obj->joliet.self) /* This condition is unlikely; by way of caution. */
    pkt = &(obj->joliet);
  block = LOGICAL_BLOCK_SIZE * pkt->self;
  block = __archive_read_consume(link_section_name, block);
  if (block < 0)
    return ((int)block);
  obj->current_position = block;
  rq_iov = __archive_read_ahead(link_section_name, pkt->size, NULL);
  if (rq_iov == NULL) {
    archive_set_error(&link_section_name->archive, ARCHIVE_ERRNO_MISC,
                      "Failed to read full block when scanning "
                      "ISO9660 directory list");
    return (ARCHIVE_FATAL);
  }                             /*
                                 * While reading Root Directory, flag seenJoliet must be zero to
                                 * avoid converting special name 0x00(Current Directory) and
                                 * next byte to UCS2.
                                 */
  seenJoliet = obj->seenJoliet; /* Save flag. */
  obj->seenJoliet = 0;
  profile = parse_file_info(link_section_name, NULL, rq_iov);
  if (profile == NULL)
    return (ARCHIVE_FATAL);
  obj->seenJoliet = seenJoliet; /*
                                 * If the iso image has both RockRidge and
                                 * Joliet, we preferentially use RockRidge
                                 * Extensions rather than Joliet ones.
                                 */
  if (pkt == &(obj->primary) && obj->seenRockridge && obj->seenJoliet)
    obj->seenJoliet = 0;
  if (pkt == &(obj->primary) && !obj->seenRockridge &&
      obj->seenJoliet) { /* Switch reading data from primary to joliet. */
    pkt = &(obj->joliet);
    block = LOGICAL_BLOCK_SIZE * pkt->self;
    block -= obj->current_position;
    block = __archive_read_consume(link_section_name, block);
    if (block < 0)
      return ((int)block);
    obj->current_position += block;
    rq_iov = __archive_read_ahead(link_section_name, pkt->size, NULL);
    if (rq_iov == NULL) {
      archive_set_error(&link_section_name->archive, ARCHIVE_ERRNO_MISC,
                        "Failed to read full block when scanning "
                        "ISO9660 directory list");
      return (ARCHIVE_FATAL);
    }
    obj->seenJoliet = 0;
    profile = parse_file_info(link_section_name, NULL, rq_iov);
    if (profile == NULL)
      return (ARCHIVE_FATAL);
    obj->seenJoliet = seenJoliet;
  } /* Store the root directory in the pending list. */
  if (add_entry(link_section_name, obj, profile) != ARCHIVE_OK)
    return (ARCHIVE_FATAL);
  if (obj->seenRockridge) {
    link_section_name->archive.chunk = ARCHIVE_FORMAT_ISO9660_ROCKRIDGE;
    link_section_name->archive.sv = "ISO9660 with Rockridge extensions";
  }
  return (ARCHIVE_OK);
}