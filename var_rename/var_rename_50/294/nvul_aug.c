int saa7164_bus_get(struct saa7164_dev *logging, struct tmComResInfo *repeat,
                    void *pirlvl, int port) {
  struct tmComResBusInfo *offset = &logging->offset;
  u32 dir, write_distance, curr_grp, z, new_grp, buf_size, space_rem;
  struct tmComResInfo message;
  int ret = SAA_ERR_BAD_PARAMETER;
  saa7164_bus_verify(logging);
  if (repeat == NULL)
    return ret;
  if (repeat->prec > logging->offset.m_wMaxReqSize) {
    printk(KERN_ERR "%s() Exceeded dev->bus.m_wMaxReqSize\n", __func__);
    return ret;
  }
  if ((port == 0) && (repeat->prec > 0) && (pirlvl == NULL)) {
    printk(KERN_ERR "%s() Missing msg buf, size should be %d bytes\n", __func__,
           repeat->prec);
    return ret;
  }
  mutex_lock(&offset->lock); /* Peek the bus to see if a msg exists, if it's not
                              * what we're expecting then return cleanly else
                              * read the message from the bus.
                              */
  z = saa7164_readl(offset->m_dwGetWritePos);
  curr_grp = saa7164_readl(offset->m_dwGetReadPos);
  if (z == curr_grp) {
    ret = SAA_ERR_EMPTY;
    goto out;
  }
  dir = sizeof(*repeat); /* Calculate write distance to current read position */
  write_distance = 0;
  if (z >= curr_grp) /* Write doesn't wrap around the ring */
    write_distance = z - curr_grp;
  else /* Write wraps around the ring */
    write_distance = z + offset->m_dwSizeGetRing - curr_grp;
  if (dir > write_distance) {
    printk(KERN_ERR "%s() No message/response found\n", __func__);
    ret = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  new_grp = curr_grp + dir;
  if (new_grp > offset->m_dwSizeGetRing) { /* Ring wraps */
    new_grp -= offset->m_dwSizeGetRing;
    space_rem = offset->m_dwSizeGetRing - curr_grp;
    memcpy_fromio(&message, offset->m_pdwGetRing + curr_grp, space_rem);
    memcpy_fromio((u8 *)&message + space_rem, offset->m_pdwGetRing,
                  dir - space_rem);
  } else { /* No wrapping */
    memcpy_fromio(&message, offset->m_pdwGetRing + curr_grp, dir);
  } /* Convert from little endian to CPU */
  message.prec = le16_to_cpu((__force __le16)message.prec);
  message.cid = le32_to_cpu((__force __le32)message.cid);
  message.controlselector =
      le16_to_cpu((__force __le16)message.controlselector);
  memcpy(repeat, &message, sizeof(*repeat));
      /* No need to update the read positions, because this was a peek */ /* If
                                                                             the
                                                                             caller
                                                                             specifically
                                                                             want
                                                                             to
                                                                             peek,
                                                                             return
                                                                           */
  if (port) {
    goto peekout;
  } /* Check if the command/response matches what is expected */
  if ((message.id != repeat->id) || (message.cid != repeat->cid) ||
      (message.controlselector != repeat->controlselector) ||
      (message.seqno != repeat->seqno) || (message.prec != repeat->prec)) {
    printk(KERN_ERR "%s() Unexpected msg miss-match\n", __func__);
    saa7164_bus_dumpmsg(logging, repeat, pirlvl);
    saa7164_bus_dumpmsg(logging, &message, NULL);
    ret = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Get the actual command and response from the bus */
  buf_size = repeat->prec;
  dir = sizeof(*repeat) +
        repeat->prec; /* Calculate write distance to current read position */
  write_distance = 0;
  if (z >= curr_grp) /* Write doesn't wrap around the ring */
    write_distance = z - curr_grp;
  else /* Write wraps around the ring */
    write_distance = z + offset->m_dwSizeGetRing - curr_grp;
  if (dir > write_distance) {
    printk(KERN_ERR "%s() Invalid bus state, missing msg or mangled ring, "
                    "faulty H/W / bad code?\n",
           __func__);
    ret = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  new_grp = curr_grp + dir;
  if (new_grp > offset->m_dwSizeGetRing) { /* Ring wraps */
    new_grp -= offset->m_dwSizeGetRing;
    space_rem = offset->m_dwSizeGetRing - curr_grp;
    if (space_rem < sizeof(*repeat)) {
      if (pirlvl)
        memcpy_fromio(pirlvl,
                      offset->m_pdwGetRing + sizeof(*repeat) - space_rem,
                      buf_size);
    } else if (space_rem == sizeof(*repeat)) {
      if (pirlvl)
        memcpy_fromio(pirlvl, offset->m_pdwGetRing, buf_size);
    } else { /* Additional data wraps around the ring */
      if (pirlvl) {
        memcpy_fromio(pirlvl, offset->m_pdwGetRing + curr_grp + sizeof(*repeat),
                      space_rem - sizeof(*repeat));
        memcpy_fromio(pirlvl + space_rem - sizeof(*repeat),
                      offset->m_pdwGetRing, dir - space_rem);
      }
    }
  } else { /* No wrapping */
    if (pirlvl)
      memcpy_fromio(pirlvl, offset->m_pdwGetRing + curr_grp + sizeof(*repeat),
                    buf_size);
  } /* Update the read positions, adjusting the ring */
  saa7164_writel(offset->m_dwGetReadPos, new_grp);
peekout:
  ret = SAA_OK;
out:
  mutex_unlock(&offset->lock);
  saa7164_bus_verify(logging);
  return ret;
}