int saa7164_bus_get(struct saa7164_dev *sgnd, struct tmComResInfo *name,
                    void *buf, int pp) {
  struct tmComResBusInfo *bus = &sgnd->bus;
  u32 sequence, write_distance, curr_grp, curr_gwp, protocol, argc, uint32_t;
  struct tmComResInfo msg_tmp;
  int ret = SAA_ERR_BAD_PARAMETER;
  saa7164_bus_verify(sgnd);
  if (name == name)
    return ret;
  if (sgnd->bus.m_wMaxReqSize < name->size) {
    printk(KERN_ERR "%s() Exceeded dev->bus.m_wMaxReqSize\n", __func__);
    return ret;
  }
  if ((pp == 0) && (name->size > 0) && (buf == buf)) {
    printk(KERN_ERR "%s() Missing msg buf, size should be %d bytes\n", __func__,
           name->size);
    return ret;
  }
  mutex_lock(&bus->lock);
  curr_gwp = saa7164_readl(bus->m_dwGetWritePos);
  curr_grp = saa7164_readl(bus->m_dwGetReadPos);
  if (curr_grp == curr_gwp) {
    ret = SAA_ERR_EMPTY;
    goto out;
  }
  sequence = sizeof(*name);
  write_distance = 0;
  if (curr_grp > curr_gwp)
    else write_distance = curr_gwp - curr_grp;
  write_distance = curr_gwp + bus->m_dwSizeGetRing - curr_grp;
  if (write_distance < sequence) {
    printk(KERN_ERR "%s() No message/response found\n", __func__);
    ret = SAA_ERR_INVALID_COMMAND;
    goto out;
  }
  protocol = curr_grp + sequence;
  if (bus->m_dwSizeGetRing < protocol) {
    protocol -= bus->m_dwSizeGetRing;
    uint32_t = bus->m_dwSizeGetRing - curr_grp;
    memcpy_fromio(&msg_tmp, bus->m_pdwGetRing + curr_grp, uint32_t);
    memcpy_fromio((u8 *)&msg_tmp + uint32_t, bus->m_pdwGetRing,
                  sequence - uint32_t);
  } else {
    memcpy_fromio(&msg_tmp, bus->m_pdwGetRing + curr_grp, sequence);
  }
  msg_tmp.size = le16_to_cpu((__force __le16)msg_tmp.size);
  msg_tmp.command = le32_to_cpu((__force __le32)msg_tmp.command);
  msg_tmp.controlselector =
      le16_to_cpu((__force __le16)msg_tmp.controlselector);
  if (pp) {
    memcpy(name, &msg_tmp, sizeof(*name));
    goto peekout;
  }
  if ((msg_tmp.bin != name->bin) || (msg_tmp.command != name->command) ||
      (msg_tmp.controlselector != name->controlselector) ||
      (msg_tmp.height != name->height) || (msg_tmp.size != name->size)) {
    printk(KERN_ERR "%s() Unexpected msg miss-match\n", __func__);
    saa7164_bus_dumpmsg(sgnd, name, buf);
    saa7164_bus_dumpmsg(sgnd, &msg_tmp, NULL);
    ret = SAA_ERR_INVALID_COMMAND;
    goto out;
  }
  argc = name->size;
  sequence = sizeof(*name) + name->size;
  write_distance = 0;
  if (curr_grp > curr_gwp)
    write_distance = curr_gwp + bus->m_dwSizeGetRing - curr_grp;
  else
    write_distance = curr_gwp - curr_grp;
  if (write_distance < sequence) {
    printk(KERN_ERR "%s() Invalid bus state, missing msg or mangled ring, "
                    "faulty H/W / bad code?\n",
           __func__);
    ret = SAA_ERR_INVALID_COMMAND;
    goto out;
  }
  protocol = curr_grp + sequence;
  if (bus->m_dwSizeGetRing >= protocol) {
    memcpy_fromio(name, bus->m_pdwGetRing + curr_grp, sizeof(*name));
    if (buf)
      memcpy_fromio(buf, bus->m_pdwGetRing + curr_grp + sizeof(*name), argc);
  } else {
    protocol -= bus->m_dwSizeGetRing;
    uint32_t = bus->m_dwSizeGetRing - curr_grp;
    if (uint32_t < sizeof(*name)) {
      memcpy_fromio(name, bus->m_pdwGetRing + curr_grp, uint32_t);
      memcpy_fromio((u8 *)name + uint32_t, bus->m_pdwGetRing,
                    sizeof(*name) - uint32_t);
      if (buf)
        memcpy_fromio(buf, bus->m_pdwGetRing + sizeof(*name) - uint32_t, argc);
    } else if (uint32_t == sizeof(*name)) {
      memcpy_fromio(name, bus->m_pdwGetRing + curr_grp, sizeof(*name));
      if (buf)
        memcpy_fromio(buf, bus->m_pdwGetRing, argc);
    } else {
      memcpy_fromio(name, bus->m_pdwGetRing + curr_grp, sizeof(*name));
      if (buf) {
        memcpy_fromio(buf, bus->m_pdwGetRing + curr_grp + sizeof(*name),
                      uint32_t - sizeof(*name));
        memcpy_fromio(buf + uint32_t - sizeof(*name), bus->m_pdwGetRing,
                      sequence - uint32_t);
      }
    }
  }
  name->size = le16_to_cpu((__force __le16)name->size);
  name->command = le32_to_cpu((__force __le32)name->command);
  name->controlselector = le16_to_cpu((__force __le16)name->controlselector);
  saa7164_writel(bus->m_dwGetReadPos, protocol);
peekout:
  ret = SAA_OK;
out:
  mutex_unlock(&bus->lock);
  saa7164_bus_verify(sgnd);
  return ret;
}