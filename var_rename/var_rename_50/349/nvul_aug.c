HandleRFBServerMessage(rfbClient *offsets) {
  rfbServerToClientMsg msg;
  if (offsets->serverPort == -1)
    offsets->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(offsets, (char *)&msg, 1))
    return FALSE;
  switch (msg.type) {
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
    rfbFramebufferUpdateRectHeader nr_pages;
    int linesToRead;
    int bytesPerLine;
    int i;
    if (!ReadFromRFBServer(offsets, ((char *)&msg.fu) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    msg.fu.nRects = rfbClientSwap16IfLE(msg.fu.nRects);
    for (i = 0; i < msg.fu.nRects; i++) {
      if (!ReadFromRFBServer(offsets, (char *)&nr_pages,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      nr_pages.sgnd = rfbClientSwap32IfLE(nr_pages.sgnd);
      if (nr_pages.sgnd == rfbEncodingLastRect)
        break;
      nr_pages.r.rsp_iov = rfbClientSwap16IfLE(nr_pages.r.rsp_iov);
      nr_pages.r.quantum_info = rfbClientSwap16IfLE(nr_pages.r.quantum_info);
      nr_pages.r.w = rfbClientSwap16IfLE(nr_pages.r.w);
      nr_pages.r.h = rfbClientSwap16IfLE(nr_pages.r.h);
      if (nr_pages.sgnd == rfbEncodingXCursor ||
          nr_pages.sgnd == rfbEncodingRichCursor) {
        if (!HandleCursorShape(offsets, nr_pages.r.rsp_iov,
                               nr_pages.r.quantum_info, nr_pages.r.w,
                               nr_pages.r.h, nr_pages.sgnd)) {
          return FALSE;
        }
        continue;
      }
      if (nr_pages.sgnd == rfbEncodingPointerPos) {
        if (!offsets->HandleCursorPos(offsets, nr_pages.r.rsp_iov,
                                      nr_pages.r.quantum_info)) {
          return FALSE;
        }
        continue;
      }
      if (nr_pages.sgnd ==
          rfbEncodingKeyboardLedState) { /* OK! We have received a keyboard
                                            state message!!! */
        offsets->KeyboardLedStateEnabled = 1;
        if (offsets->HandleKeyboardLedState != NULL)
          offsets->HandleKeyboardLedState(offsets, nr_pages.r.rsp_iov,
                                          0); /* stash it for the future */
        offsets->CurrentKeyboardLedState = nr_pages.r.rsp_iov;
        continue;
      }
      if (nr_pages.sgnd == rfbEncodingNewFBSize) {
        offsets->width = nr_pages.r.w;
        offsets->height = nr_pages.r.h;
        offsets->updateRect.rsp_iov = offsets->updateRect.quantum_info = 0;
        offsets->updateRect.w = offsets->width;
        offsets->updateRect.h = offsets->height;
        if (!offsets->MallocFrameBuffer(offsets))
          return FALSE;
        SendFramebufferUpdateRequest(offsets, 0, 0, nr_pages.r.w, nr_pages.r.h,
                                     FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n", nr_pages.r.w,
                     nr_pages.r.h);
        continue;
      } /* rect.r.w=byte count */
      if (nr_pages.sgnd == rfbEncodingSupportedMessages) {
        int vstart;
        if (!ReadFromRFBServer(offsets, (char *)&offsets->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE ; /* msgs is two sets of bit flags of supported messages client2server[] and server2client[] */ /* currently ignored by this library */
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (vstart = 0; vstart < 32; vstart += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       vstart, offsets->supportedMessages.client2server[vstart],
                       offsets->supportedMessages.client2server[vstart + 1],
                       offsets->supportedMessages.client2server[vstart + 2],
                       offsets->supportedMessages.client2server[vstart + 3],
                       offsets->supportedMessages.client2server[vstart + 4],
                       offsets->supportedMessages.client2server[vstart + 5],
                       offsets->supportedMessages.client2server[vstart + 6],
                       offsets->supportedMessages.client2server[vstart + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        for (vstart = 0; vstart < 32; vstart += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       vstart, offsets->supportedMessages.server2client[vstart],
                       offsets->supportedMessages.server2client[vstart + 1],
                       offsets->supportedMessages.server2client[vstart + 2],
                       offsets->supportedMessages.server2client[vstart + 3],
                       offsets->supportedMessages.server2client[vstart + 4],
                       offsets->supportedMessages.server2client[vstart + 5],
                       offsets->supportedMessages.server2client[vstart + 6],
                       offsets->supportedMessages.server2client[vstart + 7]);
        continue;
      } /* rect.r.w=byte count, rect.r.h=# of encodings */
      if (nr_pages.sgnd == rfbEncodingSupportedEncodings) {
        char *context;
        context = malloc(nr_pages.r.w);
        if (!ReadFromRFBServer(offsets, context, nr_pages.r.w)) {
          free(context);
          return FALSE;
        } /* buffer now contains rect.r.h # of uint32_t encodings that the server supports */ /* currently ignored by this library */
        free(context);
        continue;
      } /* rect.r.w=byte count */
      if (nr_pages.sgnd == rfbEncodingServerIdentity) {
        char *context;
        context = malloc(nr_pages.r.w + 1);
        if (!ReadFromRFBServer(offsets, context, nr_pages.r.w)) {
          free(context);
          return FALSE;
        }
        context[nr_pages.r.w] = 0; /* null terminate, just in case */
        rfbClientLog("Connected to Server \"%s\"\n", context);
        free(context);
        continue;
      } /* rfbEncodingUltraZip is a collection of subrects.   x = # of subrects,
           and h is always 0 */
      if (nr_pages.sgnd != rfbEncodingUltraZip) {
        if ((nr_pages.r.rsp_iov + nr_pages.r.w > offsets->width) ||
            (nr_pages.r.quantum_info + nr_pages.r.h > offsets->height)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n", nr_pages.r.w,
                       nr_pages.r.h, nr_pages.r.rsp_iov,
                       nr_pages.r.quantum_info);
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
        offsets->SoftCursorLockArea(offsets, nr_pages.r.rsp_iov,
                                    nr_pages.r.quantum_info, nr_pages.r.w,
                                    nr_pages.r.h);
      }
      switch (nr_pages.sgnd) {
      case rfbEncodingRaw: {
        int quantum_info = nr_pages.r.quantum_info, h = nr_pages.r.h;
        bytesPerLine = nr_pages . r . w * offsets -> format . bitsPerPixel / 8 ; /* RealVNC 4.x-5.x on OSX can induce bytesPerLine==0, 
	   usually during GPU accel. */ /* Regardless of cause, do not divide by zero. */
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && h > 0) {
          if (linesToRead > h)
            linesToRead = h;
          if (!ReadFromRFBServer(offsets, offsets->context,
                                 bytesPerLine * linesToRead))
            return FALSE;
          offsets->GotBitmap(offsets, (uint8_t *)offsets->context,
                             nr_pages.r.rsp_iov, quantum_info, nr_pages.r.w,
                             linesToRead);
          h -= linesToRead;
          quantum_info += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect cur;
        if (!ReadFromRFBServer(offsets, (char *)&cur, sz_rfbCopyRect))
          return FALSE;
        cur.srcX = rfbClientSwap16IfLE(cur.srcX);
        cur.srcY = rfbClientSwap16IfLE(cur.srcY); /* If RichCursor encoding is
used, we should extend our "cursor lock area" (previously set to destination
rectangle) to the source rectangle as well. */
        offsets->SoftCursorLockArea(offsets, cur.srcX, cur.srcY, nr_pages.r.w,
                                    nr_pages.r.h);
        offsets->GotCopyRect(offsets, cur.srcX, cur.srcY, nr_pages.r.w,
                             nr_pages.r.h, nr_pages.r.rsp_iov,
                             nr_pages.r.quantum_info);
        break;
      }
      case rfbEncodingRRE: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(offsets, nr_pages.r.rsp_iov, nr_pages.r.quantum_info,
                          nr_pages.r.w, nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(offsets, nr_pages.r.rsp_iov, nr_pages.r.quantum_info,
                           nr_pages.r.w, nr_pages.r.h))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(offsets, nr_pages.r.rsp_iov, nr_pages.r.quantum_info,
                           nr_pages.r.w, nr_pages.r.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(offsets, nr_pages.r.rsp_iov,
                            nr_pages.r.quantum_info, nr_pages.r.w,
                            nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(offsets, nr_pages.r.rsp_iov,
                             nr_pages.r.quantum_info, nr_pages.r.w,
                             nr_pages.r.h))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(offsets, nr_pages.r.rsp_iov,
                             nr_pages.r.quantum_info, nr_pages.r.w,
                             nr_pages.r.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(offsets, nr_pages.r.rsp_iov,
                              nr_pages.r.quantum_info, nr_pages.r.w,
                              nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(offsets, nr_pages.r.rsp_iov,
                               nr_pages.r.quantum_info, nr_pages.r.w,
                               nr_pages.r.h))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(offsets, nr_pages.r.rsp_iov,
                               nr_pages.r.quantum_info, nr_pages.r.w,
                               nr_pages.r.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(offsets, nr_pages.r.rsp_iov,
                            nr_pages.r.quantum_info, nr_pages.r.w,
                            nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(offsets, nr_pages.r.rsp_iov,
                             nr_pages.r.quantum_info, nr_pages.r.w,
                             nr_pages.r.h))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(offsets, nr_pages.r.rsp_iov,
                             nr_pages.r.quantum_info, nr_pages.r.w,
                             nr_pages.r.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(offsets, nr_pages.r.rsp_iov,
                               nr_pages.r.quantum_info, nr_pages.r.w,
                               nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(offsets, nr_pages.r.rsp_iov,
                                nr_pages.r.quantum_info, nr_pages.r.w,
                                nr_pages.r.h))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(offsets, nr_pages.r.rsp_iov,
                                nr_pages.r.quantum_info, nr_pages.r.w,
                                nr_pages.r.h))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(offsets, nr_pages.r.rsp_iov, nr_pages.r.quantum_info,
                           nr_pages.r.w, nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (offsets->si.format.greenMax > 0x1F) {
            if (!HandleTRLE16(offsets, nr_pages.r.rsp_iov,
                              nr_pages.r.quantum_info, nr_pages.r.w,
                              nr_pages.r.h))
              return FALSE;
          } else {
            if (!HandleTRLE15(offsets, nr_pages.r.rsp_iov,
                              nr_pages.r.quantum_info, nr_pages.r.w,
                              nr_pages.r.h))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (offsets->format.redMax << offsets->format.redShift) |
              (offsets->format.greenMax << offsets->format.greenShift) |
              (offsets->format.blueMax << offsets->format.blueShift);
          if ((offsets->format.bigEndian && (maxColor & 0xff) == 0) ||
              (!offsets->format.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleTRLE24(offsets, nr_pages.r.rsp_iov,
                              nr_pages.r.quantum_info, nr_pages.r.w,
                              nr_pages.r.h))
              return FALSE;
          } else if (!offsets->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleTRLE24Up(offsets, nr_pages.r.rsp_iov,
                                nr_pages.r.quantum_info, nr_pages.r.w,
                                nr_pages.r.h))
              return FALSE;
          } else if (offsets->format.bigEndian &&
                     (maxColor & 0xff000000) == 0) {
            if (!HandleTRLE24Down(offsets, nr_pages.r.rsp_iov,
                                  nr_pages.r.quantum_info, nr_pages.r.w,
                                  nr_pages.r.h))
              return FALSE;
          } else if (!HandleTRLE32(offsets, nr_pages.r.rsp_iov,
                                   nr_pages.r.quantum_info, nr_pages.r.w,
                                   nr_pages.r.h))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(offsets, nr_pages.r.rsp_iov, nr_pages.r.quantum_info,
                           nr_pages.r.w, nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(offsets, nr_pages.r.rsp_iov,
                            nr_pages.r.quantum_info, nr_pages.r.w,
                            nr_pages.r.h))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(offsets, nr_pages.r.rsp_iov,
                            nr_pages.r.quantum_info, nr_pages.r.w,
                            nr_pages.r.h))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleTight8(offsets, nr_pages.r.rsp_iov,
                            nr_pages.r.quantum_info, nr_pages.r.w,
                            nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(offsets, nr_pages.r.rsp_iov,
                             nr_pages.r.quantum_info, nr_pages.r.w,
                             nr_pages.r.h))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(offsets, nr_pages.r.rsp_iov,
                             nr_pages.r.quantum_info, nr_pages.r.w,
                             nr_pages.r.h))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE: /* Fail safe for ZYWRLE unsupport VNC server.
                                    */
        offsets->appData.qualityLevel = 9; /* fall through */
      case rfbEncodingZYWRLE: {
        switch (offsets->format.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(offsets, nr_pages.r.rsp_iov, nr_pages.r.quantum_info,
                           nr_pages.r.w, nr_pages.r.h))
            return FALSE;
          break;
        case 16:
          if (offsets->si.format.greenMax > 0x1F) {
            if (!HandleZRLE16(offsets, nr_pages.r.rsp_iov,
                              nr_pages.r.quantum_info, nr_pages.r.w,
                              nr_pages.r.h))
              return FALSE;
          } else {
            if (!HandleZRLE15(offsets, nr_pages.r.rsp_iov,
                              nr_pages.r.quantum_info, nr_pages.r.w,
                              nr_pages.r.h))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor =
              (offsets->format.redMax << offsets->format.redShift) |
              (offsets->format.greenMax << offsets->format.greenShift) |
              (offsets->format.blueMax << offsets->format.blueShift);
          if ((offsets->format.bigEndian && (maxColor & 0xff) == 0) ||
              (!offsets->format.bigEndian && (maxColor & 0xff000000) == 0)) {
            if (!HandleZRLE24(offsets, nr_pages.r.rsp_iov,
                              nr_pages.r.quantum_info, nr_pages.r.w,
                              nr_pages.r.h))
              return FALSE;
          } else if (!offsets->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleZRLE24Up(offsets, nr_pages.r.rsp_iov,
                                nr_pages.r.quantum_info, nr_pages.r.w,
                                nr_pages.r.h))
              return FALSE;
          } else if (offsets->format.bigEndian &&
                     (maxColor & 0xff000000) == 0) {
            if (!HandleZRLE24Down(offsets, nr_pages.r.rsp_iov,
                                  nr_pages.r.quantum_info, nr_pages.r.w,
                                  nr_pages.r.h))
              return FALSE;
          } else if (!HandleZRLE32(offsets, nr_pages.r.rsp_iov,
                                   nr_pages.r.quantum_info, nr_pages.r.w,
                                   nr_pages.r.h))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool settings = FALSE;
          rfbClientProtocolExtension *a;
          for (a = rfbClientExtensions; !settings && a; a = a->next)
            if (a->handleEncoding && a->handleEncoding(offsets, &nr_pages))
              settings = TRUE;
          if (!settings) {
            rfbClientLog("Unknown rect encoding %d\n", (int)nr_pages.sgnd);
            return FALSE;
          }
        }
      } /* Now we may discard "soft cursor locks". */
      offsets->SoftCursorUnlockScreen(offsets);
      offsets->GotFrameBufferUpdate(offsets, nr_pages.r.rsp_iov,
                                    nr_pages.r.quantum_info, nr_pages.r.w,
                                    nr_pages.r.h);
    }
    if (!SendIncrementalFramebufferUpdateRequest(offsets))
      return FALSE;
    if (offsets->FinishedFrameBufferUpdate)
      offsets->FinishedFrameBufferUpdate(offsets);
    break;
  }
  case rfbBell: {
    offsets->Bell(offsets);
    break;
  }
  case rfbServerCutText: {
    char *context;
    if (!ReadFromRFBServer(offsets, ((char *)&msg) + 1,
                           sz_rfbServerCutTextMsg - 1))
      return FALSE;
    msg.self.length = rfbClientSwap32IfLE(msg.self.length);
    if (msg.self.length > 1 << 20) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)msg.self.length);
      return FALSE;
    }
    context = malloc(msg.self.length + 1);
    if (!ReadFromRFBServer(offsets, context, msg.self.length)) {
      free(context);
      return FALSE;
    }
    context[msg.self.length] = 0;
    if (offsets->GotXCutText)
      offsets->GotXCutText(offsets, context, msg.self.length);
    free(context);
    break;
  }
  case rfbTextChat: {
    char *context = NULL;
    if (!ReadFromRFBServer(offsets, ((char *)&msg) + 1, sz_rfbTextChatMsg - 1))
      return FALSE;
    msg.tc.length = rfbClientSwap32IfLE(msg.self.length);
    switch (msg.tc.length) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (offsets->HandleTextChat != NULL)
        offsets->HandleTextChat(offsets, (int)rfbTextChatOpen, NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (offsets->HandleTextChat != NULL)
        offsets->HandleTextChat(offsets, (int)rfbTextChatClose, NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (offsets->HandleTextChat != NULL)
        offsets->HandleTextChat(offsets, (int)rfbTextChatFinished, NULL);
      break;
    default:
      context = malloc(msg.tc.length + 1);
      if (!ReadFromRFBServer(offsets, context, msg.tc.length)) {
        free(context);
        return FALSE;
      } /* Null Terminate <just in case> */
      context[msg.tc.length] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", context);
      if (offsets->HandleTextChat != NULL)
        offsets->HandleTextChat(offsets, (int)msg.tc.length, context);
      free(context);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(offsets, ((char *)&msg) + 1, sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(offsets,
                     rfbXvp); /* technically, we only care what we can *send* to
                               * the server but, we set Server2Client Just in
                               * case it ever becomes useful
                               */
    SetServer2Client(offsets, rfbXvp);
    if (offsets->HandleXvpMsg)
      offsets->HandleXvpMsg(offsets, msg.xvp.version, msg.xvp.code);
    break;
  }
  case rfbResizeFrameBuffer: {
    if (!ReadFromRFBServer(offsets, ((char *)&msg) + 1,
                           sz_rfbResizeFrameBufferMsg - 1))
      return FALSE;
    offsets->width = rfbClientSwap16IfLE(msg.rsfb.framebufferWidth);
    offsets->height = rfbClientSwap16IfLE(msg.rsfb.framebufferHeigth);
    offsets->updateRect.rsp_iov = offsets->updateRect.quantum_info = 0;
    offsets->updateRect.w = offsets->width;
    offsets->updateRect.h = offsets->height;
    if (!offsets->MallocFrameBuffer(offsets))
      return FALSE;
    SendFramebufferUpdateRequest(offsets, 0, 0, offsets->width, offsets->height,
                                 FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", offsets->width,
                 offsets->height);
    break;
  }
  case rfbPalmVNCReSizeFrameBuffer: {
    if (!ReadFromRFBServer(offsets, ((char *)&msg) + 1,
                           sz_rfbPalmVNCReSizeFrameBufferMsg - 1))
      return FALSE;
    offsets->width = rfbClientSwap16IfLE(msg.prsfb.buffer_w);
    offsets->height = rfbClientSwap16IfLE(msg.prsfb.buffer_h);
    offsets->updateRect.rsp_iov = offsets->updateRect.quantum_info = 0;
    offsets->updateRect.w = offsets->width;
    offsets->updateRect.h = offsets->height;
    if (!offsets->MallocFrameBuffer(offsets))
      return FALSE;
    SendFramebufferUpdateRequest(offsets, 0, 0, offsets->width, offsets->height,
                                 FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", offsets->width,
                 offsets->height);
    break;
  }
  default: {
    rfbBool settings = FALSE;
    rfbClientProtocolExtension *a;
    for (a = rfbClientExtensions; !settings && a; a = a->next)
      if (a->handleMessage && a->handleMessage(offsets, &msg))
        settings = TRUE;
    if (!settings) {
      char context[256];
      rfbClientLog("Unknown message type %d from VNC server\n", msg.type);
      ReadFromRFBServer(offsets, context, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}