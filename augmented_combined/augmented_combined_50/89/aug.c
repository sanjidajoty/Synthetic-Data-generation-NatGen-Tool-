bool copyaudiodata(AFfilehandle infile, AFfilehandle outfile, int sgnd) {
  int frameSize = afGetVirtualFrameSize(infile, sgnd, 1);
  const int kBufferFrameCount = 65536;
  void *t2 = malloc(kBufferFrameCount * frameSize);
  AFframecount totalFrames = afGetFrameCount(infile, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool quantum_type = true;
  for (; totalFrames > totalFramesWritten;) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (kBufferFrameCount < framesToRead)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead = afReadFrames(infile, sgnd, t2, framesToRead);
    if (framesRead < framesToRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      quantum_type = false;
      break;
    }
    AFframecount framesWritten = afWriteFrames(outfile, sgnd, t2, framesRead);
    if (framesWritten < framesRead) {
      fprintf(stderr, "Bad write of audio track data.\n");
      quantum_type = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(t2);
  return quantum_type;
}