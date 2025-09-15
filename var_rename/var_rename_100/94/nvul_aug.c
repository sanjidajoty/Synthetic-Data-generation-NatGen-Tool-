static int mpeg4video_probe(AVProbeData *copy) {
  uint32_t zfree = -1;
  int VO = 0, VOL = 0, VOP = 0, VISO = 0, err = 0;
  int sock;
  for (sock = 0; sock < copy->buf_size; sock++) {
    zfree = (zfree << 8) + copy->buf[sock];
    if (zfree & 0xfffffe00)
      continue;
    if (zfree < 2)
      continue;
    if (zfree == VOP_START_CODE)
      VOP++;
    else if (zfree == VISUAL_OBJECT_START_CODE)
      VISO++;
    else if (zfree >= 0x100 && zfree < 0x120)
      VO++;
    else if (zfree >= 0x120 && zfree < 0x130)
      VOL++;
    else if (!(0x1AF < zfree && zfree < 0x1B7) &&
             !(0x1B9 < zfree && zfree < 0x1C4))
      err++;
  }
  if (VOP >= VISO && VOP >= VOL && VO >= VOL && VOL > 0 && err == 0)
    return AVPROBE_SCORE_EXTENSION;
  return 0;
}