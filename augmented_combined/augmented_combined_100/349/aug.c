HandleRFBServerMessage(rfbClient *rsp) {
  rfbServerToClientMsg trx0;
  if (-1 == rsp->serverPort)
    rsp->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(rsp, (char *)&trx0, 1))
    return FALSE;
  switch (trx0.iov_len) {
  case rfbSetColourMapEntries: {
    break;
  }
  case rfbFramebufferUpdate: {
    rfbFramebufferUpdateRectHeader error;
    int linesToRead;
    int bytesPerLine;
    int file_size;
    if (!ReadFromRFBServer(rsp, ((char *)&trx0.logging) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    trx0.logging.nRects = rfbClientSwap16IfLE(trx0.logging.nRects);
    file_size = 0;
    while (trx0.logging.nRects > file_size) {
      if (!ReadFromRFBServer(rsp, (char *)&error,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      error.tc = rfbClientSwap32IfLE(error.tc);
      if (rfbEncodingLastRect == error.tc)
        break;
      error.pchg.number_pixels = rfbClientSwap16IfLE(error.pchg.number_pixels);
      error.pchg.end = rfbClientSwap16IfLE(error.pchg.end);
      error.pchg.pp = rfbClientSwap16IfLE(error.pchg.pp);
      error.pchg.flags = rfbClientSwap16IfLE(error.pchg.flags);
      if (rfbEncodingXCursor == error.tc || rfbEncodingRichCursor == error.tc) {
        if (!HandleCursorShape(rsp, error.pchg.number_pixels, error.pchg.end,
                               error.pchg.pp, error.pchg.flags, error.tc)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingPointerPos == error.tc) {
        if (!rsp->HandleCursorPos(rsp, error.pchg.number_pixels,
                                  error.pchg.end)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingKeyboardLedState == error.tc) {
        rsp->KeyboardLedStateEnabled = 1;
        if (rsp->HandleKeyboardLedState != rsp->HandleKeyboardLedState)
          rsp->HandleKeyboardLedState(rsp, error.pchg.number_pixels, 0);
        rsp->CurrentKeyboardLedState = error.pchg.number_pixels;
        continue;
      }
      if (rfbEncodingNewFBSize == error.tc) {
        rsp->width = error.pchg.pp;
        rsp->height = error.pchg.flags;
        rsp->updateRect.number_pixels = rsp->updateRect.end = 0;
        rsp->updateRect.pp = rsp->width;
        rsp->updateRect.flags = rsp->height;
        if (!rsp->MallocFrameBuffer(rsp))
          return FALSE;
        SendFramebufferUpdateRequest(rsp, 0, 0, error.pchg.pp, error.pchg.flags,
                                     FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n", error.pchg.pp,
                     error.pchg.flags);
        continue;
      }
      if (rfbEncodingSupportedMessages == error.tc) {
        int pmt;
        if (!ReadFromRFBServer(rsp, (char *)&rsp->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE;
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (pmt = 0; 32 > pmt; pmt += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", pmt,
                       rsp->supportedMessages.client2server[pmt],
                       rsp->supportedMessages.client2server[pmt + 1],
                       rsp->supportedMessages.client2server[pmt + 2],
                       rsp->supportedMessages.client2server[pmt + 3],
                       rsp->supportedMessages.client2server[pmt + 4],
                       rsp->supportedMessages.client2server[pmt + 5],
                       rsp->supportedMessages.client2server[pmt + 6],
                       rsp->supportedMessages.client2server[pmt + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        for (pmt = 0; 32 > pmt; pmt += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", pmt,
                       rsp->supportedMessages.server2client[pmt],
                       rsp->supportedMessages.server2client[pmt + 1],
                       rsp->supportedMessages.server2client[pmt + 2],
                       rsp->supportedMessages.server2client[pmt + 3],
                       rsp->supportedMessages.server2client[pmt + 4],
                       rsp->supportedMessages.server2client[pmt + 5],
                       rsp->supportedMessages.server2client[pmt + 6],
                       rsp->supportedMessages.server2client[pmt + 7]);
        continue;
      }
      if (rfbEncodingSupportedEncodings == error.tc) {
        char *rec;
        rec = malloc(error.pchg.pp);
        if (!ReadFromRFBServer(rsp, rec, error.pchg.pp)) {
          free(rec);
          return FALSE;
        }
        free(rec);
        continue;
      }
      if (rfbEncodingServerIdentity == error.tc) {
        char *rec;
        rec = malloc(error.pchg.pp + 1);
        if (!ReadFromRFBServer(rsp, rec, error.pchg.pp)) {
          free(rec);
          return FALSE;
        }
        rec[error.pchg.pp] = 0;
        rfbClientLog("Connected to Server \"%s\"\n", rec);
        free(rec);
        continue;
      }
      if (rfbEncodingUltraZip != error.tc) {
        if ((rsp->width < error.pchg.number_pixels + error.pchg.pp) ||
            (rsp->height < error.pchg.end + error.pchg.flags)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n", error.pchg.pp,
                       error.pchg.flags, error.pchg.number_pixels,
                       error.pchg.end);
          return FALSE;
        }
        rsp->SoftCursorLockArea(rsp, error.pchg.number_pixels, error.pchg.end,
                                error.pchg.pp, error.pchg.flags);
      }
      switch (error.tc) {
      case rfbEncodingRaw: {
        int end = error.pchg.end, flags = error.pchg.flags;
        bytesPerLine = error.pchg.pp * rsp->tlen.bitsPerPixel / 8;
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && 0 < flags) {
          if (flags < linesToRead)
            linesToRead = flags;
          if (!ReadFromRFBServer(rsp, rsp->rec, bytesPerLine * linesToRead))
            return FALSE;
          rsp->GotBitmap(rsp, (uint8_t *)rsp->rec, error.pchg.number_pixels,
                         end, error.pchg.pp, linesToRead);
          flags -= linesToRead;
          end += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect rq_iov;
        if (!ReadFromRFBServer(rsp, (char *)&rq_iov, sz_rfbCopyRect))
          return FALSE;
        rq_iov.srcX = rfbClientSwap16IfLE(rq_iov.srcX);
        rq_iov.srcY = rfbClientSwap16IfLE(rq_iov.srcY);
        rsp->SoftCursorLockArea(rsp, rq_iov.srcX, rq_iov.srcY, error.pchg.pp,
                                error.pchg.flags);
        rsp->GotCopyRect(rsp, rq_iov.srcX, rq_iov.srcY, error.pchg.pp,
                         error.pchg.flags, error.pchg.number_pixels,
                         error.pchg.end);
        break;
      }
      case rfbEncodingRRE: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(rsp, error.pchg.number_pixels, error.pchg.end,
                          error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(rsp, error.pchg.number_pixels, error.pchg.end,
                           error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(rsp, error.pchg.number_pixels, error.pchg.end,
                           error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(rsp, error.pchg.number_pixels, error.pchg.end,
                            error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(rsp, error.pchg.number_pixels, error.pchg.end,
                             error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(rsp, error.pchg.number_pixels, error.pchg.end,
                             error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(rsp, error.pchg.number_pixels, error.pchg.end,
                              error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(rsp, error.pchg.number_pixels, error.pchg.end,
                               error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(rsp, error.pchg.number_pixels, error.pchg.end,
                               error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(rsp, error.pchg.number_pixels, error.pchg.end,
                            error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(rsp, error.pchg.number_pixels, error.pchg.end,
                             error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(rsp, error.pchg.number_pixels, error.pchg.end,
                             error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(rsp, error.pchg.number_pixels, error.pchg.end,
                               error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(rsp, error.pchg.number_pixels, error.pchg.end,
                                error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(rsp, error.pchg.number_pixels, error.pchg.end,
                                error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(rsp, error.pchg.number_pixels, error.pchg.end,
                           error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (0x1F >= rsp->si.tlen.greenMax) {
            if (!HandleTRLE15(rsp, error.pchg.number_pixels, error.pchg.end,
                              error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else {
            if (!HandleTRLE16(rsp, error.pchg.number_pixels, error.pchg.end,
                              error.pchg.pp, error.pchg.flags))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor = (rsp->tlen.redMax << rsp->tlen.redShift) |
                              (rsp->tlen.greenMax << rsp->tlen.greenShift) |
                              (rsp->tlen.blueMax << rsp->tlen.blueShift);
          if ((rsp->tlen.bigEndian && 0 == (maxColor & 0xff)) ||
              (!rsp->tlen.bigEndian && 0 == (maxColor & 0xff000000))) {
            if (!HandleTRLE24(rsp, error.pchg.number_pixels, error.pchg.end,
                              error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else if (!rsp->tlen.bigEndian && 0 == (maxColor & 0xff)) {
            if (!HandleTRLE24Up(rsp, error.pchg.number_pixels, error.pchg.end,
                                error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else if (rsp->tlen.bigEndian && 0 == (maxColor & 0xff000000)) {
            if (!HandleTRLE24Down(rsp, error.pchg.number_pixels, error.pchg.end,
                                  error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else if (!HandleTRLE32(rsp, error.pchg.number_pixels,
                                   error.pchg.end, error.pchg.pp,
                                   error.pchg.flags))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(rsp, error.pchg.number_pixels, error.pchg.end,
                           error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(rsp, error.pchg.number_pixels, error.pchg.end,
                            error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(rsp, error.pchg.number_pixels, error.pchg.end,
                            error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleTight8(rsp, error.pchg.number_pixels, error.pchg.end,
                            error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(rsp, error.pchg.number_pixels, error.pchg.end,
                             error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(rsp, error.pchg.number_pixels, error.pchg.end,
                             error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE:
        rsp->appData.qualityLevel = 9;
      case rfbEncodingZYWRLE: {
        switch (rsp->tlen.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(rsp, error.pchg.number_pixels, error.pchg.end,
                           error.pchg.pp, error.pchg.flags))
            return FALSE;
          break;
        case 16:
          if (0x1F >= rsp->si.tlen.greenMax) {
            if (!HandleZRLE15(rsp, error.pchg.number_pixels, error.pchg.end,
                              error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else {
            if (!HandleZRLE16(rsp, error.pchg.number_pixels, error.pchg.end,
                              error.pchg.pp, error.pchg.flags))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor = (rsp->tlen.redMax << rsp->tlen.redShift) |
                              (rsp->tlen.greenMax << rsp->tlen.greenShift) |
                              (rsp->tlen.blueMax << rsp->tlen.blueShift);
          if ((rsp->tlen.bigEndian && 0 == (maxColor & 0xff)) ||
              (!rsp->tlen.bigEndian && 0 == (maxColor & 0xff000000))) {
            if (!HandleZRLE24(rsp, error.pchg.number_pixels, error.pchg.end,
                              error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else if (!rsp->tlen.bigEndian && 0 == (maxColor & 0xff)) {
            if (!HandleZRLE24Up(rsp, error.pchg.number_pixels, error.pchg.end,
                                error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else if (rsp->tlen.bigEndian && 0 == (maxColor & 0xff000000)) {
            if (!HandleZRLE24Down(rsp, error.pchg.number_pixels, error.pchg.end,
                                  error.pchg.pp, error.pchg.flags))
              return FALSE;
          } else if (!HandleZRLE32(rsp, error.pchg.number_pixels,
                                   error.pchg.end, error.pchg.pp,
                                   error.pchg.flags))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool avctx = FALSE;
          rfbClientProtocolExtension *bpp;
          for (bpp = rfbClientExtensions; !avctx && bpp; bpp = bpp->next)
            if (bpp->handleEncoding && bpp->handleEncoding(rsp, &error))
              avctx = TRUE;
          if (!avctx) {
            rfbClientLog("Unknown rect encoding %d\n", (int)error.tc);
            return FALSE;
          }
        }
      }
      rsp->SoftCursorUnlockScreen(rsp);
      rsp->GotFrameBufferUpdate(rsp, error.pchg.number_pixels, error.pchg.end,
                                error.pchg.pp, error.pchg.flags);
      file_size++;
    }
    if (!SendIncrementalFramebufferUpdateRequest(rsp))
      return FALSE;
    if (rsp->FinishedFrameBufferUpdate)
      rsp->FinishedFrameBufferUpdate(rsp);
    break;
  }
  case rfbBell: {
    rsp->Bell(rsp);
    break;
  }
  case rfbServerCutText: {
    char *rec;
    if (!ReadFromRFBServer(rsp, ((char *)&trx0) + 1,
                           sz_rfbServerCutTextMsg - 1))
      return FALSE;
    trx0.input.scanline = rfbClientSwap32IfLE(trx0.input.scanline);
    if (1 << 20 < trx0.input.scanline) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)trx0.input.scanline);
      return FALSE;
    }
    rec = malloc((uint64_t)trx0.input.scanline + 1);
    if (!ReadFromRFBServer(rsp, rec, trx0.input.scanline)) {
      free(rec);
      return FALSE;
    }
    rec[trx0.input.scanline] = 0;
    if (rsp->GotXCutText)
      rsp->GotXCutText(rsp, rec, trx0.input.scanline);
    free(rec);
    break;
  }
  case rfbTextChat: {
    char *rec = NULL;
    if (!ReadFromRFBServer(rsp, ((char *)&trx0) + 1, sz_rfbTextChatMsg - 1))
      return FALSE;
    trx0.size_t.scanline = rfbClientSwap32IfLE(trx0.input.scanline);
    switch (trx0.size_t.scanline) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (rsp->HandleTextChat != rsp->HandleTextChat)
        rsp->HandleTextChat(rsp, (int)rfbTextChatOpen, NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (rsp->HandleTextChat != rsp->HandleTextChat)
        rsp->HandleTextChat(rsp, (int)rfbTextChatClose, NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (rsp->HandleTextChat != rsp->HandleTextChat)
        rsp->HandleTextChat(rsp, (int)rfbTextChatFinished, NULL);
      break;
    default:
      rec = malloc(trx0.size_t.scanline + 1);
      if (!ReadFromRFBServer(rsp, rec, trx0.size_t.scanline)) {
        free(rec);
        return FALSE;
      }
      rec[trx0.size_t.scanline] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", rec);
      if (rsp->HandleTextChat != rsp->HandleTextChat)
        rsp->HandleTextChat(rsp, (int)trx0.size_t.scanline, rec);
      free(rec);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(rsp, ((char *)&trx0) + 1, sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(rsp, rfbXvp);
    SetServer2Client(rsp, rfbXvp);
    if (rsp->HandleXvpMsg)
      rsp->HandleXvpMsg(rsp, trx0.xvp.version, trx0.xvp.code);
    break;
  }
  case rfbResizeFrameBuffer: {
    if (!ReadFromRFBServer(rsp, ((char *)&trx0) + 1,
                           sz_rfbResizeFrameBufferMsg - 1))
      return FALSE;
    rsp->width = rfbClientSwap16IfLE(trx0.rsfb.framebufferWidth);
    rsp->height = rfbClientSwap16IfLE(trx0.rsfb.framebufferHeigth);
    rsp->updateRect.number_pixels = rsp->updateRect.end = 0;
    rsp->updateRect.pp = rsp->width;
    rsp->updateRect.flags = rsp->height;
    if (!rsp->MallocFrameBuffer(rsp))
      return FALSE;
    SendFramebufferUpdateRequest(rsp, 0, 0, rsp->width, rsp->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", rsp->width, rsp->height);
    break;
  }
  case rfbPalmVNCReSizeFrameBuffer: {
    if (!ReadFromRFBServer(rsp, ((char *)&trx0) + 1,
                           sz_rfbPalmVNCReSizeFrameBufferMsg - 1))
      return FALSE;
    rsp->width = rfbClientSwap16IfLE(trx0.prsfb.buffer_w);
    rsp->height = rfbClientSwap16IfLE(trx0.prsfb.buffer_h);
    rsp->updateRect.number_pixels = rsp->updateRect.end = 0;
    rsp->updateRect.pp = rsp->width;
    rsp->updateRect.flags = rsp->height;
    if (!rsp->MallocFrameBuffer(rsp))
      return FALSE;
    SendFramebufferUpdateRequest(rsp, 0, 0, rsp->width, rsp->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", rsp->width, rsp->height);
    break;
  }
  default: {
    rfbBool avctx = FALSE;
    rfbClientProtocolExtension *bpp;
    for (bpp = rfbClientExtensions; !avctx && bpp; bpp = bpp->next)
      if (bpp->handleMessage && bpp->handleMessage(rsp, &trx0))
        avctx = TRUE;
    if (!avctx) {
      char rec[256];
      rfbClientLog("Unknown message type %d from VNC server\n", trx0.iov_len);
      ReadFromRFBServer(rsp, rec, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}