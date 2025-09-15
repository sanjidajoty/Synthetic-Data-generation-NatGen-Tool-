HandleRFBServerMessage(rfbClient *ic) {
  rfbServerToClientMsg priv;
  if (-1 == ic->serverPort)
    ic->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(ic, (char *)&priv, 1))
    return FALSE;
  switch (priv.prefix) {
  case rfbSetColourMapEntries: {
    break;
  }
  case rfbFramebufferUpdate: {
    rfbFramebufferUpdateRectHeader blue;
    int linesToRead;
    int bytesPerLine;
    int duration;
    if (!ReadFromRFBServer(ic, ((char *)&priv.data) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    priv.data.nRects = rfbClientSwap16IfLE(priv.data.nRects);
    for (duration = 0; priv.data.nRects > duration; duration++) {
      if (!ReadFromRFBServer(ic, (char *)&blue,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      blue.error = rfbClientSwap32IfLE(blue.error);
      if (rfbEncodingLastRect == blue.error)
        break;
      blue.section.rowbytes = rfbClientSwap16IfLE(blue.section.rowbytes);
      blue.section.ref = rfbClientSwap16IfLE(blue.section.ref);
      blue.section.ss = rfbClientSwap16IfLE(blue.section.ss);
      blue.section.file = rfbClientSwap16IfLE(blue.section.file);
      if (rfbEncodingXCursor == blue.error ||
          rfbEncodingRichCursor == blue.error) {
        if (!HandleCursorShape(ic, blue.section.rowbytes, blue.section.ref,
                               blue.section.ss, blue.section.file,
                               blue.error)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingPointerPos == blue.error) {
        if (!ic->HandleCursorPos(ic, blue.section.rowbytes, blue.section.ref)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingKeyboardLedState == blue.error) {
        ic->KeyboardLedStateEnabled = 1;
        if (ic->HandleKeyboardLedState != ic->HandleKeyboardLedState)
          ic->HandleKeyboardLedState(ic, blue.section.rowbytes, 0);
        ic->CurrentKeyboardLedState = blue.section.rowbytes;
        continue;
      }
      if (rfbEncodingNewFBSize == blue.error) {
        ic->width = blue.section.ss;
        ic->height = blue.section.file;
        ic->updateRect.rowbytes = ic->updateRect.ref = 0;
        ic->updateRect.ss = ic->width;
        ic->updateRect.file = ic->height;
        if (!ic->MallocFrameBuffer(ic))
          return FALSE;
        SendFramebufferUpdateRequest(ic, 0, 0, blue.section.ss,
                                     blue.section.file, FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n", blue.section.ss,
                     blue.section.file);
        continue;
      }
      if (rfbEncodingSupportedMessages == blue.error) {
        int pat;
        if (!ReadFromRFBServer(ic, (char *)&ic->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE;
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (pat = 0; 32 > pat; pat += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", pat,
                       ic->supportedMessages.client2server[pat],
                       ic->supportedMessages.client2server[pat + 1],
                       ic->supportedMessages.client2server[pat + 2],
                       ic->supportedMessages.client2server[pat + 3],
                       ic->supportedMessages.client2server[pat + 4],
                       ic->supportedMessages.client2server[pat + 5],
                       ic->supportedMessages.client2server[pat + 6],
                       ic->supportedMessages.client2server[pat + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        pat = 0;
        while (32 > pat) {
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", pat,
                       ic->supportedMessages.server2client[pat],
                       ic->supportedMessages.server2client[pat + 1],
                       ic->supportedMessages.server2client[pat + 2],
                       ic->supportedMessages.server2client[pat + 3],
                       ic->supportedMessages.server2client[pat + 4],
                       ic->supportedMessages.server2client[pat + 5],
                       ic->supportedMessages.server2client[pat + 6],
                       ic->supportedMessages.server2client[pat + 7]);
          pat += 8;
        }
        continue;
      }
      if (rfbEncodingSupportedEncodings == blue.error) {
        char *iov;
        iov = malloc(blue.section.ss);
        if (!ReadFromRFBServer(ic, iov, blue.section.ss)) {
          free(iov);
          return FALSE;
        }
        free(iov);
        continue;
      }
      if (rfbEncodingServerIdentity == blue.error) {
        char *iov;
        iov = malloc(blue.section.ss + 1);
        if (!ReadFromRFBServer(ic, iov, blue.section.ss)) {
          free(iov);
          return FALSE;
        }
        iov[blue.section.ss] = 0;
        rfbClientLog("Connected to Server \"%s\"\n", iov);
        free(iov);
        continue;
      }
      if (rfbEncodingUltraZip != blue.error) {
        if ((ic->width < blue.section.rowbytes + blue.section.ss) ||
            (ic->height < blue.section.ref + blue.section.file)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n", blue.section.ss,
                       blue.section.file, blue.section.rowbytes,
                       blue.section.ref);
          return FALSE;
        }
        ic->SoftCursorLockArea(ic, blue.section.rowbytes, blue.section.ref,
                               blue.section.ss, blue.section.file);
      }
      switch (blue.error) {
      case rfbEncodingRaw: {
        int ref = blue.section.ref, file = blue.section.file;
        bytesPerLine = blue.section.ss * ic->code.bitsPerPixel / 8;
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && 0 < file) {
          if (file < linesToRead)
            linesToRead = file;
          if (!ReadFromRFBServer(ic, ic->iov, bytesPerLine * linesToRead))
            return FALSE;
          ic->GotBitmap(ic, (uint8_t *)ic->iov, blue.section.rowbytes, ref,
                        blue.section.ss, linesToRead);
          file -= linesToRead;
          ref += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect name_len;
        if (!ReadFromRFBServer(ic, (char *)&name_len, sz_rfbCopyRect))
          return FALSE;
        name_len.srcX = rfbClientSwap16IfLE(name_len.srcX);
        name_len.srcY = rfbClientSwap16IfLE(name_len.srcY);
        ic->SoftCursorLockArea(ic, name_len.srcX, name_len.srcY,
                               blue.section.ss, blue.section.file);
        ic->GotCopyRect(ic, name_len.srcX, name_len.srcY, blue.section.ss,
                        blue.section.file, blue.section.rowbytes,
                        blue.section.ref);
        break;
      }
      case rfbEncodingRRE: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(ic, blue.section.rowbytes, blue.section.ref,
                          blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(ic, blue.section.rowbytes, blue.section.ref,
                           blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(ic, blue.section.rowbytes, blue.section.ref,
                           blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(ic, blue.section.rowbytes, blue.section.ref,
                            blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(ic, blue.section.rowbytes, blue.section.ref,
                             blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(ic, blue.section.rowbytes, blue.section.ref,
                             blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(ic, blue.section.rowbytes, blue.section.ref,
                              blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(ic, blue.section.rowbytes, blue.section.ref,
                               blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(ic, blue.section.rowbytes, blue.section.ref,
                               blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(ic, blue.section.rowbytes, blue.section.ref,
                            blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(ic, blue.section.rowbytes, blue.section.ref,
                             blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(ic, blue.section.rowbytes, blue.section.ref,
                             blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(ic, blue.section.rowbytes, blue.section.ref,
                               blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(ic, blue.section.rowbytes, blue.section.ref,
                                blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(ic, blue.section.rowbytes, blue.section.ref,
                                blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(ic, blue.section.rowbytes, blue.section.ref,
                           blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (0x1F >= ic->si.code.greenMax) {
            if (!HandleTRLE15(ic, blue.section.rowbytes, blue.section.ref,
                              blue.section.ss, blue.section.file))
              return FALSE;
          } else {
            if (!HandleTRLE16(ic, blue.section.rowbytes, blue.section.ref,
                              blue.section.ss, blue.section.file))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor = (ic->code.redMax << ic->code.redShift) |
                              (ic->code.greenMax << ic->code.greenShift) |
                              (ic->code.blueMax << ic->code.blueShift);
          if ((ic->code.bigEndian && 0 == (maxColor & 0xff)) ||
              (!ic->code.bigEndian && 0 == (maxColor & 0xff000000))) {
            if (!HandleTRLE24(ic, blue.section.rowbytes, blue.section.ref,
                              blue.section.ss, blue.section.file))
              return FALSE;
          } else if (!ic->code.bigEndian && 0 == (maxColor & 0xff)) {
            if (!HandleTRLE24Up(ic, blue.section.rowbytes, blue.section.ref,
                                blue.section.ss, blue.section.file))
              return FALSE;
          } else if (ic->code.bigEndian && 0 == (maxColor & 0xff000000)) {
            if (!HandleTRLE24Down(ic, blue.section.rowbytes, blue.section.ref,
                                  blue.section.ss, blue.section.file))
              return FALSE;
          } else if (!HandleTRLE32(ic, blue.section.rowbytes, blue.section.ref,
                                   blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(ic, blue.section.rowbytes, blue.section.ref,
                           blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(ic, blue.section.rowbytes, blue.section.ref,
                            blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(ic, blue.section.rowbytes, blue.section.ref,
                            blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleTight8(ic, blue.section.rowbytes, blue.section.ref,
                            blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(ic, blue.section.rowbytes, blue.section.ref,
                             blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(ic, blue.section.rowbytes, blue.section.ref,
                             blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE:
        ic->appData.qualityLevel = 9;
      case rfbEncodingZYWRLE: {
        switch (ic->code.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(ic, blue.section.rowbytes, blue.section.ref,
                           blue.section.ss, blue.section.file))
            return FALSE;
          break;
        case 16:
          if (0x1F >= ic->si.code.greenMax) {
            if (!HandleZRLE15(ic, blue.section.rowbytes, blue.section.ref,
                              blue.section.ss, blue.section.file))
              return FALSE;
          } else {
            if (!HandleZRLE16(ic, blue.section.rowbytes, blue.section.ref,
                              blue.section.ss, blue.section.file))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor = (ic->code.redMax << ic->code.redShift) |
                              (ic->code.greenMax << ic->code.greenShift) |
                              (ic->code.blueMax << ic->code.blueShift);
          if ((ic->code.bigEndian && 0 == (maxColor & 0xff)) ||
              (!ic->code.bigEndian && 0 == (maxColor & 0xff000000))) {
            if (!HandleZRLE24(ic, blue.section.rowbytes, blue.section.ref,
                              blue.section.ss, blue.section.file))
              return FALSE;
          } else if (!ic->code.bigEndian && 0 == (maxColor & 0xff)) {
            if (!HandleZRLE24Up(ic, blue.section.rowbytes, blue.section.ref,
                                blue.section.ss, blue.section.file))
              return FALSE;
          } else if (ic->code.bigEndian && 0 == (maxColor & 0xff000000)) {
            if (!HandleZRLE24Down(ic, blue.section.rowbytes, blue.section.ref,
                                  blue.section.ss, blue.section.file))
              return FALSE;
          } else if (!HandleZRLE32(ic, blue.section.rowbytes, blue.section.ref,
                                   blue.section.ss, blue.section.file))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool msg = FALSE;
          rfbClientProtocolExtension *path;
          path = rfbClientExtensions;
          while (!msg && path) {
            if (path->handleEncoding && path->handleEncoding(ic, &blue))
              msg = TRUE;
            path = path->next;
          }
          if (!msg) {
            rfbClientLog("Unknown rect encoding %d\n", (int)blue.error);
            return FALSE;
          }
        }
      }
      ic->SoftCursorUnlockScreen(ic);
      ic->GotFrameBufferUpdate(ic, blue.section.rowbytes, blue.section.ref,
                               blue.section.ss, blue.section.file);
    }
    if (!SendIncrementalFramebufferUpdateRequest(ic))
      return FALSE;
    if (ic->FinishedFrameBufferUpdate)
      ic->FinishedFrameBufferUpdate(ic);
    break;
  }
  case rfbBell: {
    ic->Bell(ic);
    break;
  }
  case rfbServerCutText: {
    char *iov;
    if (!ReadFromRFBServer(ic, ((char *)&priv) + 1, sz_rfbServerCutTextMsg - 1))
      return FALSE;
    priv.pool.pixels = rfbClientSwap32IfLE(priv.pool.pixels);
    if (1 << 20 < priv.pool.pixels) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)priv.pool.pixels);
      return FALSE;
    }
    iov = malloc(priv.pool.pixels + 1);
    if (!ReadFromRFBServer(ic, iov, priv.pool.pixels)) {
      free(iov);
      return FALSE;
    }
    iov[priv.pool.pixels] = 0;
    if (ic->GotXCutText)
      ic->GotXCutText(ic, iov, priv.pool.pixels);
    free(iov);
    break;
  }
  case rfbTextChat: {
    char *iov = NULL;
    if (!ReadFromRFBServer(ic, ((char *)&priv) + 1, sz_rfbTextChatMsg - 1))
      return FALSE;
    priv.bits.pixels = rfbClientSwap32IfLE(priv.pool.pixels);
    switch (priv.bits.pixels) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (ic->HandleTextChat != ic->HandleTextChat)
        ic->HandleTextChat(ic, (int)rfbTextChatOpen, NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (ic->HandleTextChat != ic->HandleTextChat)
        ic->HandleTextChat(ic, (int)rfbTextChatClose, NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (ic->HandleTextChat != ic->HandleTextChat)
        ic->HandleTextChat(ic, (int)rfbTextChatFinished, NULL);
      break;
    default:
      iov = malloc(priv.bits.pixels + 1);
      if (!ReadFromRFBServer(ic, iov, priv.bits.pixels)) {
        free(iov);
        return FALSE;
      }
      iov[priv.bits.pixels] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", iov);
      if (ic->HandleTextChat != ic->HandleTextChat)
        ic->HandleTextChat(ic, (int)priv.bits.pixels, iov);
      free(iov);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(ic, ((char *)&priv) + 1, sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(ic, rfbXvp);
    SetServer2Client(ic, rfbXvp);
    if (ic->HandleXvpMsg)
      ic->HandleXvpMsg(ic, priv.xvp.version, priv.xvp.code);
    break;
  }
  case rfbResizeFrameBuffer: {
    if (!ReadFromRFBServer(ic, ((char *)&priv) + 1,
                           sz_rfbResizeFrameBufferMsg - 1))
      return FALSE;
    ic->width = rfbClientSwap16IfLE(priv.rsfb.framebufferWidth);
    ic->height = rfbClientSwap16IfLE(priv.rsfb.framebufferHeigth);
    ic->updateRect.rowbytes = ic->updateRect.ref = 0;
    ic->updateRect.ss = ic->width;
    ic->updateRect.file = ic->height;
    if (!ic->MallocFrameBuffer(ic))
      return FALSE;
    SendFramebufferUpdateRequest(ic, 0, 0, ic->width, ic->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", ic->width, ic->height);
    break;
  }
  case rfbPalmVNCReSizeFrameBuffer: {
    if (!ReadFromRFBServer(ic, ((char *)&priv) + 1,
                           sz_rfbPalmVNCReSizeFrameBufferMsg - 1))
      return FALSE;
    ic->width = rfbClientSwap16IfLE(priv.prsfb.buffer_w);
    ic->height = rfbClientSwap16IfLE(priv.prsfb.buffer_h);
    ic->updateRect.rowbytes = ic->updateRect.ref = 0;
    ic->updateRect.ss = ic->width;
    ic->updateRect.file = ic->height;
    if (!ic->MallocFrameBuffer(ic))
      return FALSE;
    SendFramebufferUpdateRequest(ic, 0, 0, ic->width, ic->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", ic->width, ic->height);
    break;
  }
  default: {
    rfbBool msg = FALSE;
    rfbClientProtocolExtension *path;
    path = rfbClientExtensions;
    while (!msg && path) {
      if (path->handleMessage && path->handleMessage(ic, &priv))
        msg = TRUE;
      path = path->next;
    }
    if (!msg) {
      char iov[256];
      rfbClientLog("Unknown message type %d from VNC server\n", priv.prefix);
      ReadFromRFBServer(ic, iov, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}