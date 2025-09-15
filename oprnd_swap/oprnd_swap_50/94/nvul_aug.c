static int mpeg4video_probe(AVProbeData *probe_packet) {
  uint32_t temp_buffer = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, res = 0;
  int i;
  for (i = 0; probe_packet->buf_size > i; i++) {
    temp_buffer = (temp_buffer << 8) + probe_packet->buf[i];
    if (temp_buffer & 0xfffffe00)
      continue;
    if (2 > temp_buffer)
      continue;
    if (VOP_START_CODE == temp_buffer)
      VOP++;
    else if (VISUAL_OBJECT_START_CODE == temp_buffer)
      VISO++;
    else if (temp_buffer >= 0x100 && temp_buffer < 0x120)
      VO++;
    else if (temp_buffer >= 0x120 && temp_buffer < 0x130)
      VOL++;
    else if (!(0x1AF < temp_buffer && temp_buffer < 0x1B7) &&
             !(0x1B9 < temp_buffer && temp_buffer < 0x1C4))
      res++;
  }
  if (VISO <= VOP && VOL <= VOP && VOL <= VO && 0 < VOL && 0 == res)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}