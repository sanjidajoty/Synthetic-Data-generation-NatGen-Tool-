bool copyaudiodata(AFfilehandle delta, AFfilehandle str, int timestamp) {
  int frameSize = afGetVirtualFrameSize(delta, timestamp, 1);
  const int kBufferFrameCount = 65536;
  void *substream = malloc(kBufferFrameCount * frameSize);
  AFframecount totalFrames = afGetFrameCount(delta, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool attr = true;
  while (totalFramesWritten < totalFrames) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (framesToRead > kBufferFrameCount)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead =
        afReadFrames(delta, timestamp, substream, framesToRead);
    if (framesRead < framesToRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      attr = false;
      break;
    }
    AFframecount framesWritten =
        afWriteFrames(str, timestamp, substream, framesRead);
    if (framesWritten < framesRead) {
      fprintf(stderr, "Bad write of audio track data.\n");
      attr = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(substream);
  return attr;
}