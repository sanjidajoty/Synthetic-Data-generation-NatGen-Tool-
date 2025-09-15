int saa7164_bus_get(struct saa7164_dev *nb_sections, struct tmComResInfo *rpy,
                    void *buf, int peekonly) {
  struct tmComResBusInfo *bus = &nb_sections->bus;
  u32 bytes_to_read, write_distance, curr_grp, retval, planes, buf_size,
      space_rem;
  struct tmComResInfo rq_nvec;
  int sym_count = SAA_ERR_BAD_PARAMETER;
  saa7164_bus_verify(nb_sections);
  if (rpy == NULL)
    return sym_count;
  if (rpy->pkt > nb_sections->bus.m_wMaxReqSize) {
    printk(KERN_ERR "%s() Exceeded dev->bus.m_wMaxReqSize\n", __func__);
    return sym_count;
  }
  if ((peekonly == 0) && (rpy->pkt > 0) && (buf == NULL)) {
    printk(KERN_ERR "%s() Missing msg buf, size should be %d bytes\n", __func__,
           rpy->pkt);
    return sym_count;
  }
  mutex_lock(&bus->lock); /* Peek the bus to see if a msg exists, if it's not
                           * what we're expecting then return cleanly else read
                           * the message from the bus.
                           */
  retval = saa7164_readl(bus->m_dwGetWritePos);
  curr_grp = saa7164_readl(bus->m_dwGetReadPos);
  if (retval == curr_grp) {
    sym_count = SAA_ERR_EMPTY;
    goto out;
  }
  bytes_to_read =
      sizeof(*rpy); /* Calculate write distance to current read position */
  write_distance = 0;
  if (retval >= curr_grp) /* Write doesn't wrap around the ring */
    write_distance = retval - curr_grp;
  else /* Write wraps around the ring */
    write_distance = retval + bus->m_dwSizeGetRing - curr_grp;
  if (bytes_to_read > write_distance) {
    printk(KERN_ERR "%s() No message/response found\n", __func__);
    sym_count = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  planes = curr_grp + bytes_to_read;
  if (planes > bus->m_dwSizeGetRing) { /* Ring wraps */
    planes -= bus->m_dwSizeGetRing;
    space_rem = bus->m_dwSizeGetRing - curr_grp;
    memcpy_fromio(&rq_nvec, bus->m_pdwGetRing + curr_grp, space_rem);
    memcpy_fromio((u8 *)&rq_nvec + space_rem, bus->m_pdwGetRing,
                  bytes_to_read - space_rem);
  } else { /* No wrapping */
    memcpy_fromio(&rq_nvec, bus->m_pdwGetRing + curr_grp, bytes_to_read);
  } /* Convert from little endian to CPU */
  rq_nvec.pkt = le16_to_cpu((__force __le16)rq_nvec.pkt);
  rq_nvec.command = le32_to_cpu((__force __le32)rq_nvec.command);
  rq_nvec.pid = le16_to_cpu((__force __le16)rq_nvec.pid);
      /* No need to update the read positions, because this was a peek */ /* If
                                                                             the
                                                                             caller
                                                                             specifically
                                                                             want
                                                                             to
                                                                             peek,
                                                                             return
                                                                           */
  if (peekonly) {
    memcpy(rpy, &rq_nvec, sizeof(*rpy));
    goto peekout;
  } /* Check if the command/response matches what is expected */
  if ((rq_nvec.rt != rpy->rt) || (rq_nvec.command != rpy->command) ||
      (rq_nvec.pid != rpy->pid) || (rq_nvec.tmp != rpy->tmp) ||
      (rq_nvec.pkt != rpy->pkt)) {
    printk(KERN_ERR "%s() Unexpected msg miss-match\n", __func__);
    saa7164_bus_dumpmsg(nb_sections, rpy, buf);
    saa7164_bus_dumpmsg(nb_sections, &rq_nvec, NULL);
    sym_count = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Get the actual command and response from the bus */
  buf_size = rpy->pkt;
  bytes_to_read =
      sizeof(*rpy) +
      rpy->pkt; /* Calculate write distance to current read position */
  write_distance = 0;
  if (retval >= curr_grp) /* Write doesn't wrap around the ring */
    write_distance = retval - curr_grp;
  else /* Write wraps around the ring */
    write_distance = retval + bus->m_dwSizeGetRing - curr_grp;
  if (bytes_to_read > write_distance) {
    printk(KERN_ERR "%s() Invalid bus state, missing msg or mangled ring, "
                    "faulty H/W / bad code?\n",
           __func__);
    sym_count = SAA_ERR_INVALID_COMMAND;
    goto out;
  } /* Calculate the new read position */
  planes = curr_grp + bytes_to_read;
  if (planes > bus->m_dwSizeGetRing) { /* Ring wraps */
    planes -= bus->m_dwSizeGetRing;
    space_rem = bus->m_dwSizeGetRing - curr_grp;
    if (space_rem < sizeof(*rpy)) { /* msg wraps around the ring */
      memcpy_fromio(rpy, bus->m_pdwGetRing + curr_grp, space_rem);
      memcpy_fromio((u8 *)rpy + space_rem, bus->m_pdwGetRing,
                    sizeof(*rpy) - space_rem);
      if (buf)
        memcpy_fromio(buf, bus->m_pdwGetRing + sizeof(*rpy) - space_rem,
                      buf_size);
    } else if (space_rem == sizeof(*rpy)) {
      memcpy_fromio(rpy, bus->m_pdwGetRing + curr_grp, sizeof(*rpy));
      if (buf)
        memcpy_fromio(buf, bus->m_pdwGetRing, buf_size);
    } else { /* Additional data wraps around the ring */
      memcpy_fromio(rpy, bus->m_pdwGetRing + curr_grp, sizeof(*rpy));
      if (buf) {
        memcpy_fromio(buf, bus->m_pdwGetRing + curr_grp + sizeof(*rpy),
                      space_rem - sizeof(*rpy));
        memcpy_fromio(buf + space_rem - sizeof(*rpy), bus->m_pdwGetRing,
                      bytes_to_read - space_rem);
      }
    }
  } else { /* No wrapping */
    memcpy_fromio(rpy, bus->m_pdwGetRing + curr_grp, sizeof(*rpy));
    if (buf)
      memcpy_fromio(buf, bus->m_pdwGetRing + curr_grp + sizeof(*rpy), buf_size);
  } /* Convert from little endian to CPU */
  rpy->pkt = le16_to_cpu((__force __le16)rpy->pkt);
  rpy->command = le32_to_cpu((__force __le32)rpy->command);
  rpy->pid = le16_to_cpu(
      (__force __le16)
          rpy->pid); /* Update the read positions, adjusting the ring */
  saa7164_writel(bus->m_dwGetReadPos, planes);
peekout:
  sym_count = SAA_OK;
out:
  mutex_unlock(&bus->lock);
  saa7164_bus_verify(nb_sections);
  return sym_count;
}