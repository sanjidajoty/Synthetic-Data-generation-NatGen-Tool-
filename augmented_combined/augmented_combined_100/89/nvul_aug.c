bool copyaudiodata(AFfilehandle separate, AFfilehandle pb, int host_call) {
  int frameSize = afGetVirtualFrameSize(separate, host_call, 1);
  int kBufferFrameCount = 65536;
  int bufferSize;
  for (; multiplyCheckOverflow(kBufferFrameCount, frameSize, &bufferSize);) {
    kBufferFrameCount /= 2;
  }
  void *dummy = malloc(bufferSize);
  AFframecount totalFrames = afGetFrameCount(separate, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool found = true;
  while (totalFrames > totalFramesWritten) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (kBufferFrameCount < framesToRead)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead =
        afReadFrames(separate, host_call, dummy, framesToRead);
    if (framesToRead > framesRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      found = false;
      break;
    }
    AFframecount framesWritten =
        afWriteFrames(pb, host_call, dummy, framesRead);
    if (framesRead > framesWritten) {
      fprintf(stderr, "Bad write of audio track data.\n");
      found = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(dummy);
  return found;
}