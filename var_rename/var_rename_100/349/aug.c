HandleRFBServerMessage(rfbClient *ret) {
  rfbServerToClientMsg rlvlno;
  if (ret->serverPort == -1)
    ret->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(ret, (char *)&rlvlno, 1))
    return FALSE;
  switch (rlvlno.errno) {
  case rfbSetColourMapEntries: { /* TODO:
int i;
uint16_t rgb[3];
XColor xc;

if (!ReadFromRFBServer(client, ((char *)&msg) + 1,
sz_rfbSetColourMapEntriesMsg - 1))
return FALSE;

msg.scme.firstColour = rfbClientSwap16IfLE(msg.scme.firstColour);
msg.scme.nColours = rfbClientSwap16IfLE(msg.scme.nColours);

for (i = 0; i < msg.scme.nColours; i++) {
if (!ReadFromRFBServer(client, (char *)rgb, 6))
return FALSE;
xc.pixel = msg.scme.firstColour + i;
xc.red = rfbClientSwap16IfLE(rgb[0]);
xc.green = rfbClientSwap16IfLE(rgb[1]);
xc.blue = rfbClientSwap16IfLE(rgb[2]);
xc.flags = DoRed|DoGreen|DoBlue;
XStoreColor(dpy, cmap, &xc);
}
*/
    break;
  }
  case rfbFramebufferUpdate: {
    rfbFramebufferUpdateRectHeader p;
    int linesToRead;
    int bytesPerLine;
    int quantum;
    if (!ReadFromRFBServer(ret, ((char *)&rlvlno.images) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    rlvlno.images.nRects = rfbClientSwap16IfLE(rlvlno.images.nRects);
    for (quantum = 0; quantum < rlvlno.images.nRects; quantum++) {
      if (!ReadFromRFBServer(ret, (char *)&p,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      p.g = rfbClientSwap32IfLE(p.g);
      if (p.g == rfbEncodingLastRect)
        break;
      p.prog.__user = rfbClientSwap16IfLE(p.prog.__user);
      p.prog.opt = rfbClientSwap16IfLE(p.prog.opt);
      p.prog.type = rfbClientSwap16IfLE(p.prog.type);
      p.prog.sdb_parent = rfbClientSwap16IfLE(p.prog.sdb_parent);
      if (p.g == rfbEncodingXCursor || p.g == rfbEncodingRichCursor) {
        if (!HandleCursorShape(ret, p.prog.__user, p.prog.opt, p.prog.type,
                               p.prog.sdb_parent, p.g)) {
          return FALSE;
        }
        continue;
      }
      if (p.g == rfbEncodingPointerPos) {
        if (!ret->HandleCursorPos(ret, p.prog.__user, p.prog.opt)) {
          return FALSE;
        }
        continue;
      }
      if (p.g == rfbEncodingKeyboardLedState) { /* OK! We have received a
                                                   keyboard state message!!! */
        ret->KeyboardLedStateEnabled = 1;
        if (ret->HandleKeyboardLedState != NULL)
          ret->HandleKeyboardLedState(ret, p.prog.__user,
                                      0); /* stash it for the future */
        ret->CurrentKeyboardLedState = p.prog.__user;
        continue;
      }
      if (p.g == rfbEncodingNewFBSize) {
        ret->width = p.prog.type;
        ret->height = p.prog.sdb_parent;
        ret->updateRect.__user = ret->updateRect.opt = 0;
        ret->updateRect.type = ret->width;
        ret->updateRect.sdb_parent = ret->height;
        if (!ret->MallocFrameBuffer(ret))
          return FALSE;
        SendFramebufferUpdateRequest(ret, 0, 0, p.prog.type, p.prog.sdb_parent,
                                     FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n", p.prog.type,
                     p.prog.sdb_parent);
        continue;
      } /* rect.r.w=byte count */
      if (p.g == rfbEncodingSupportedMessages) {
        int photometric;
        if (!ReadFromRFBServer(ret, (char *)&ret->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE ; /* msgs is two sets of bit flags of supported messages client2server[] and server2client[] */ /* currently ignored by this library */
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (photometric = 0; photometric < 32; photometric += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       photometric,
                       ret->supportedMessages.client2server[photometric],
                       ret->supportedMessages.client2server[photometric + 1],
                       ret->supportedMessages.client2server[photometric + 2],
                       ret->supportedMessages.client2server[photometric + 3],
                       ret->supportedMessages.client2server[photometric + 4],
                       ret->supportedMessages.client2server[photometric + 5],
                       ret->supportedMessages.client2server[photometric + 6],
                       ret->supportedMessages.client2server[photometric + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        for (photometric = 0; photometric < 32; photometric += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       photometric,
                       ret->supportedMessages.server2client[photometric],
                       ret->supportedMessages.server2client[photometric + 1],
                       ret->supportedMessages.server2client[photometric + 2],
                       ret->supportedMessages.server2client[photometric + 3],
                       ret->supportedMessages.server2client[photometric + 4],
                       ret->supportedMessages.server2client[photometric + 5],
                       ret->supportedMessages.server2client[photometric + 6],
                       ret->supportedMessages.server2client[photometric + 7]);
        continue;
      } /* rect.r.w=byte count, rect.r.h=# of encodings */
      if (p.g == rfbEncodingSupportedEncodings) {
        char *input;
        input = malloc(p.prog.type);
        if (!ReadFromRFBServer(ret, input, p.prog.type)) {
          free(input);
          return FALSE;
        } /* buffer now contains rect.r.h # of uint32_t encodings that the server supports */ /* currently ignored by this library */
        free(input);
        continue;
      } /* rect.r.w=byte count */
      if (p.g == rfbEncodingServerIdentity) {
        char *input;
        input = malloc(p.prog.type + 1);
        if (!ReadFromRFBServer(ret, input, p.prog.type)) {
          free(input);
          return FALSE;
        }
        input[p.prog.type] = 0; /* null terminate, just in case */
        rfbClientLog("Connected to Server \"%s\"\n", input);
        free(input);
        continue;
      } /* rfbEncodingUltraZip is a collection of subrects.   x = # of subrects,
           and h is always 0 */
      if (p.g != rfbEncodingUltraZip) {
        if ((p.prog.__user + p.prog.type > ret->width) ||
            (p.prog.opt + p.prog.sdb_parent > ret->height)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n", p.prog.type,
                       p.prog.sdb_parent, p.prog.__user, p.prog.opt);
          return FALSE;
        } /* UltraVNC with scaling, will send rectangles with a zero W or H
*
if ((rect.encoding != rfbEncodingTight) &&
(rect.r.h * rect.r.w == 0))
{
rfbClientLog("Zero size rect - ignoring (encoding=%d (0x%08x) %dx, %dy, %dw,
%dh)\n", rect.encoding, rect.encoding, rect.r.x, rect.r.y, rect.r.w, rect.r.h);
continue;
}
*/        /* If RichCursor encoding is used, we should prevent collisions
          between framebuffer updates and cursor drawing operations. */
        ret->SoftCursorLockArea(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                p.prog.sdb_parent);
      }
      switch (p.g) {
      case rfbEncodingRaw: {
        int opt = p.prog.opt, sdb_parent = p.prog.sdb_parent;
        bytesPerLine = p . prog . type * ret -> request . bitsPerPixel / 8 ; /* RealVNC 4.x-5.x on OSX can induce bytesPerLine==0, 
	   usually during GPU accel. */ /* Regardless of cause, do not divide by zero. */
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && sdb_parent > 0) {
          if (linesToRead > sdb_parent)
            linesToRead = sdb_parent;
          if (!ReadFromRFBServer(ret, ret->input, bytesPerLine * linesToRead))
            return FALSE;
          ret->GotBitmap(ret, (uint8_t *)ret->input, p.prog.__user, opt,
                         p.prog.type, linesToRead);
          sdb_parent -= linesToRead;
          opt += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect sequence;
        if (!ReadFromRFBServer(ret, (char *)&sequence, sz_rfbCopyRect))
          return FALSE;
        sequence.srcX = rfbClientSwap16IfLE(sequence.srcX);
        sequence.srcY = rfbClientSwap16IfLE(sequence.srcY); /* If RichCursor
encoding is used, we should extend our "cursor lock area" (previously set to
destination rectangle) to the source rectangle as well. */
        ret->SoftCursorLockArea(ret, sequence.srcX, sequence.srcY, p.prog.type,
                                p.prog.sdb_parent);
        ret->GotCopyRect(ret, sequence.srcX, sequence.srcY, p.prog.type,
                         p.prog.sdb_parent, p.prog.__user, p.prog.opt);
        break;
      }
      case rfbEncodingRRE: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                          p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                           p.prog.sdb_parent))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                           p.prog.sdb_parent))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                            p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                             p.prog.sdb_parent))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                             p.prog.sdb_parent))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                              p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                               p.prog.sdb_parent))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                               p.prog.sdb_parent))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                            p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                             p.prog.sdb_parent))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                             p.prog.sdb_parent))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                               p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                p.prog.sdb_parent))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                p.prog.sdb_parent))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                           p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (ret->si.request.greenMax > 0x1F) {
            if (!HandleTRLE16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                              p.prog.sdb_parent))
              return FALSE;
          } else {
            if (!HandleTRLE15(ret, p.prog.__user, p.prog.opt, p.prog.type,
                              p.prog.sdb_parent))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (ret->request.redMax << ret->request.redShift) |
              (ret->request.greenMax << ret->request.greenShift) |
              (ret->request.blueMax << ret->request.blueShift);
          if ((ret->request.bigEndian && (maxColor & 0xff) == 0) ||
              (!ret->request.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleTRLE24(ret, p.prog.__user, p.prog.opt, p.prog.type,
                              p.prog.sdb_parent))
              return FALSE;
          } else if (!ret->request.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleTRLE24Up(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                p.prog.sdb_parent))
              return FALSE;
          } else if (ret->request.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleTRLE24Down(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                  p.prog.sdb_parent))
              return FALSE;
          } else if (!HandleTRLE32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                   p.prog.sdb_parent))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                           p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                            p.prog.sdb_parent))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                            p.prog.sdb_parent))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleTight8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                            p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                             p.prog.sdb_parent))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                             p.prog.sdb_parent))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE: /* Fail safe for ZYWRLE unsupport VNC server.
                                    */
        ret->appData.qualityLevel = 9; /* fall through */
      case rfbEncodingZYWRLE: {
        switch (ret->request.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(ret, p.prog.__user, p.prog.opt, p.prog.type,
                           p.prog.sdb_parent))
            return FALSE;
          break;
        case 16:
          if (ret->si.request.greenMax > 0x1F) {
            if (!HandleZRLE16(ret, p.prog.__user, p.prog.opt, p.prog.type,
                              p.prog.sdb_parent))
              return FALSE;
          } else {
            if (!HandleZRLE15(ret, p.prog.__user, p.prog.opt, p.prog.type,
                              p.prog.sdb_parent))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (ret->request.redMax << ret->request.redShift) |
              (ret->request.greenMax << ret->request.greenShift) |
              (ret->request.blueMax << ret->request.blueShift);
          if ((ret->request.bigEndian && (maxColor & 0xff) == 0) ||
              (!ret->request.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleZRLE24(ret, p.prog.__user, p.prog.opt, p.prog.type,
                              p.prog.sdb_parent))
              return FALSE;
          } else if (!ret->request.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleZRLE24Up(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                p.prog.sdb_parent))
              return FALSE;
          } else if (ret->request.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleZRLE24Down(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                  p.prog.sdb_parent))
              return FALSE;
          } else if (!HandleZRLE32(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                   p.prog.sdb_parent))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool src = FALSE;
          rfbClientProtocolExtension *off;
          for (off = rfbClientExtensions; !src && off; off = off->next)
            if (off->handleEncoding && off->handleEncoding(ret, &p))
              src = TRUE;
          if (!src) {
            rfbClientLog("Unknown rect encoding %d\n", (int)p.g);
            return FALSE;
          }
        }
      } /* Now we may discard "soft cursor locks". */
      ret->SoftCursorUnlockScreen(ret);
      ret->GotFrameBufferUpdate(ret, p.prog.__user, p.prog.opt, p.prog.type,
                                p.prog.sdb_parent);
    }
    if (!SendIncrementalFramebufferUpdateRequest(ret))
      return FALSE;
    if (ret->FinishedFrameBufferUpdate)
      ret->FinishedFrameBufferUpdate(ret);
    break;
  }
  case rfbBell: {
    ret->Bell(ret);
    break;
  }
  case rfbServerCutText: {
    char *input;
    if (!ReadFromRFBServer(ret, ((char *)&rlvlno) + 1,
                           sz_rfbServerCutTextMsg - 1))
      return FALSE;
    rlvlno.cp.avpkt = rfbClientSwap32IfLE(rlvlno.cp.avpkt);
    if (rlvlno.cp.avpkt > 1 << 20) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)rlvlno.cp.avpkt);
      return FALSE;
    }
    input = malloc((uint64_t)rlvlno.cp.avpkt + 1);
    if (!ReadFromRFBServer(ret, input, rlvlno.cp.avpkt)) {
      free(input);
      return FALSE;
    }
    input[rlvlno.cp.avpkt] = 0;
    if (ret->GotXCutText)
      ret->GotXCutText(ret, input, rlvlno.cp.avpkt);
    free(input);
    break;
  }
  case rfbTextChat: {
    char *input = NULL;
    if (!ReadFromRFBServer(ret, ((char *)&rlvlno) + 1, sz_rfbTextChatMsg - 1))
      return FALSE;
    rlvlno.size_t.avpkt = rfbClientSwap32IfLE(rlvlno.cp.avpkt);
    switch (rlvlno.size_t.avpkt) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (ret->HandleTextChat != NULL)
        ret->HandleTextChat(ret, (int)rfbTextChatOpen, NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (ret->HandleTextChat != NULL)
        ret->HandleTextChat(ret, (int)rfbTextChatClose, NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (ret->HandleTextChat != NULL)
        ret->HandleTextChat(ret, (int)rfbTextChatFinished, NULL);
      break;
    default:
      input = malloc(rlvlno.size_t.avpkt + 1);
      if (!ReadFromRFBServer(ret, input, rlvlno.size_t.avpkt)) {
        free(input);
        return FALSE;
      } /* Null Terminate <just in case> */
      input[rlvlno.size_t.avpkt] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", input);
      if (ret->HandleTextChat != NULL)
        ret->HandleTextChat(ret, (int)rlvlno.size_t.avpkt, input);
      free(input);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(ret, ((char *)&rlvlno) + 1, sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(ret,
                     rfbXvp); /* technically, we only care what we can *send* to
                               * the server but, we set Server2Client Just in
                               * case it ever becomes useful
                               */
    SetServer2Client(ret, rfbXvp);
    if (ret->HandleXvpMsg)
      ret->HandleXvpMsg(ret, rlvlno.xvp.version, rlvlno.xvp.code);
    break;
  }
  case rfbResizeFrameBuffer: {
    if (!ReadFromRFBServer(ret, ((char *)&rlvlno) + 1,
                           sz_rfbResizeFrameBufferMsg - 1))
      return FALSE;
    ret->width = rfbClientSwap16IfLE(rlvlno.rsfb.framebufferWidth);
    ret->height = rfbClientSwap16IfLE(rlvlno.rsfb.framebufferHeigth);
    ret->updateRect.__user = ret->updateRect.opt = 0;
    ret->updateRect.type = ret->width;
    ret->updateRect.sdb_parent = ret->height;
    if (!ret->MallocFrameBuffer(ret))
      return FALSE;
    SendFramebufferUpdateRequest(ret, 0, 0, ret->width, ret->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", ret->width, ret->height);
    break;
  }
  case rfbPalmVNCReSizeFrameBuffer: {
    if (!ReadFromRFBServer(ret, ((char *)&rlvlno) + 1,
                           sz_rfbPalmVNCReSizeFrameBufferMsg - 1))
      return FALSE;
    ret->width = rfbClientSwap16IfLE(rlvlno.prsfb.buffer_w);
    ret->height = rfbClientSwap16IfLE(rlvlno.prsfb.buffer_h);
    ret->updateRect.__user = ret->updateRect.opt = 0;
    ret->updateRect.type = ret->width;
    ret->updateRect.sdb_parent = ret->height;
    if (!ret->MallocFrameBuffer(ret))
      return FALSE;
    SendFramebufferUpdateRequest(ret, 0, 0, ret->width, ret->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", ret->width, ret->height);
    break;
  }
  default: {
    rfbBool src = FALSE;
    rfbClientProtocolExtension *off;
    for (off = rfbClientExtensions; !src && off; off = off->next)
      if (off->handleMessage && off->handleMessage(ret, &rlvlno))
        src = TRUE;
    if (!src) {
      char input[256];
      rfbClientLog("Unknown message type %d from VNC server\n", rlvlno.errno);
      ReadFromRFBServer(ret, input, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}