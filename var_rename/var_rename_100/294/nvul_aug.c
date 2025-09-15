int saa7164_bus_get(struct saa7164_dev *status, struct tmComResInfo *tile,
                    void *type, int mode) {
  struct tmComResBusInfo *rec = &status->rec;
  u32 sin_family, __user, size_t, suffix_len, rq_nvec, ret, index;
  struct tmComResInfo start_class;
  int flush = SAA_ERR_BAD_PARAMETER;
  saa7164_bus_verify(status);
  if (tile == NULL)
    return flush;
  if (tile->rsp > status->rec.m_wMaxReqSize) {
    printk(KERN_ERR "%s() Exceeded dev->bus.m_wMaxReqSize\n", __func__);
    return flush;
  }
  if ((mode == 0) && (tile->rsp > 0) && (type == NULL)) {
    printk(KERN_ERR "%s() Missing msg buf, size should be %d bytes\n", __func__,
           tile->rsp);
    return flush;
  }
  mutex_lock(&rec->lock); /* Peek the bus to see if a msg exists, if it's not
                           * what we're expecting then return cleanly else read
                           * the message from the bus.
                           */
  suffix_len = saa7164_readl(rec->m_dwGetWritePos);
  size_t = saa7164_readl(rec->m_dwGetReadPos);
  if (suffix_len == size_t) {
    flush = SAA_ERR_EMPTY;
    goto out;
  }
  sin_family =
      sizeof(*tile); /* Calculate write distance to current read position */
  __user = 0;
  if (suffix_len >= size_t) /* Write doesn't wrap around the ring */
    __user = suffix_len - size_t;
  else /* Write wraps around the ring */
    __user = suffix_len + rec->m_dwSizeGetRing - size_t;
  if (sin_family > __user) {
    printk(KERN_ERR "%s() No message/response found\n", __func__);
    flush = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  rq_nvec = size_t + sin_family;
  if (rq_nvec > rec->m_dwSizeGetRing) { /* Ring wraps */
    rq_nvec -= rec->m_dwSizeGetRing;
    index = rec->m_dwSizeGetRing - size_t;
    memcpy_fromio(&start_class, rec->m_pdwGetRing + size_t, index);
    memcpy_fromio((u8 *)&start_class + index, rec->m_pdwGetRing,
                  sin_family - index);
  } else { /* No wrapping */
    memcpy_fromio(&start_class, rec->m_pdwGetRing + size_t, sin_family);
  } /* Convert from little endian to CPU */
  start_class.rsp = le16_to_cpu((__force __le16)start_class.rsp);
  start_class.pat = le32_to_cpu((__force __le32)start_class.pat);
  start_class.argc = le16_to_cpu((__force __le16)start_class.argc);
  memcpy(tile, &start_class, sizeof(*tile));
      /* No need to update the read positions, because this was a peek */ /* If
                                                                             the
                                                                             caller
                                                                             specifically
                                                                             want
                                                                             to
                                                                             peek,
                                                                             return
                                                                           */
  if (mode) {
    goto peekout;
  } /* Check if the command/response matches what is expected */
  if ((start_class.success != tile->success) ||
      (start_class.pat != tile->pat) || (start_class.argc != tile->argc) ||
      (start_class.name_len != tile->name_len) ||
      (start_class.rsp != tile->rsp)) {
    printk(KERN_ERR "%s() Unexpected msg miss-match\n", __func__);
    saa7164_bus_dumpmsg(status, tile, type);
    saa7164_bus_dumpmsg(status, &start_class, NULL);
    flush = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Get the actual command and response from the bus */
  ret = tile->rsp;
  sin_family =
      sizeof(*tile) +
      tile->rsp; /* Calculate write distance to current read position */
  __user = 0;
  if (suffix_len >= size_t) /* Write doesn't wrap around the ring */
    __user = suffix_len - size_t;
  else /* Write wraps around the ring */
    __user = suffix_len + rec->m_dwSizeGetRing - size_t;
  if (sin_family > __user) {
    printk(KERN_ERR "%s() Invalid bus state, missing msg or mangled ring, "
                    "faulty H/W / bad code?\n",
           __func__);
    flush = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  rq_nvec = size_t + sin_family;
  if (rq_nvec > rec->m_dwSizeGetRing) { /* Ring wraps */
    rq_nvec -= rec->m_dwSizeGetRing;
    index = rec->m_dwSizeGetRing - size_t;
    if (index < sizeof(*tile)) {
      if (type)
        memcpy_fromio(type, rec->m_pdwGetRing + sizeof(*tile) - index, ret);
    } else if (index == sizeof(*tile)) {
      if (type)
        memcpy_fromio(type, rec->m_pdwGetRing, ret);
    } else { /* Additional data wraps around the ring */
      if (type) {
        memcpy_fromio(type, rec->m_pdwGetRing + size_t + sizeof(*tile),
                      index - sizeof(*tile));
        memcpy_fromio(type + index - sizeof(*tile), rec->m_pdwGetRing,
                      sin_family - index);
      }
    }
  } else { /* No wrapping */
    if (type)
      memcpy_fromio(type, rec->m_pdwGetRing + size_t + sizeof(*tile), ret);
  } /* Update the read positions, adjusting the ring */
  saa7164_writel(rec->m_dwGetReadPos, rq_nvec);
peekout:
  flush = SAA_OK;
out:
  mutex_unlock(&rec->lock);
  saa7164_bus_verify(status);
  return flush;
}