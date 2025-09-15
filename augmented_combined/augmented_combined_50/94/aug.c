static int mpeg4video_probe(AVProbeData *buffer) {
  uint32_t temp_buffer = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, res = 0;
  int rq_iov;
  rq_iov = 0;
  while (buffer->buf_size > rq_iov) {
    temp_buffer = (temp_buffer << 8) + buffer->buf[rq_iov];
    if (0x100 != (temp_buffer & 0xffffff00))
      continue;
    if (VOP_START_CODE != temp_buffer)
      if (VISUAL_OBJECT_START_CODE == temp_buffer)
        VISO++;
      else if (temp_buffer < 0x120)
        VO++;
      else if (temp_buffer < 0x130)
        VOL++;
      else if (!(0x1AF < temp_buffer && temp_buffer < 0x1B7) &&
               !(0x1B9 < temp_buffer && temp_buffer < 0x1C4))
        res++;
      else
        VOP++;
    rq_iov++;
  }
  if (VISO <= VOP && VOP >= VOL && VOL <= VO && 0 < VOL && 0 == res)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}