HandleRFBServerMessage(rfbClient *client) {
  rfbServerToClientMsg msg;
  if (-1 == client->serverPort)
    client->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(client, (char *)&msg, 1))
    return FALSE;
  switch (msg.self) {
  case rfbSetColourMapEntries: {
    break;
  }
  case rfbFramebufferUpdate: {
    rfbFramebufferUpdateRectHeader offset;
    int linesToRead;
    int bytesPerLine;
    int i;
    if (!ReadFromRFBServer(client, ((char *)&msg.fu) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    msg.fu.nRects = rfbClientSwap16IfLE(msg.fu.nRects);
    i = 0;
    while (msg.fu.nRects > i) {
      if (!ReadFromRFBServer(client, (char *)&offset,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      offset.pkt = rfbClientSwap32IfLE(offset.pkt);
      if (rfbEncodingLastRect == offset.pkt)
        break;
      offset.ctx.x = rfbClientSwap16IfLE(offset.ctx.x);
      offset.ctx.y = rfbClientSwap16IfLE(offset.ctx.y);
      offset.ctx.max_value = rfbClientSwap16IfLE(offset.ctx.max_value);
      offset.ctx.line = rfbClientSwap16IfLE(offset.ctx.line);
      if (rfbEncodingXCursor == offset.pkt ||
          rfbEncodingRichCursor == offset.pkt) {
        if (!HandleCursorShape(client, offset.ctx.x, offset.ctx.y,
                               offset.ctx.max_value, offset.ctx.line,
                               offset.pkt)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingPointerPos == offset.pkt) {
        if (!client->HandleCursorPos(client, offset.ctx.x, offset.ctx.y)) {
          return FALSE;
        }
        continue;
      }
      if (rfbEncodingKeyboardLedState == offset.pkt) {
        client->KeyboardLedStateEnabled = 1;
        if (client->HandleKeyboardLedState != NULL)
          client->HandleKeyboardLedState(client, offset.ctx.x, 0);
        client->CurrentKeyboardLedState = offset.ctx.x;
        continue;
      }
      if (rfbEncodingNewFBSize == offset.pkt) {
        client->width = offset.ctx.max_value;
        client->height = offset.ctx.line;
        client->updateRect.x = client->updateRect.y = 0;
        client->updateRect.max_value = client->width;
        client->updateRect.line = client->height;
        if (!client->MallocFrameBuffer(client))
          return FALSE;
        SendFramebufferUpdateRequest(client, 0, 0, offset.ctx.max_value,
                                     offset.ctx.line, FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n", offset.ctx.max_value,
                     offset.ctx.line);
        continue;
      }
      if (rfbEncodingSupportedMessages == offset.pkt) {
        int idx;
        if (!ReadFromRFBServer(client, (char *)&client->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE;
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (idx = 0; 32 > idx; idx += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", idx,
                       client->supportedMessages.client2server[idx],
                       client->supportedMessages.client2server[idx + 1],
                       client->supportedMessages.client2server[idx + 2],
                       client->supportedMessages.client2server[idx + 3],
                       client->supportedMessages.client2server[idx + 4],
                       client->supportedMessages.client2server[idx + 5],
                       client->supportedMessages.client2server[idx + 6],
                       client->supportedMessages.client2server[idx + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        for (idx = 0; 32 > idx; idx += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", idx,
                       client->supportedMessages.server2client[idx],
                       client->supportedMessages.server2client[idx + 1],
                       client->supportedMessages.server2client[idx + 2],
                       client->supportedMessages.server2client[idx + 3],
                       client->supportedMessages.server2client[idx + 4],
                       client->supportedMessages.server2client[idx + 5],
                       client->supportedMessages.server2client[idx + 6],
                       client->supportedMessages.server2client[idx + 7]);
        continue;
      }
      if (rfbEncodingSupportedEncodings == offset.pkt) {
        char *dst;
        dst = malloc(offset.ctx.max_value);
        if (!ReadFromRFBServer(client, dst, offset.ctx.max_value)) {
          free(dst);
          return FALSE;
        }
        free(dst);
        continue;
      }
      if (rfbEncodingServerIdentity == offset.pkt) {
        char *dst;
        dst = malloc(offset.ctx.max_value + 1);
        if (!ReadFromRFBServer(client, dst, offset.ctx.max_value)) {
          free(dst);
          return FALSE;
        }
        dst[offset.ctx.max_value] = 0;
        rfbClientLog("Connected to Server \"%s\"\n", dst);
        free(dst);
        continue;
      }
      if (rfbEncodingUltraZip != offset.pkt) {
        if ((offset.ctx.x + offset.ctx.max_value > client->width) ||
            (offset.ctx.y + offset.ctx.line > client->height)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n",
                       offset.ctx.max_value, offset.ctx.line, offset.ctx.x,
                       offset.ctx.y);
          return FALSE;
        }
        client->SoftCursorLockArea(client, offset.ctx.x, offset.ctx.y,
                                   offset.ctx.max_value, offset.ctx.line);
      }
      switch (offset.pkt) {
      case rfbEncodingRaw: {
        int y = offset.ctx.y, line = offset.ctx.line;
        bytesPerLine = offset.ctx.max_value * client->format.bitsPerPixel / 8;
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && line > 0) {
          if (linesToRead > line)
            linesToRead = line;
          if (!ReadFromRFBServer(client, client->dst,
                                 bytesPerLine * linesToRead))
            return FALSE;
          client->GotBitmap(client, (uint8_t *)client->dst, offset.ctx.x, y,
                            offset.ctx.max_value, linesToRead);
          line -= linesToRead;
          y += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect str_start;
        if (!ReadFromRFBServer(client, (char *)&str_start, sz_rfbCopyRect))
          return FALSE;
        str_start.srcX = rfbClientSwap16IfLE(str_start.srcX);
        str_start.srcY = rfbClientSwap16IfLE(str_start.srcY);
        client->SoftCursorLockArea(client, str_start.srcX, str_start.srcY,
                                   offset.ctx.max_value, offset.ctx.line);
        client->GotCopyRect(client, str_start.srcX, str_start.srcY,
                            offset.ctx.max_value, offset.ctx.line, offset.ctx.x,
                            offset.ctx.y);
        break;
      }
      case rfbEncodingRRE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(client, offset.ctx.x, offset.ctx.y,
                          offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(client, offset.ctx.x, offset.ctx.y,
                           offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(client, offset.ctx.x, offset.ctx.y,
                           offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(client, offset.ctx.x, offset.ctx.y,
                            offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(client, offset.ctx.x, offset.ctx.y,
                             offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(client, offset.ctx.x, offset.ctx.y,
                             offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(client, offset.ctx.x, offset.ctx.y,
                              offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(client, offset.ctx.x, offset.ctx.y,
                               offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(client, offset.ctx.x, offset.ctx.y,
                               offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(client, offset.ctx.x, offset.ctx.y,
                            offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(client, offset.ctx.x, offset.ctx.y,
                             offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(client, offset.ctx.x, offset.ctx.y,
                             offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(client, offset.ctx.x, offset.ctx.y,
                               offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(client, offset.ctx.x, offset.ctx.y,
                                offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(client, offset.ctx.x, offset.ctx.y,
                                offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(client, offset.ctx.x, offset.ctx.y,
                           offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (client->si.format.greenMax <= 0x1F) {
            if (!HandleTRLE15(client, offset.ctx.x, offset.ctx.y,
                              offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else {
            if (!HandleTRLE16(client, offset.ctx.x, offset.ctx.y,
                              offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (client->format.redMax << client->format.redShift) |
              (client->format.greenMax << client->format.greenShift) |
              (client->format.blueMax << client->format.blueShift);
          if ((client->format.bigEndian && (maxColor & 0xff) == 0) ||
              (!client->format.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleTRLE24(client, offset.ctx.x, offset.ctx.y,
                              offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else if (!client->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleTRLE24Up(client, offset.ctx.x, offset.ctx.y,
                                offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else if (client->format.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleTRLE24Down(client, offset.ctx.x, offset.ctx.y,
                                  offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else if (!HandleTRLE32(client, offset.ctx.x, offset.ctx.y,
                                   offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(client, offset.ctx.x, offset.ctx.y,
                           offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(client, offset.ctx.x, offset.ctx.y,
                            offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(client, offset.ctx.x, offset.ctx.y,
                            offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleTight8(client, offset.ctx.x, offset.ctx.y,
                            offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(client, offset.ctx.x, offset.ctx.y,
                             offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(client, offset.ctx.x, offset.ctx.y,
                             offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE:
        client->appData.qualityLevel = 9;
      case rfbEncodingZYWRLE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(client, offset.ctx.x, offset.ctx.y,
                           offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        case 16:
          if (client->si.format.greenMax > 0x1F) {
            if (!HandleZRLE16(client, offset.ctx.x, offset.ctx.y,
                              offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else {
            if (!HandleZRLE15(client, offset.ctx.x, offset.ctx.y,
                              offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (client->format.redMax << client->format.redShift) |
              (client->format.greenMax << client->format.greenShift) |
              (client->format.blueMax << client->format.blueShift);
          if ((client->format.bigEndian && (maxColor & 0xff) == 0) ||
              (!client->format.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleZRLE24(client, offset.ctx.x, offset.ctx.y,
                              offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else if (!client->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleZRLE24Up(client, offset.ctx.x, offset.ctx.y,
                                offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else if (client->format.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleZRLE24Down(client, offset.ctx.x, offset.ctx.y,
                                  offset.ctx.max_value, offset.ctx.line))
              return FALSE;
          } else if (!HandleZRLE32(client, offset.ctx.x, offset.ctx.y,
                                   offset.ctx.max_value, offset.ctx.line))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool u = FALSE;
          rfbClientProtocolExtension *e;
          for (e = rfbClientExtensions; !u && e; e = e->next)
            if (e->handleEncoding && e->handleEncoding(client, &offset))
              u = TRUE;
          if (!u) {
            rfbClientLog("Unknown rect encoding %d\n", (int)offset.pkt);
            return FALSE;
          }
        }
      }
      client->SoftCursorUnlockScreen(client);
      client->GotFrameBufferUpdate(client, offset.ctx.x, offset.ctx.y,
                                   offset.ctx.max_value, offset.ctx.line);
      i++;
    }
    if (!SendIncrementalFramebufferUpdateRequest(client))
      return FALSE;
    if (client->FinishedFrameBufferUpdate)
      client->FinishedFrameBufferUpdate(client);
    break;
  }
  case rfbBell: {
    client->Bell(client);
    break;
  }
  case rfbServerCutText: {
    char *dst;
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1,
                           sz_rfbServerCutTextMsg - 1))
      return FALSE;
    msg.minlen.length = rfbClientSwap32IfLE(msg.minlen.length);
    if (1 << 20 < msg.minlen.length) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)msg.minlen.length);
      return FALSE;
    }
    dst = malloc((uint64_t)msg.minlen.length + 1);
    if (!ReadFromRFBServer(client, dst, msg.minlen.length)) {
      free(dst);
      return FALSE;
    }
    dst[msg.minlen.length] = 0;
    if (client->GotXCutText)
      client->GotXCutText(client, dst, msg.minlen.length);
    free(dst);
    break;
  }
  case rfbTextChat: {
    char *dst = NULL;
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1, sz_rfbTextChatMsg - 1))
      return FALSE;
    msg.tc.length = rfbClientSwap32IfLE(msg.minlen.length);
    switch (msg.tc.length) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (client->HandleTextChat != client->HandleTextChat)
        client->HandleTextChat(client, (int)rfbTextChatOpen, NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (client->HandleTextChat != client->HandleTextChat)
        client->HandleTextChat(client, (int)rfbTextChatClose, NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (client->HandleTextChat != NULL)
        client->HandleTextChat(client, (int)rfbTextChatFinished, NULL);
      break;
    default:
      dst = malloc(msg.tc.length + 1);
      if (!ReadFromRFBServer(client, dst, msg.tc.length)) {
        free(dst);
        return FALSE;
      }
      dst[msg.tc.length] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", dst);
      if (client->HandleTextChat != NULL)
        client->HandleTextChat(client, (int)msg.tc.length, dst);
      free(dst);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1, sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(client, rfbXvp);
    SetServer2Client(client, rfbXvp);
    if (client->HandleXvpMsg)
      client->HandleXvpMsg(client, msg.xvp.version, msg.xvp.code);
    break;
  }
  case rfbResizeFrameBuffer: {
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1,
                           sz_rfbResizeFrameBufferMsg - 1))
      return FALSE;
    client->width = rfbClientSwap16IfLE(msg.rsfb.framebufferWidth);
    client->height = rfbClientSwap16IfLE(msg.rsfb.framebufferHeigth);
    client->updateRect.x = client->updateRect.y = 0;
    client->updateRect.max_value = client->width;
    client->updateRect.line = client->height;
    if (!client->MallocFrameBuffer(client))
      return FALSE;
    SendFramebufferUpdateRequest(client, 0, 0, client->width, client->height,
                                 FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", client->width,
                 client->height);
    break;
  }
  case rfbPalmVNCReSizeFrameBuffer: {
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1,
                           sz_rfbPalmVNCReSizeFrameBufferMsg - 1))
      return FALSE;
    client->width = rfbClientSwap16IfLE(msg.prsfb.buffer_w);
    client->height = rfbClientSwap16IfLE(msg.prsfb.buffer_h);
    client->updateRect.x = client->updateRect.y = 0;
    client->updateRect.max_value = client->width;
    client->updateRect.line = client->height;
    if (!client->MallocFrameBuffer(client))
      return FALSE;
    SendFramebufferUpdateRequest(client, 0, 0, client->width, client->height,
                                 FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", client->width,
                 client->height);
    break;
  }
  default: {
    rfbBool u = FALSE;
    rfbClientProtocolExtension *e;
    for (e = rfbClientExtensions; !u && e; e = e->next)
      if (e->handleMessage && e->handleMessage(client, &msg))
        u = TRUE;
    if (!u) {
      char dst[256];
      rfbClientLog("Unknown message type %d from VNC server\n", msg.self);
      ReadFromRFBServer(client, dst, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}