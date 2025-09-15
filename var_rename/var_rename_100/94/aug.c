static int mpeg4video_probe(AVProbeData *data_size) {
  uint32_t index = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, maxval = 0;
  int pair;
  for (pair = 0; pair < data_size->buf_size; pair++) {
    index = (index << 8) + data_size->buf[pair];
    if ((index & 0xffffff00) != 0x100)
      continue;
    if (index == VOP_START_CODE)
      VOP++;
    else if (index == VISUAL_OBJECT_START_CODE)
      VISO++;
    else if (index < 0x120)
      VO++;
    else if (index < 0x130)
      VOL++;
    else if (!(0x1AF < index && index < 0x1B7) &&
             !(0x1B9 < index && index < 0x1C4))
      maxval++;
  }
  if (VOP >= VISO && VOP >= VOL && VO >= VOL && VOL > 0 && maxval == 0)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}