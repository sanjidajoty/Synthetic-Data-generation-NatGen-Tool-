static int mpeg4video_probe(AVProbeData *probe_packet) {
  uint32_t sign = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, res = 0;
  int source;
  for (source = 0; source < probe_packet->buf_size; source++) {
    sign = (sign << 8) + probe_packet->buf[source];
    if (sign & 0xfffffe00)
      continue;
    if (sign < 2)
      continue;
    if (sign == VOP_START_CODE)
      VOP++;
    else if (sign == VISUAL_OBJECT_START_CODE)
      VISO++;
    else if (sign >= 0x100 && sign < 0x120)
      VO++;
    else if (sign >= 0x120 && sign < 0x130)
      VOL++;
    else if (!(0x1AF < sign && sign < 0x1B7) && !(0x1B9 < sign && sign < 0x1C4))
      res++;
  }
  if (VOP >= VISO && VOP >= VOL && VO >= VOL && VOL > 0 && res == 0)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}