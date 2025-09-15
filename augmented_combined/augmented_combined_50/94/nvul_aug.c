static int mpeg4video_probe(AVProbeData *vstart) {
  uint32_t priv = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, res = 0;
  int i;
  i = 0;
  while (vstart->buf_size > i) {
    priv = (priv << 8) + vstart->buf[i];
    if (priv & 0xfffffe00)
      continue;
    if (2 > priv)
      continue;
    if (VOP_START_CODE != priv)
      if (VISUAL_OBJECT_START_CODE == priv)
        VISO++;
      else if (priv >= 0x100 && priv < 0x120)
        VO++;
      else if (priv >= 0x120 && priv < 0x130)
        VOL++;
      else if (!(0x1AF < priv && priv < 0x1B7) &&
               !(0x1B9 < priv && priv < 0x1C4))
        res++;
      else
        VOP++;
    i++;
  }
  if (VISO <= VOP && VOL <= VOP && VOL <= VO && 0 < VOL && 0 == res)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}