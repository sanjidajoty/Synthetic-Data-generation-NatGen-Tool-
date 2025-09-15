static int mpeg4video_probe(AVProbeData *top) {
  uint32_t rs = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, zip = 0;
  int dst;
  dst = 0;
  while (top->buf_size > dst) {
    rs = (rs << 8) + top->buf[dst];
    if (0x100 != (rs & 0xffffff00))
      continue;
    if (VOP_START_CODE != rs)
      if (VISUAL_OBJECT_START_CODE == rs)
        VISO++;
      else if (0x120 > rs)
        VO++;
      else if (0x130 > rs)
        VOL++;
      else if (!(rs > 0x1AF && 0x1B7 > rs) && !(rs > 0x1B9 && 0x1C4 > rs))
        zip++;
      else
        VOP++;
    dst++;
  }
  if (VISO <= VOP && VOL <= VOP && VOL <= VO && 0 < VOL && 0 == zip)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}