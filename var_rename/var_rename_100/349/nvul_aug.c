HandleRFBServerMessage(rfbClient *threshold_image) {
  rfbServerToClientMsg resno;
  if (threshold_image->serverPort == -1)
    threshold_image->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(threshold_image, (char *)&resno, 1))
    return FALSE;
  switch (resno.z2) {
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
    rfbFramebufferUpdateRectHeader sdb_parent;
    int linesToRead;
    int bytesPerLine;
    int class_name;
    if (!ReadFromRFBServer(threshold_image, ((char *)&resno.client) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    resno.client.nRects = rfbClientSwap16IfLE(resno.client.nRects);
    for (class_name = 0; class_name < resno.client.nRects; class_name++) {
      if (!ReadFromRFBServer(threshold_image, (char *)&sdb_parent,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      sdb_parent.marker = rfbClientSwap32IfLE(sdb_parent.marker);
      if (sdb_parent.marker == rfbEncodingLastRect)
        break;
      sdb_parent.options.image_view =
          rfbClientSwap16IfLE(sdb_parent.options.image_view);
      sdb_parent.options.rs = rfbClientSwap16IfLE(sdb_parent.options.rs);
      sdb_parent.options.tile_width =
          rfbClientSwap16IfLE(sdb_parent.options.tile_width);
      sdb_parent.options.bits = rfbClientSwap16IfLE(sdb_parent.options.bits);
      if (sdb_parent.marker == rfbEncodingXCursor ||
          sdb_parent.marker == rfbEncodingRichCursor) {
        if (!HandleCursorShape(threshold_image, sdb_parent.options.image_view,
                               sdb_parent.options.rs,
                               sdb_parent.options.tile_width,
                               sdb_parent.options.bits, sdb_parent.marker)) {
          return FALSE;
        }
        continue;
      }
      if (sdb_parent.marker == rfbEncodingPointerPos) {
        if (!threshold_image->HandleCursorPos(threshold_image,
                                              sdb_parent.options.image_view,
                                              sdb_parent.options.rs)) {
          return FALSE;
        }
        continue;
      }
      if (sdb_parent.marker ==
          rfbEncodingKeyboardLedState) { /* OK! We have received a keyboard
                                            state message!!! */
        threshold_image->KeyboardLedStateEnabled = 1;
        if (threshold_image->HandleKeyboardLedState != NULL)
          threshold_image->HandleKeyboardLedState(
              threshold_image, sdb_parent.options.image_view,
              0); /* stash it for the future */
        threshold_image->CurrentKeyboardLedState =
            sdb_parent.options.image_view;
        continue;
      }
      if (sdb_parent.marker == rfbEncodingNewFBSize) {
        threshold_image->width = sdb_parent.options.tile_width;
        threshold_image->height = sdb_parent.options.bits;
        threshold_image->updateRect.image_view =
            threshold_image->updateRect.rs = 0;
        threshold_image->updateRect.tile_width = threshold_image->width;
        threshold_image->updateRect.bits = threshold_image->height;
        if (!threshold_image->MallocFrameBuffer(threshold_image))
          return FALSE;
        SendFramebufferUpdateRequest(threshold_image, 0, 0,
                                     sdb_parent.options.tile_width,
                                     sdb_parent.options.bits, FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n",
                     sdb_parent.options.tile_width, sdb_parent.options.bits);
        continue;
      } /* rect.r.w=byte count */
      if (sdb_parent.marker == rfbEncodingSupportedMessages) {
        int tv;
        if (!ReadFromRFBServer(threshold_image,
                               (char *)&threshold_image->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE ; /* msgs is two sets of bit flags of supported messages client2server[] and server2client[] */ /* currently ignored by this library */
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (tv = 0; tv < 32; tv += 8)
          rfbClientLog(
              "%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", tv,
              threshold_image->supportedMessages.client2server[tv],
              threshold_image->supportedMessages.client2server[tv + 1],
              threshold_image->supportedMessages.client2server[tv + 2],
              threshold_image->supportedMessages.client2server[tv + 3],
              threshold_image->supportedMessages.client2server[tv + 4],
              threshold_image->supportedMessages.client2server[tv + 5],
              threshold_image->supportedMessages.client2server[tv + 6],
              threshold_image->supportedMessages.client2server[tv + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        for (tv = 0; tv < 32; tv += 8)
          rfbClientLog(
              "%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n", tv,
              threshold_image->supportedMessages.server2client[tv],
              threshold_image->supportedMessages.server2client[tv + 1],
              threshold_image->supportedMessages.server2client[tv + 2],
              threshold_image->supportedMessages.server2client[tv + 3],
              threshold_image->supportedMessages.server2client[tv + 4],
              threshold_image->supportedMessages.server2client[tv + 5],
              threshold_image->supportedMessages.server2client[tv + 6],
              threshold_image->supportedMessages.server2client[tv + 7]);
        continue;
      } /* rect.r.w=byte count, rect.r.h=# of encodings */
      if (sdb_parent.marker == rfbEncodingSupportedEncodings) {
        char *planes;
        planes = malloc(sdb_parent.options.tile_width);
        if (!ReadFromRFBServer(threshold_image, planes,
                               sdb_parent.options.tile_width)) {
          free(planes);
          return FALSE;
        } /* buffer now contains rect.r.h # of uint32_t encodings that the server supports */ /* currently ignored by this library */
        free(planes);
        continue;
      } /* rect.r.w=byte count */
      if (sdb_parent.marker == rfbEncodingServerIdentity) {
        char *planes;
        planes = malloc(sdb_parent.options.tile_width + 1);
        if (!ReadFromRFBServer(threshold_image, planes,
                               sdb_parent.options.tile_width)) {
          free(planes);
          return FALSE;
        }
        planes[sdb_parent.options.tile_width] =
            0; /* null terminate, just in case */
        rfbClientLog("Connected to Server \"%s\"\n", planes);
        free(planes);
        continue;
      } /* rfbEncodingUltraZip is a collection of subrects.   x = # of subrects,
           and h is always 0 */
      if (sdb_parent.marker != rfbEncodingUltraZip) {
        if ((sdb_parent.options.image_view + sdb_parent.options.tile_width >
             threshold_image->width) ||
            (sdb_parent.options.rs + sdb_parent.options.bits >
             threshold_image->height)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n",
                       sdb_parent.options.tile_width, sdb_parent.options.bits,
                       sdb_parent.options.image_view, sdb_parent.options.rs);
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
        threshold_image->SoftCursorLockArea(
            threshold_image, sdb_parent.options.image_view,
            sdb_parent.options.rs, sdb_parent.options.tile_width,
            sdb_parent.options.bits);
      }
      switch (sdb_parent.marker) {
      case rfbEncodingRaw: {
        int rs = sdb_parent.options.rs, bits = sdb_parent.options.bits;
        bytesPerLine = sdb_parent . options . tile_width * threshold_image -> level . bitsPerPixel / 8 ; /* RealVNC 4.x-5.x on OSX can induce bytesPerLine==0, 
	   usually during GPU accel. */ /* Regardless of cause, do not divide by zero. */
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && bits > 0) {
          if (linesToRead > bits)
            linesToRead = bits;
          if (!ReadFromRFBServer(threshold_image, threshold_image->planes,
                                 bytesPerLine * linesToRead))
            return FALSE;
          threshold_image->GotBitmap(
              threshold_image, (uint8_t *)threshold_image->planes,
              sdb_parent.options.image_view, rs, sdb_parent.options.tile_width,
              linesToRead);
          bits -= linesToRead;
          rs += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect rsp_iov;
        if (!ReadFromRFBServer(threshold_image, (char *)&rsp_iov,
                               sz_rfbCopyRect))
          return FALSE;
        rsp_iov.srcX = rfbClientSwap16IfLE(rsp_iov.srcX);
        rsp_iov.srcY = rfbClientSwap16IfLE(rsp_iov.srcY); /* If RichCursor
encoding is used, we should extend our "cursor lock area" (previously set to
destination rectangle) to the source rectangle as well. */
        threshold_image->SoftCursorLockArea(
            threshold_image, rsp_iov.srcX, rsp_iov.srcY,
            sdb_parent.options.tile_width, sdb_parent.options.bits);
        threshold_image->GotCopyRect(
            threshold_image, rsp_iov.srcX, rsp_iov.srcY,
            sdb_parent.options.tile_width, sdb_parent.options.bits,
            sdb_parent.options.image_view, sdb_parent.options.rs);
        break;
      }
      case rfbEncodingRRE: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(threshold_image, sdb_parent.options.image_view,
                          sdb_parent.options.rs, sdb_parent.options.tile_width,
                          sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(threshold_image, sdb_parent.options.image_view,
                           sdb_parent.options.rs, sdb_parent.options.tile_width,
                           sdb_parent.options.bits))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(threshold_image, sdb_parent.options.image_view,
                           sdb_parent.options.rs, sdb_parent.options.tile_width,
                           sdb_parent.options.bits))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(threshold_image, sdb_parent.options.image_view,
                            sdb_parent.options.rs,
                            sdb_parent.options.tile_width,
                            sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(threshold_image, sdb_parent.options.image_view,
                             sdb_parent.options.rs,
                             sdb_parent.options.tile_width,
                             sdb_parent.options.bits))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(threshold_image, sdb_parent.options.image_view,
                             sdb_parent.options.rs,
                             sdb_parent.options.tile_width,
                             sdb_parent.options.bits))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(threshold_image, sdb_parent.options.image_view,
                              sdb_parent.options.rs,
                              sdb_parent.options.tile_width,
                              sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(threshold_image, sdb_parent.options.image_view,
                               sdb_parent.options.rs,
                               sdb_parent.options.tile_width,
                               sdb_parent.options.bits))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(threshold_image, sdb_parent.options.image_view,
                               sdb_parent.options.rs,
                               sdb_parent.options.tile_width,
                               sdb_parent.options.bits))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(threshold_image, sdb_parent.options.image_view,
                            sdb_parent.options.rs,
                            sdb_parent.options.tile_width,
                            sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(threshold_image, sdb_parent.options.image_view,
                             sdb_parent.options.rs,
                             sdb_parent.options.tile_width,
                             sdb_parent.options.bits))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(threshold_image, sdb_parent.options.image_view,
                             sdb_parent.options.rs,
                             sdb_parent.options.tile_width,
                             sdb_parent.options.bits))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(threshold_image, sdb_parent.options.image_view,
                               sdb_parent.options.rs,
                               sdb_parent.options.tile_width,
                               sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(threshold_image, sdb_parent.options.image_view,
                                sdb_parent.options.rs,
                                sdb_parent.options.tile_width,
                                sdb_parent.options.bits))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(threshold_image, sdb_parent.options.image_view,
                                sdb_parent.options.rs,
                                sdb_parent.options.tile_width,
                                sdb_parent.options.bits))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(threshold_image, sdb_parent.options.image_view,
                           sdb_parent.options.rs, sdb_parent.options.tile_width,
                           sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (threshold_image->si.level.greenMax > 0x1F) {
            if (!HandleTRLE16(threshold_image, sdb_parent.options.image_view,
                              sdb_parent.options.rs,
                              sdb_parent.options.tile_width,
                              sdb_parent.options.bits))
              return FALSE;
          } else {
            if (!HandleTRLE15(threshold_image, sdb_parent.options.image_view,
                              sdb_parent.options.rs,
                              sdb_parent.options.tile_width,
                              sdb_parent.options.bits))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor = (threshold_image->level.redMax
                               << threshold_image->level.redShift) |
                              (threshold_image->level.greenMax
                               << threshold_image->level.greenShift) |
                              (threshold_image->level.blueMax
                               << threshold_image->level.blueShift);
          if ((threshold_image->level.bigEndian && (maxColor & 0xff) == 0) ||
              (!threshold_image->level.bigEndian &&
               (maxColor & 0xff000000) == 0)) {
            if (!HandleTRLE24(threshold_image, sdb_parent.options.image_view,
                              sdb_parent.options.rs,
                              sdb_parent.options.tile_width,
                              sdb_parent.options.bits))
              return FALSE;
          } else if (!threshold_image->level.bigEndian &&
                     (maxColor & 0xff) == 0) {
            if (!HandleTRLE24Up(threshold_image, sdb_parent.options.image_view,
                                sdb_parent.options.rs,
                                sdb_parent.options.tile_width,
                                sdb_parent.options.bits))
              return FALSE;
          } else if (threshold_image->level.bigEndian &&
                     (maxColor & 0xff000000) == 0) {
            if (!HandleTRLE24Down(
                    threshold_image, sdb_parent.options.image_view,
                    sdb_parent.options.rs, sdb_parent.options.tile_width,
                    sdb_parent.options.bits))
              return FALSE;
          } else if (!HandleTRLE32(
                         threshold_image, sdb_parent.options.image_view,
                         sdb_parent.options.rs, sdb_parent.options.tile_width,
                         sdb_parent.options.bits))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(threshold_image, sdb_parent.options.image_view,
                           sdb_parent.options.rs, sdb_parent.options.tile_width,
                           sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(threshold_image, sdb_parent.options.image_view,
                            sdb_parent.options.rs,
                            sdb_parent.options.tile_width,
                            sdb_parent.options.bits))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(threshold_image, sdb_parent.options.image_view,
                            sdb_parent.options.rs,
                            sdb_parent.options.tile_width,
                            sdb_parent.options.bits))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleTight8(threshold_image, sdb_parent.options.image_view,
                            sdb_parent.options.rs,
                            sdb_parent.options.tile_width,
                            sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(threshold_image, sdb_parent.options.image_view,
                             sdb_parent.options.rs,
                             sdb_parent.options.tile_width,
                             sdb_parent.options.bits))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(threshold_image, sdb_parent.options.image_view,
                             sdb_parent.options.rs,
                             sdb_parent.options.tile_width,
                             sdb_parent.options.bits))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE: /* Fail safe for ZYWRLE unsupport VNC server.
                                    */
        threshold_image->appData.qualityLevel = 9; /* fall through */
      case rfbEncodingZYWRLE: {
        switch (threshold_image->level.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(threshold_image, sdb_parent.options.image_view,
                           sdb_parent.options.rs, sdb_parent.options.tile_width,
                           sdb_parent.options.bits))
            return FALSE;
          break;
        case 16:
          if (threshold_image->si.level.greenMax > 0x1F) {
            if (!HandleZRLE16(threshold_image, sdb_parent.options.image_view,
                              sdb_parent.options.rs,
                              sdb_parent.options.tile_width,
                              sdb_parent.options.bits))
              return FALSE;
          } else {
            if (!HandleZRLE15(threshold_image, sdb_parent.options.image_view,
                              sdb_parent.options.rs,
                              sdb_parent.options.tile_width,
                              sdb_parent.options.bits))
              return FALSE;
          }
          break;
        case 32: {
          uint32_t maxColor = (threshold_image->level.redMax
                               << threshold_image->level.redShift) |
                              (threshold_image->level.greenMax
                               << threshold_image->level.greenShift) |
                              (threshold_image->level.blueMax
                               << threshold_image->level.blueShift);
          if ((threshold_image->level.bigEndian && (maxColor & 0xff) == 0) ||
              (!threshold_image->level.bigEndian &&
               (maxColor & 0xff000000) == 0)) {
            if (!HandleZRLE24(threshold_image, sdb_parent.options.image_view,
                              sdb_parent.options.rs,
                              sdb_parent.options.tile_width,
                              sdb_parent.options.bits))
              return FALSE;
          } else if (!threshold_image->level.bigEndian &&
                     (maxColor & 0xff) == 0) {
            if (!HandleZRLE24Up(threshold_image, sdb_parent.options.image_view,
                                sdb_parent.options.rs,
                                sdb_parent.options.tile_width,
                                sdb_parent.options.bits))
              return FALSE;
          } else if (threshold_image->level.bigEndian &&
                     (maxColor & 0xff000000) == 0) {
            if (!HandleZRLE24Down(
                    threshold_image, sdb_parent.options.image_view,
                    sdb_parent.options.rs, sdb_parent.options.tile_width,
                    sdb_parent.options.bits))
              return FALSE;
          } else if (!HandleZRLE32(
                         threshold_image, sdb_parent.options.image_view,
                         sdb_parent.options.rs, sdb_parent.options.tile_width,
                         sdb_parent.options.bits))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool vda_next = FALSE;
          rfbClientProtocolExtension *flags;
          for (flags = rfbClientExtensions; !vda_next && flags;
               flags = flags->next)
            if (flags->handleEncoding &&
                flags->handleEncoding(threshold_image, &sdb_parent))
              vda_next = TRUE;
          if (!vda_next) {
            rfbClientLog("Unknown rect encoding %d\n", (int)sdb_parent.marker);
            return FALSE;
          }
        }
      } /* Now we may discard "soft cursor locks". */
      threshold_image->SoftCursorUnlockScreen(threshold_image);
      threshold_image->GotFrameBufferUpdate(
          threshold_image, sdb_parent.options.image_view, sdb_parent.options.rs,
          sdb_parent.options.tile_width, sdb_parent.options.bits);
    }
    if (!SendIncrementalFramebufferUpdateRequest(threshold_image))
      return FALSE;
    if (threshold_image->FinishedFrameBufferUpdate)
      threshold_image->FinishedFrameBufferUpdate(threshold_image);
    break;
  }
  case rfbBell: {
    threshold_image->Bell(threshold_image);
    break;
  }
  case rfbServerCutText: {
    char *planes;
    if (!ReadFromRFBServer(threshold_image, ((char *)&resno) + 1,
                           sz_rfbServerCutTextMsg - 1))
      return FALSE;
    resno.prchind.mem = rfbClientSwap32IfLE(resno.prchind.mem);
    if (resno.prchind.mem > 1 << 20) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)resno.prchind.mem);
      return FALSE;
    }
    planes = malloc(resno.prchind.mem + 1);
    if (!ReadFromRFBServer(threshold_image, planes, resno.prchind.mem)) {
      free(planes);
      return FALSE;
    }
    planes[resno.prchind.mem] = 0;
    if (threshold_image->GotXCutText)
      threshold_image->GotXCutText(threshold_image, planes, resno.prchind.mem);
    free(planes);
    break;
  }
  case rfbTextChat: {
    char *planes = NULL;
    if (!ReadFromRFBServer(threshold_image, ((char *)&resno) + 1,
                           sz_rfbTextChatMsg - 1))
      return FALSE;
    resno.stream.mem = rfbClientSwap32IfLE(resno.prchind.mem);
    switch (resno.stream.mem) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (threshold_image->HandleTextChat != NULL)
        threshold_image->HandleTextChat(threshold_image, (int)rfbTextChatOpen,
                                        NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (threshold_image->HandleTextChat != NULL)
        threshold_image->HandleTextChat(threshold_image, (int)rfbTextChatClose,
                                        NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (threshold_image->HandleTextChat != NULL)
        threshold_image->HandleTextChat(threshold_image,
                                        (int)rfbTextChatFinished, NULL);
      break;
    default:
      planes = malloc(resno.stream.mem + 1);
      if (!ReadFromRFBServer(threshold_image, planes, resno.stream.mem)) {
        free(planes);
        return FALSE;
      } /* Null Terminate <just in case> */
      planes[resno.stream.mem] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", planes);
      if (threshold_image->HandleTextChat != NULL)
        threshold_image->HandleTextChat(threshold_image, (int)resno.stream.mem,
                                        planes);
      free(planes);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(threshold_image, ((char *)&resno) + 1,
                           sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(threshold_image,
                     rfbXvp); /* technically, we only care what we can *send* to
                               * the server but, we set Server2Client Just in
                               * case it ever becomes useful
                               */
    SetServer2Client(threshold_image, rfbXvp);
    if (threshold_image->HandleXvpMsg)
      threshold_image->HandleXvpMsg(threshold_image, resno.xvp.version,
                                    resno.xvp.code);
    break;
  }
  case rfbResizeFrameBuffer: {
    if (!ReadFromRFBServer(threshold_image, ((char *)&resno) + 1,
                           sz_rfbResizeFrameBufferMsg - 1))
      return FALSE;
    threshold_image->width = rfbClientSwap16IfLE(resno.rsfb.framebufferWidth);
    threshold_image->height = rfbClientSwap16IfLE(resno.rsfb.framebufferHeigth);
    threshold_image->updateRect.image_view = threshold_image->updateRect.rs = 0;
    threshold_image->updateRect.tile_width = threshold_image->width;
    threshold_image->updateRect.bits = threshold_image->height;
    if (!threshold_image->MallocFrameBuffer(threshold_image))
      return FALSE;
    SendFramebufferUpdateRequest(threshold_image, 0, 0, threshold_image->width,
                                 threshold_image->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", threshold_image->width,
                 threshold_image->height);
    break;
  }
  case rfbPalmVNCReSizeFrameBuffer: {
    if (!ReadFromRFBServer(threshold_image, ((char *)&resno) + 1,
                           sz_rfbPalmVNCReSizeFrameBufferMsg - 1))
      return FALSE;
    threshold_image->width = rfbClientSwap16IfLE(resno.prsfb.buffer_w);
    threshold_image->height = rfbClientSwap16IfLE(resno.prsfb.buffer_h);
    threshold_image->updateRect.image_view = threshold_image->updateRect.rs = 0;
    threshold_image->updateRect.tile_width = threshold_image->width;
    threshold_image->updateRect.bits = threshold_image->height;
    if (!threshold_image->MallocFrameBuffer(threshold_image))
      return FALSE;
    SendFramebufferUpdateRequest(threshold_image, 0, 0, threshold_image->width,
                                 threshold_image->height, FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", threshold_image->width,
                 threshold_image->height);
    break;
  }
  default: {
    rfbBool vda_next = FALSE;
    rfbClientProtocolExtension *flags;
    for (flags = rfbClientExtensions; !vda_next && flags; flags = flags->next)
      if (flags->handleMessage && flags->handleMessage(threshold_image, &resno))
        vda_next = TRUE;
    if (!vda_next) {
      char planes[256];
      rfbClientLog("Unknown message type %d from VNC server\n", resno.z2);
      ReadFromRFBServer(threshold_image, planes, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}