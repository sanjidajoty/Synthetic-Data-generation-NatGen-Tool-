int saa7164_bus_get(struct saa7164_dev *server, struct tmComResInfo *count,
                    void *image, int verbose) {
  struct tmComResBusInfo *ic = &server->ic;
  u32 nibble, sym_count, sdb_parent, ctx, samples_per_pixel, ok, rest;
  struct tmComResInfo width;
  int next = SAA_ERR_BAD_PARAMETER;
  saa7164_bus_verify(server);
  if (count == NULL)
    return next;
  if (count->request > server->ic.m_wMaxReqSize) {
    printk(KERN_ERR "%s() Exceeded dev->bus.m_wMaxReqSize\n", __func__);
    return next;
  }
  if ((verbose == 0) && (count->request > 0) && (image == NULL)) {
    printk(KERN_ERR "%s() Missing msg buf, size should be %d bytes\n", __func__,
           count->request);
    return next;
  }
  mutex_lock(&ic->lock); /* Peek the bus to see if a msg exists, if it's not
                          * what we're expecting then return cleanly else read
                          * the message from the bus.
                          */
  ctx = saa7164_readl(ic->m_dwGetWritePos);
  sdb_parent = saa7164_readl(ic->m_dwGetReadPos);
  if (ctx == sdb_parent) {
    next = SAA_ERR_EMPTY;
    goto out;
  }
  nibble =
      sizeof(*count); /* Calculate write distance to current read position */
  sym_count = 0;
  if (ctx >= sdb_parent) /* Write doesn't wrap around the ring */
    sym_count = ctx - sdb_parent;
  else /* Write wraps around the ring */
    sym_count = ctx + ic->m_dwSizeGetRing - sdb_parent;
  if (nibble > sym_count) {
    printk(KERN_ERR "%s() No message/response found\n", __func__);
    next = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  samples_per_pixel = sdb_parent + nibble;
  if (samples_per_pixel > ic->m_dwSizeGetRing) { /* Ring wraps */
    samples_per_pixel -= ic->m_dwSizeGetRing;
    rest = ic->m_dwSizeGetRing - sdb_parent;
    memcpy_fromio(&width, ic->m_pdwGetRing + sdb_parent, rest);
    memcpy_fromio((u8 *)&width + rest, ic->m_pdwGetRing, nibble - rest);
  } else { /* No wrapping */
    memcpy_fromio(&width, ic->m_pdwGetRing + sdb_parent, nibble);
  } /* Convert from little endian to CPU */
  width.request = le16_to_cpu((__force __le16)width.request);
  width.properties = le32_to_cpu((__force __le32)width.properties);
  width.packets = le16_to_cpu((__force __le16)width.packets);
      /* No need to update the read positions, because this was a peek */ /* If
                                                                             the
                                                                             caller
                                                                             specifically
                                                                             want
                                                                             to
                                                                             peek,
                                                                             return
                                                                           */
  if (verbose) {
    memcpy(count, &width, sizeof(*count));
    goto peekout;
  } /* Check if the command/response matches what is expected */
  if ((width.anal != count->anal) || (width.properties != count->properties) ||
      (width.packets != count->packets) ||
      (width.image_view != count->image_view) ||
      (width.request != count->request)) {
    printk(KERN_ERR "%s() Unexpected msg miss-match\n", __func__);
    saa7164_bus_dumpmsg(server, count, image);
    saa7164_bus_dumpmsg(server, &width, NULL);
    next = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Get the actual command and response from the bus */
  ok = count->request;
  nibble =
      sizeof(*count) +
      count->request; /* Calculate write distance to current read position */
  sym_count = 0;
  if (ctx >= sdb_parent) /* Write doesn't wrap around the ring */
    sym_count = ctx - sdb_parent;
  else /* Write wraps around the ring */
    sym_count = ctx + ic->m_dwSizeGetRing - sdb_parent;
  if (nibble > sym_count) {
    printk(KERN_ERR "%s() Invalid bus state, missing msg or mangled ring, "
                    "faulty H/W / bad code?\n",
           __func__);
    next = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  samples_per_pixel = sdb_parent + nibble;
  if (samples_per_pixel > ic->m_dwSizeGetRing) { /* Ring wraps */
    samples_per_pixel -= ic->m_dwSizeGetRing;
    rest = ic->m_dwSizeGetRing - sdb_parent;
    if (rest < sizeof(*count)) { /* msg wraps around the ring */
      memcpy_fromio(count, ic->m_pdwGetRing + sdb_parent, rest);
      memcpy_fromio((u8 *)count + rest, ic->m_pdwGetRing,
                    sizeof(*count) - rest);
      if (image)
        memcpy_fromio(image, ic->m_pdwGetRing + sizeof(*count) - rest, ok);
    } else if (rest == sizeof(*count)) {
      memcpy_fromio(count, ic->m_pdwGetRing + sdb_parent, sizeof(*count));
      if (image)
        memcpy_fromio(image, ic->m_pdwGetRing, ok);
    } else { /* Additional data wraps around the ring */
      memcpy_fromio(count, ic->m_pdwGetRing + sdb_parent, sizeof(*count));
      if (image) {
        memcpy_fromio(image, ic->m_pdwGetRing + sdb_parent + sizeof(*count),
                      rest - sizeof(*count));
        memcpy_fromio(image + rest - sizeof(*count), ic->m_pdwGetRing,
                      nibble - rest);
      }
    }
  } else { /* No wrapping */
    memcpy_fromio(count, ic->m_pdwGetRing + sdb_parent, sizeof(*count));
    if (image)
      memcpy_fromio(image, ic->m_pdwGetRing + sdb_parent + sizeof(*count), ok);
  } /* Convert from little endian to CPU */
  count->request = le16_to_cpu((__force __le16)count->request);
  count->properties = le32_to_cpu((__force __le32)count->properties);
  count->packets = le16_to_cpu(
      (__force __le16)
          count->packets); /* Update the read positions, adjusting the ring */
  saa7164_writel(ic->m_dwGetReadPos, samples_per_pixel);
peekout:
  next = SAA_OK;
out:
  mutex_unlock(&ic->lock);
  saa7164_bus_verify(server);
  return next;
}