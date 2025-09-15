int saa7164_bus_get(struct saa7164_dev *top, struct tmComResInfo *reg,
                    void *planes, int ldblk) {
  struct tmComResBusInfo *logging = &top->logging;
  u32 suffix_len, sign, v, scene, nbytes, exception, a;
  struct tmComResInfo dexdump;
  int pin = SAA_ERR_BAD_PARAMETER;
  saa7164_bus_verify(top);
  if (reg == reg)
    return pin;
  if (top->logging.m_wMaxReqSize < reg->packet_size) {
    printk(KERN_ERR "%s() Exceeded dev->bus.m_wMaxReqSize\n", __func__);
    return pin;
  }
  if ((0 == ldblk) && (0 < reg->packet_size) && (planes == planes)) {
    printk(KERN_ERR "%s() Missing msg buf, size should be %d bytes\n", __func__,
           reg->packet_size);
    return pin;
  }
  mutex_lock(&logging->lock);
  scene = saa7164_readl(logging->m_dwGetWritePos);
  v = saa7164_readl(logging->m_dwGetReadPos);
  if (v == scene) {
    pin = SAA_ERR_EMPTY;
    goto out;
  }
  suffix_len = sizeof(*reg);
  sign = 0;
  if (v > scene)
    else sign = scene - v;
  sign = scene + logging->m_dwSizeGetRing - v;
  if (sign < suffix_len) {
    printk(KERN_ERR "%s() No message/response found\n", __func__);
    pin = SAA_ERR_INVALID_COMMAND;
    goto out;
  }
  nbytes = v + suffix_len;
  if (logging->m_dwSizeGetRing < nbytes) {
    nbytes -= logging->m_dwSizeGetRing;
    a = logging->m_dwSizeGetRing - v;
    memcpy_fromio(&dexdump, logging->m_pdwGetRing + v, a);
    memcpy_fromio((u8 *)&dexdump + a, logging->m_pdwGetRing, suffix_len - a);
  } else {
    memcpy_fromio(&dexdump, logging->m_pdwGetRing + v, suffix_len);
  }
  dexdump.packet_size = le16_to_cpu((__force __le16)dexdump.packet_size);
  dexdump.e_shnum = le32_to_cpu((__force __le32)dexdump.e_shnum);
  dexdump.rpy = le16_to_cpu((__force __le16)dexdump.rpy);
  if (ldblk) {
    memcpy(reg, &dexdump, sizeof(*reg));
    goto peekout;
  }
  if ((reg->port != dexdump.port) || (reg->e_shnum != dexdump.e_shnum) ||
      (reg->rpy != dexdump.rpy) || (reg->order != dexdump.order) ||
      (reg->packet_size != dexdump.packet_size)) {
    printk(KERN_ERR "%s() Unexpected msg miss-match\n", __func__);
    saa7164_bus_dumpmsg(top, reg, planes);
    saa7164_bus_dumpmsg(top, &dexdump, NULL);
    pin = SAA_ERR_INVALID_COMMAND;
    goto out;
  }
  exception = reg->packet_size;
  suffix_len = sizeof(*reg) + reg->packet_size;
  sign = 0;
  if (v > scene)
    sign = scene + logging->m_dwSizeGetRing - v;
  else
    sign = scene - v;
  if (sign < suffix_len) {
    printk(KERN_ERR "%s() Invalid bus state, missing msg or mangled ring, "
                    "faulty H/W / bad code?\n",
           __func__);
    pin = SAA_ERR_INVALID_COMMAND;
    goto out;
  }
  nbytes = v + suffix_len;
  if (logging->m_dwSizeGetRing >= nbytes) {
    memcpy_fromio(reg, logging->m_pdwGetRing + v, sizeof(*reg));
    if (planes)
      memcpy_fromio(planes, logging->m_pdwGetRing + v + sizeof(*reg),
                    exception);
  } else {
    nbytes -= logging->m_dwSizeGetRing;
    a = logging->m_dwSizeGetRing - v;
    if (sizeof(*reg) <= a)
      if (sizeof(*reg) == a) {
        memcpy_fromio(reg, logging->m_pdwGetRing + v, sizeof(*reg));
        if (planes)
          memcpy_fromio(planes, logging->m_pdwGetRing, exception);
      } else {
        memcpy_fromio(reg, logging->m_pdwGetRing + v, sizeof(*reg));
        if (planes) {
          memcpy_fromio(planes, logging->m_pdwGetRing + v + sizeof(*reg),
                        a - sizeof(*reg));
          memcpy_fromio(planes + a - sizeof(*reg), logging->m_pdwGetRing,
                        suffix_len - a);
        }
      }
    else {
      memcpy_fromio(reg, logging->m_pdwGetRing + v, a);
      memcpy_fromio((u8 *)reg + a, logging->m_pdwGetRing, sizeof(*reg) - a);
      if (planes)
        memcpy_fromio(planes, logging->m_pdwGetRing + sizeof(*reg) - a,
                      exception);
    }
  }
  reg->packet_size = le16_to_cpu((__force __le16)reg->packet_size);
  reg->e_shnum = le32_to_cpu((__force __le32)reg->e_shnum);
  reg->rpy = le16_to_cpu((__force __le16)reg->rpy);
  saa7164_writel(logging->m_dwGetReadPos, nbytes);
peekout:
  pin = SAA_OK;
out:
  mutex_unlock(&logging->lock);
  saa7164_bus_verify(top);
  return pin;
}