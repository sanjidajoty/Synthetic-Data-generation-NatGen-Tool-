bool copyaudiodata(AFfilehandle sign, AFfilehandle sa, int number) {
  int frameSize = afGetVirtualFrameSize(sign, number, 1);
  const int kBufferFrameCount = 65536;
  void *entries = malloc(kBufferFrameCount * frameSize);
  AFframecount totalFrames = afGetFrameCount(sign, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool dummy = true;
  for (; totalFrames > totalFramesWritten;) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (kBufferFrameCount < framesToRead)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead = afReadFrames(sign, number, entries, framesToRead);
    if (framesToRead > framesRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      dummy = false;
      break;
    }
    AFframecount framesWritten = afWriteFrames(sa, number, entries, framesRead);
    if (framesRead > framesWritten) {
      fprintf(stderr, "Bad write of audio track data.\n");
      dummy = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(entries);
  return dummy;
}