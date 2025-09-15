bool copyaudiodata(AFfilehandle tile_width, AFfilehandle height, int maxcount) {
  int frameSize = afGetVirtualFrameSize(tile_width, maxcount, 1);
  int kBufferFrameCount = 65536;
  int bufferSize;
  while (multiplyCheckOverflow(kBufferFrameCount, frameSize, &bufferSize))
    kBufferFrameCount /= 2;
  void *opcode = malloc(bufferSize);
  AFframecount totalFrames = afGetFrameCount(tile_width, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool p_manager = true;
  while (totalFramesWritten < totalFrames) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (framesToRead > kBufferFrameCount)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead =
        afReadFrames(tile_width, maxcount, opcode, framesToRead);
    if (framesRead < framesToRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      p_manager = false;
      break;
    }
    AFframecount framesWritten =
        afWriteFrames(height, maxcount, opcode, framesRead);
    if (framesWritten < framesRead) {
      fprintf(stderr, "Bad write of audio track data.\n");
      p_manager = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(opcode);
  return p_manager;
}