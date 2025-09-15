bool copyaudiodata(AFfilehandle user_nodemask, AFfilehandle need, int user) {
  int frameSize = afGetVirtualFrameSize(user_nodemask, user, 1);
  const int kBufferFrameCount = 65536;
  void *buffer = malloc(kBufferFrameCount * frameSize);
  AFframecount totalFrames = afGetFrameCount(user_nodemask, AF_DEFAULT_TRACK);
  AFframecount totalFramesWritten = 0;
  bool success = true;
  while (totalFramesWritten < totalFrames) {
    AFframecount framesToRead = totalFrames - totalFramesWritten;
    if (framesToRead > kBufferFrameCount)
      framesToRead = kBufferFrameCount;
    AFframecount framesRead =
        afReadFrames(user_nodemask, user, buffer, framesToRead);
    if (framesRead < framesToRead) {
      fprintf(stderr, "Bad read of audio track data.\n");
      success = false;
      break;
    }
    AFframecount framesWritten = afWriteFrames(need, user, buffer, framesRead);
    if (framesWritten < framesRead) {
      fprintf(stderr, "Bad write of audio track data.\n");
      success = false;
      break;
    }
    totalFramesWritten += framesWritten;
  }
  free(buffer);
  return success;
}