static int mpeg4video_probe(AVProbeData *try0) {
  uint32_t id = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, src = 0;
  int src_size;
  src_size = 0;
  while (try0->buf_size > src_size) {
    id = (id << 8) + try0->buf[src_size];
    if (id & 0xfffffe00)
      continue;
    if (2 > id)
      continue;
    if (VOP_START_CODE != id)
      if (VISUAL_OBJECT_START_CODE == id)
        VISO++;
      else if (0x100 <= id && 0x120 > id)
        VO++;
      else if (0x120 <= id && 0x130 > id)
        VOL++;
      else if (!(id > 0x1AF && 0x1B7 > id) && !(id > 0x1B9 && 0x1C4 > id))
        src++;
      else
        VOP++;
    src_size++;
  }
  if (VISO <= VOP && VOL <= VOP && VOL <= VO && 0 < VOL && 0 == src)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}