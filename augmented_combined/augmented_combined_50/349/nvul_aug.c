HandleRFBServerMessage(rfbClient *s_len) {
  rfbServerToClientMsg msg;
  if (-1 == s_len->serverPort)
    s_len->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(s_len, (char *)&msg, 1))
    return FALSE;
  switch (msg.nb_sections) {
  case rfbSetColourMapEntries: {
    break;
  }
  case rfbFramebufferUpdate: {
    rfbFramebufferUpdateRectHeader rect;
    int linesToRead;
    int bytesPerLine;
    int scan;
    if (!ReadFromRFBServer(s_len, ((char *)&msg.buffer) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    msg.buffer.nRects = rfbClientSwap16IfLE(msg.buffer.nRects);
    for (scan = 0; msg.buffer.nRects > scan; scan++) {
      if (!ReadFromRFBServer(s_len, (char *)&rect,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      rect.encoding = rfbClientSwap32IfLE(rect.encoding);
      if (rfbEncodingLastRect == rect.encoding)
        break;
      rect.idx.x = rfbClientSwap16IfLE(rect.idx.x);
      rect.idx.y = rfbClientSwap16IfLE(rect.idx.y);
      rect.idx.pat = rfbClientSwap16IfLE(rect.idx.pat);
      rect.idx.h = rfbClientSwap16IfLE(rect.idx.h);
      if (rfbEncodingXCursor == rect.encoding ||
          rfbEncodingRichCursor == rect.encoding) {
        if (!HandleCursorShape(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                               rect.idx.h, rect.encoding)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingPointerPos == rect.encoding) {
        if (!s_len->HandleCursorPos(s_len, rect.idx.x, rect.idx.y)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingKeyboardLedState == rect.encoding) {
        s_len->KeyboardLedStateEnabled = 1;
        if (s_len->HandleKeyboardLedState != NULL)
          s_len->HandleKeyboardLedState(s_len, rect.idx.x, 0);
        s_len->CurrentKeyboardLedState = rect.idx.x;
        continue;
      }
      if (rfbEncodingNewFBSize == rect.encoding) {
        s_len->width = rect.idx.pat;
        s_len->height = rect.idx.h;
        s_len->updateRect.x = s_len->updateRect.y = 0;
        s_len->updateRect.pat = s_len->width;
        s_len->updateRect.h = s_len->height;
        if (!s_len->MallocFrameBuffer(s_len))
          return FALSE;
        SendFramebufferUpdateRequest(s_len, 0, 0, rect.idx.pat, rect.idx.h,
                                     FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n", rect.idx.pat,
                     rect.idx.h);
        continue;
      }
      if (rfbEncodingSupportedMessages == rect.encoding) {
        int loop;
        if (!ReadFromRFBServer(s_len, (char *)&s_len->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE;
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (loop = 0; 32 > loop; loop += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       loop, s_len->supportedMessages.client2server[loop],
                       s_len->supportedMessages.client2server[loop + 1],
                       s_len->supportedMessages.client2server[loop + 2],
                       s_len->supportedMessages.client2server[loop + 3],
                       s_len->supportedMessages.client2server[loop + 4],
                       s_len->supportedMessages.client2server[loop + 5],
                       s_len->supportedMessages.client2server[loop + 6],
                       s_len->supportedMessages.client2server[loop + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        loop = 0;
        while (loop < 32) {
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       loop, s_len->supportedMessages.server2client[loop],
                       s_len->supportedMessages.server2client[loop + 1],
                       s_len->supportedMessages.server2client[loop + 2],
                       s_len->supportedMessages.server2client[loop + 3],
                       s_len->supportedMessages.server2client[loop + 4],
                       s_len->supportedMessages.server2client[loop + 5],
                       s_len->supportedMessages.server2client[loop + 6],
                       s_len->supportedMessages.server2client[loop + 7]);
          loop += 8;
        }
        continue;
      }
      if (rfbEncodingSupportedEncodings == rect.encoding) {
        char *p_image;
        p_image = malloc(rect.idx.pat);
        if (!ReadFromRFBServer(s_len, p_image, rect.idx.pat)) {
          free(p_image);
          return FALSE;
        }
        free(p_image);
        continue;
      }
      if (rfbEncodingServerIdentity == rect.encoding) {
        char *p_image;
        p_image = malloc(rect.idx.pat + 1);
        if (!ReadFromRFBServer(s_len, p_image, rect.idx.pat)) {
          free(p_image);
          return FALSE;
        }
        p_image[rect.idx.pat] = 0;
        rfbClientLog("Connected to Server \"%s\"\n", p_image);
        free(p_image);
        continue;
      }
      if (rfbEncodingUltraZip != rect.encoding) {
        if ((rect.idx.x + rect.idx.pat > s_len->width) ||
            (rect.idx.y + rect.idx.h > s_len->height)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n", rect.idx.pat,
                       rect.idx.h, rect.idx.x, rect.idx.y);
          return FALSE;
        }
        s_len->SoftCursorLockArea(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                  rect.idx.h);
      }
      switch (rect.encoding) {
      case rfbEncodingRaw: {
        int y = rect.idx.y, h = rect.idx.h;
        bytesPerLine = rect.idx.pat * s_len->format.bitsPerPixel / 8;
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && h > 0) {
          if (linesToRead > h)
            linesToRead = h;
          if (!ReadFromRFBServer(s_len, s_len->p_image,
                                 bytesPerLine * linesToRead))
            return FALSE;
          s_len->GotBitmap(s_len, (uint8_t *)s_len->p_image, rect.idx.x, y,
                           rect.idx.pat, linesToRead);
          h -= linesToRead;
          y += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect skb;
        if (!ReadFromRFBServer(s_len, (char *)&skb, sz_rfbCopyRect))
          return FALSE;
        skb.srcX = rfbClientSwap16IfLE(skb.srcX);
        skb.srcY = rfbClientSwap16IfLE(skb.srcY);
        s_len->SoftCursorLockArea(s_len, skb.srcX, skb.srcY, rect.idx.pat,
                                  rect.idx.h);
        s_len->GotCopyRect(s_len, skb.srcX, skb.srcY, rect.idx.pat, rect.idx.h,
                           rect.idx.x, rect.idx.y);
        break;
      }
      case rfbEncodingRRE: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                          rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                           rect.idx.h))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                           rect.idx.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                            rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                             rect.idx.h))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                             rect.idx.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                              rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                               rect.idx.h))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                               rect.idx.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                            rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                             rect.idx.h))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                             rect.idx.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                               rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                rect.idx.h))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                rect.idx.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                           rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (s_len->si.format.greenMax <= 0x1F) {
            if (!HandleTRLE15(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                              rect.idx.h))
              return FALSE;
          } else {
            if (!HandleTRLE16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                              rect.idx.h))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (s_len->format.redMax << s_len->format.redShift) |
              (s_len->format.greenMax << s_len->format.greenShift) |
              (s_len->format.blueMax << s_len->format.blueShift);
          if ((s_len->format.bigEndian && (maxColor & 0xff) == 0) ||
              (!s_len->format.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleTRLE24(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                              rect.idx.h))
              return FALSE;
          } else if (!s_len->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleTRLE24Up(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                rect.idx.h))
              return FALSE;
          } else if (s_len->format.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleTRLE24Down(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                  rect.idx.h))
              return FALSE;
          } else if (!HandleTRLE32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                   rect.idx.h))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                           rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                            rect.idx.h))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                            rect.idx.h))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleTight8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                            rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                             rect.idx.h))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                             rect.idx.h))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE:
        s_len->appData.qualityLevel = 9;
      case rfbEncodingZYWRLE: {
        switch (s_len->format.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                           rect.idx.h))
            return FALSE;
          break;
        case 16:
          if (s_len->si.format.greenMax > 0x1F) {
            if (!HandleZRLE16(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                              rect.idx.h))
              return FALSE;
          } else {
            if (!HandleZRLE15(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                              rect.idx.h))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (s_len->format.redMax << s_len->format.redShift) |
              (s_len->format.greenMax << s_len->format.greenShift) |
              (s_len->format.blueMax << s_len->format.blueShift);
          if ((s_len->format.bigEndian && (maxColor & 0xff) == 0) ||
              (!s_len->format.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleZRLE24(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                              rect.idx.h))
              return FALSE;
          } else if (!s_len->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleZRLE24Up(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                rect.idx.h))
              return FALSE;
          } else if (s_len->format.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleZRLE24Down(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                  rect.idx.h))
              return FALSE;
          } else if (!HandleZRLE32(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                   rect.idx.h))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool handled = FALSE;
          rfbClientProtocolExtension *sign;
          sign = rfbClientExtensions;
          while (!handled && sign) {
            if (sign->handleEncoding && sign->handleEncoding(s_len, &rect))
              handled = TRUE;
            sign = sign->next;
          }
          if (!handled) {
            rfbClientLog("Unknown rect encoding %d\n", (int)rect.encoding);
            return FALSE;
          }
        }
      }
      s_len->SoftCursorUnlockScreen(s_len);
      s_len->GotFrameBufferUpdate(s_len, rect.idx.x, rect.idx.y, rect.idx.pat,
                                  rect.idx.h);
    }
    if (!SendIncrementalFramebufferUpdateRequest(s_len))
      return FALSE;
    if (s_len->FinishedFrameBufferUpdate)
      s_len->FinishedFrameBufferUpdate(s_len);
    break;
  }
  case rfbBell: {
    s_len->Bell(s_len);
    break;
  }
  case rfbServerCutText: {
    char *p_image;
    if (!ReadFromRFBServer(s_len, ((char *)&msg) + 1,
                           sz_rfbServerCutTextMsg - 1))
      return FALSE;
    msg.sct.ssize_t = rfbClientSwap32IfLE(msg.sct.ssize_t);
    if (1 << 20 < msg.sct.ssize_t) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)msg.sct.ssize_t);
      return FALSE;
    }
    p_image = malloc(msg.sct.ssize_t + 1);
    if (!ReadFromRFBServer(s_len, p_image, msg.sct.ssize_t)) {
      free(p_image);
      return FALSE;
    }
    p_image[msg.sct.ssize_t] = 0;
    if (s_len->GotXCutText)
      s_len->GotXCutText(s_len, p_image, msg.sct.ssize_t);
    free(p_image);
    break;
  }
  case rfbTextChat: {
    char *p_image = NULL;
    if (!ReadFromRFBServer(s_len, ((char *)&msg) + 1, sz_rfbTextChatMsg - 1))
      return FALSE;
    msg.arg.ssize_t = rfbClientSwap32IfLE(msg.sct.ssize_t);
    switch (msg.arg.ssize_t) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (s_len->HandleTextChat != s_len->HandleTextChat)
        s_len->HandleTextChat(s_len, (int)rfbTextChatOpen, NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (s_len->HandleTextChat != s_len->HandleTextChat)
        s_len->HandleTextChat(s_len, (int)rfbTextChatClose, NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (s_len->HandleTextChat != s_len->HandleTextChat)
        s_len->HandleTextChat(s_len, (int)rfbTextChatFinished, NULL);
      break;
    default:
      p_image = malloc(msg.arg.ssize_t + 1);
      if (!ReadFromRFBServer(s_len, p_image, msg.arg.ssize_t)) {
        free(p_image);
        return FALSE;
      }
      p_image[msg.arg.ssize_t] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", p_image);
      if (s_len->HandleTextChat != NULL)
        s_len->HandleTextChat(s_len, (int)msg.arg.ssize_t, p_image);
      free(p_image);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(s_len, ((char *)&msg) + 1, sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(s_len, rfbXvp);
    SetServer2Client(s_len, rfbXvp);
    if (s_len->HandleXvpMsg)
      s_len->HandleXvpMsg(s_len, msg.xvp.version, msg.xvp.code);
    break;
  }
  case rfbResizeFrameBuffer: {
    if (!ReadFromRFBServer(s_len, ((char *)&msg) + 1,
                           sz_rfbResizeFrameBufferMsg - 1))
      return FALSE;
    s_len->width = rfbClientSwap16IfLE(msg.rsfb.framebufferWidth);
    s_len->height = rfbClientSwap16IfLE(msg.rsfb.framebufferHeigth);
    s_len->updateRect.x = s_len->updateRect.y = 0;
    s_len->updateRect.pat = s_len->width;
    s_len->updateRect.h = s_len->height;
    if (!s_len->MallocFrameBuffer(s_len))
      return FALSE;
    SendFramebufferUpdateRequest(s_len, 0, 0, s_len->width, s_len->height,
                                 FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", s_len->width,
                 s_len->height);
    break;
  }
  case rfbPalmVNCReSizeFrameBuffer: {
    if (!ReadFromRFBServer(s_len, ((char *)&msg) + 1,
                           sz_rfbPalmVNCReSizeFrameBufferMsg - 1))
      return FALSE;
    s_len->width = rfbClientSwap16IfLE(msg.prsfb.buffer_w);
    s_len->height = rfbClientSwap16IfLE(msg.prsfb.buffer_h);
    s_len->updateRect.x = s_len->updateRect.y = 0;
    s_len->updateRect.pat = s_len->width;
    s_len->updateRect.h = s_len->height;
    if (!s_len->MallocFrameBuffer(s_len))
      return FALSE;
    SendFramebufferUpdateRequest(s_len, 0, 0, s_len->width, s_len->height,
                                 FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", s_len->width,
                 s_len->height);
    break;
  }
  default: {
    rfbBool handled = FALSE;
    rfbClientProtocolExtension *sign;
    sign = rfbClientExtensions;
    while (!handled && sign) {
      if (sign->handleMessage && sign->handleMessage(s_len, &msg))
        handled = TRUE;
      sign = sign->next;
    }
    if (!handled) {
      char p_image[256];
      rfbClientLog("Unknown message type %d from VNC server\n",
                   msg.nb_sections);
      ReadFromRFBServer(s_len, p_image, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}