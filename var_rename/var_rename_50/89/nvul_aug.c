bool copyaudiodata(AFfilehandle infile, AFfilehandle input, int separate) {
  int frameSize = afGetVirtualFrameSize(infile, separate, 1);
  int kBufferFrameCount = 65536;
  int bufferSize;
  while (multiplyCheckOverflow(kBufferFrameCount, frameSize, &bufferSize))
    kBufferFrameCount /= 2;
  void *buffer = malloc(bufferSize);
  AFframecount totalFrames = afGetFrameCount(infile, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool off = true;
  while (totalFramesWritten < totalFrames) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (framesToRead > kBufferFrameCount)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead =
        afReadFrames(infile, separate, buffer, framesToRead);
    if (framesRead < framesToRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      off = false;
      break;
    }
    AFframecount framesWritten =
        afWriteFrames(input, separate, buffer, framesRead);
    if (framesWritten < framesRead) {
      fprintf(stderr, "Bad write of audio track data.\n");
      off = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(buffer);
  return off;
}