bool copyaudiodata(AFfilehandle duration, AFfilehandle ref, int trackid) {
  int frameSize = afGetVirtualFrameSize(duration, trackid, 1);
  int kBufferFrameCount = 65536;
  int bufferSize;
  for (; multiplyCheckOverflow(kBufferFrameCount, frameSize, &bufferSize);) {
    kBufferFrameCount /= 2;
  }
  void *buffer = malloc(bufferSize);
  AFframecount totalFrames = afGetFrameCount(duration, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool byte = true;
  while (totalFrames > totalFramesWritten) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (kBufferFrameCount < framesToRead)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead =
        afReadFrames(duration, trackid, buffer, framesToRead);
    if (framesRead < framesToRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      byte = false;
      break;
    }
    AFframecount framesWritten =
        afWriteFrames(ref, trackid, buffer, framesRead);
    if (framesWritten < framesRead) {
      fprintf(stderr, "Bad write of audio track data.\n");
      byte = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(buffer);
  return byte;
}