HandleRFBServerMessage(rfbClient *client) {
  rfbServerToClientMsg msg;
  if (client->serverPort == -1)
    client->vncRec->readTimestamp = TRUE;
  if (!ReadFromRFBServer(client, (char *)&msg, 1))
    return FALSE;
  switch (msg.sdb_parent) {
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
    rfbFramebufferUpdateRectHeader sdb;
    int linesToRead;
    int bytesPerLine;
    int i;
    if (!ReadFromRFBServer(client, ((char *)&msg.ok) + 1,
                           sz_rfbFramebufferUpdateMsg - 1))
      return FALSE;
    msg.ok.nRects = rfbClientSwap16IfLE(msg.ok.nRects);
    for (i = 0; i < msg.ok.nRects; i++) {
      if (!ReadFromRFBServer(client, (char *)&sdb,
                             sz_rfbFramebufferUpdateRectHeader))
        return FALSE;
      sdb.encoding = rfbClientSwap32IfLE(sdb.encoding);
      if (sdb.encoding == rfbEncodingLastRect)
        break;
      sdb.r.prclyrno = rfbClientSwap16IfLE(sdb.r.prclyrno);
      sdb.r.y = rfbClientSwap16IfLE(sdb.r.y);
      sdb.r.w = rfbClientSwap16IfLE(sdb.r.w);
      sdb.r.l = rfbClientSwap16IfLE(sdb.r.l);
      if (sdb.encoding == rfbEncodingXCursor ||
          sdb.encoding == rfbEncodingRichCursor) {
        if (!HandleCursorShape(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                               sdb.r.l, sdb.encoding)) {
          return FALSE;
        }
        continue;
      }
      if (sdb.encoding == rfbEncodingPointerPos) {
        if (!client->HandleCursorPos(client, sdb.r.prclyrno, sdb.r.y)) {
          return FALSE;
        }
        continue;
      }
      if (sdb.encoding ==
          rfbEncodingKeyboardLedState) { /* OK! We have received a keyboard
                                            state message!!! */
        client->KeyboardLedStateEnabled = 1;
        if (client->HandleKeyboardLedState != NULL)
          client->HandleKeyboardLedState(client, sdb.r.prclyrno,
                                         0); /* stash it for the future */
        client->CurrentKeyboardLedState = sdb.r.prclyrno;
        continue;
      }
      if (sdb.encoding == rfbEncodingNewFBSize) {
        client->width = sdb.r.w;
        client->height = sdb.r.l;
        client->updateRect.prclyrno = client->updateRect.y = 0;
        client->updateRect.w = client->width;
        client->updateRect.l = client->height;
        if (!client->MallocFrameBuffer(client))
          return FALSE;
        SendFramebufferUpdateRequest(client, 0, 0, sdb.r.w, sdb.r.l, FALSE);
        rfbClientLog("Got new framebuffer size: %dx%d\n", sdb.r.w, sdb.r.l);
        continue;
      } /* rect.r.w=byte count */
      if (sdb.encoding == rfbEncodingSupportedMessages) {
        int inode;
        if (!ReadFromRFBServer(client, (char *)&client->supportedMessages,
                               sz_rfbSupportedMessages))
          return FALSE ; /* msgs is two sets of bit flags of supported messages client2server[] and server2client[] */ /* currently ignored by this library */
        rfbClientLog("client2server supported messages (bit flags)\n");
        for (inode = 0; inode < 32; inode += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       inode, client->supportedMessages.client2server[inode],
                       client->supportedMessages.client2server[inode + 1],
                       client->supportedMessages.client2server[inode + 2],
                       client->supportedMessages.client2server[inode + 3],
                       client->supportedMessages.client2server[inode + 4],
                       client->supportedMessages.client2server[inode + 5],
                       client->supportedMessages.client2server[inode + 6],
                       client->supportedMessages.client2server[inode + 7]);
        rfbClientLog("server2client supported messages (bit flags)\n");
        for (inode = 0; inode < 32; inode += 8)
          rfbClientLog("%02X: %04x %04x %04x %04x - %04x %04x %04x %04x\n",
                       inode, client->supportedMessages.server2client[inode],
                       client->supportedMessages.server2client[inode + 1],
                       client->supportedMessages.server2client[inode + 2],
                       client->supportedMessages.server2client[inode + 3],
                       client->supportedMessages.server2client[inode + 4],
                       client->supportedMessages.server2client[inode + 5],
                       client->supportedMessages.server2client[inode + 6],
                       client->supportedMessages.server2client[inode + 7]);
        continue;
      } /* rect.r.w=byte count, rect.r.h=# of encodings */
      if (sdb.encoding == rfbEncodingSupportedEncodings) {
        char *buffer;
        buffer = malloc(sdb.r.w);
        if (!ReadFromRFBServer(client, buffer, sdb.r.w)) {
          free(buffer);
          return FALSE;
        } /* buffer now contains rect.r.h # of uint32_t encodings that the server supports */ /* currently ignored by this library */
        free(buffer);
        continue;
      } /* rect.r.w=byte count */
      if (sdb.encoding == rfbEncodingServerIdentity) {
        char *buffer;
        buffer = malloc(sdb.r.w + 1);
        if (!ReadFromRFBServer(client, buffer, sdb.r.w)) {
          free(buffer);
          return FALSE;
        }
        buffer[sdb.r.w] = 0; /* null terminate, just in case */
        rfbClientLog("Connected to Server \"%s\"\n", buffer);
        free(buffer);
        continue;
      } /* rfbEncodingUltraZip is a collection of subrects.   x = # of subrects,
           and h is always 0 */
      if (sdb.encoding != rfbEncodingUltraZip) {
        if ((sdb.r.prclyrno + sdb.r.w > client->width) ||
            (sdb.r.y + sdb.r.l > client->height)) {
          rfbClientLog("Rect too large: %dx%d at (%d, %d)\n", sdb.r.w, sdb.r.l,
                       sdb.r.prclyrno, sdb.r.y);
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
        client->SoftCursorLockArea(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                   sdb.r.l);
      }
      switch (sdb.encoding) {
      case rfbEncodingRaw: {
        int y = sdb.r.y, l = sdb.r.l;
        bytesPerLine = sdb . r . w * client -> format . bitsPerPixel / 8 ; /* RealVNC 4.x-5.x on OSX can induce bytesPerLine==0, 
	   usually during GPU accel. */ /* Regardless of cause, do not divide by zero. */
        linesToRead = bytesPerLine ? (RFB_BUFFER_SIZE / bytesPerLine) : 0;
        while (linesToRead && l > 0) {
          if (linesToRead > l)
            linesToRead = l;
          if (!ReadFromRFBServer(client, client->buffer,
                                 bytesPerLine * linesToRead))
            return FALSE;
          client->GotBitmap(client, (uint8_t *)client->buffer, sdb.r.prclyrno,
                            y, sdb.r.w, linesToRead);
          l -= linesToRead;
          y += linesToRead;
        }
        break;
      }
      case rfbEncodingCopyRect: {
        rfbCopyRect token;
        if (!ReadFromRFBServer(client, (char *)&token, sz_rfbCopyRect))
          return FALSE;
        token.srcX = rfbClientSwap16IfLE(token.srcX);
        token.srcY = rfbClientSwap16IfLE(token.srcY); /* If RichCursor encoding
is used, we should extend our "cursor lock area" (previously set to destination
rectangle) to the source rectangle as well. */
        client->SoftCursorLockArea(client, token.srcX, token.srcY, sdb.r.w,
                                   sdb.r.l);
        client->GotCopyRect(client, token.srcX, token.srcY, sdb.r.w, sdb.r.l,
                            sdb.r.prclyrno, sdb.r.y);
        break;
      }
      case rfbEncodingRRE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleRRE8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (!HandleRRE16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 32:
          if (!HandleRRE32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingCoRRE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleCoRRE8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (!HandleCoRRE16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 32:
          if (!HandleCoRRE32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingHextile: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleHextile8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                              sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (!HandleHextile16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                               sdb.r.l))
            return FALSE;
          break;
        case 32:
          if (!HandleHextile32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                               sdb.r.l))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltra: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleUltra8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (!HandleUltra16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 32:
          if (!HandleUltra32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingUltraZip: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleUltraZip8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                               sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (!HandleUltraZip16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                sdb.r.l))
            return FALSE;
          break;
        case 32:
          if (!HandleUltraZip32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                sdb.r.l))
            return FALSE;
          break;
        }
        break;
      }
      case rfbEncodingTRLE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleTRLE8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (client->si.format.greenMax > 0x1F) {
            if (!HandleTRLE16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                              sdb.r.l))
              return FALSE;
          } else {
            if (!HandleTRLE15(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                              sdb.r.l))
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
            if (!HandleTRLE24(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                              sdb.r.l))
              return FALSE;
          } else if (!client->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleTRLE24Up(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                sdb.r.l))
              return FALSE;
          } else if (client->format.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleTRLE24Down(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                  sdb.r.l))
              return FALSE;
          } else if (!HandleTRLE32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                   sdb.r.l))
            return FALSE;
          break;
        }
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBZ case rfbEncodingZlib: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleZlib8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (!HandleZlib16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 32:
          if (!HandleZlib32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        }
        break;
      }
#ifdef LIBVNCSERVER_HAVE_LIBJPEG case rfbEncodingTight: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleTight8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (!HandleTight16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 32:
          if (!HandleTight32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        }
        break;
      }
#endif case rfbEncodingZRLE: /* Fail safe for ZYWRLE unsupport VNC server.
                                    */
        client->appData.qualityLevel = 9; /* fall through */
      case rfbEncodingZYWRLE: {
        switch (client->format.bitsPerPixel) {
        case 8:
          if (!HandleZRLE8(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w, sdb.r.l))
            return FALSE;
          break;
        case 16:
          if (client->si.format.greenMax > 0x1F) {
            if (!HandleZRLE16(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                              sdb.r.l))
              return FALSE;
          } else {
            if (!HandleZRLE15(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                              sdb.r.l))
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
            if (!HandleZRLE24(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                              sdb.r.l))
              return FALSE;
          } else if (!client->format.bigEndian && (maxColor & 0xff) == 0) {
            if (!HandleZRLE24Up(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                sdb.r.l))
              return FALSE;
          } else if (client->format.bigEndian && (maxColor & 0xff000000) == 0) {
            if (!HandleZRLE24Down(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                  sdb.r.l))
              return FALSE;
          } else if (!HandleZRLE32(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                   sdb.r.l))
            return FALSE;
          break;
        }
        }
        break;
      }
#endif default : {
          rfbBool class_name = FALSE;
          rfbClientProtocolExtension *z;
          for (z = rfbClientExtensions; !class_name && z; z = z->next)
            if (z->handleEncoding && z->handleEncoding(client, &sdb))
              class_name = TRUE;
          if (!class_name) {
            rfbClientLog("Unknown rect encoding %d\n", (int)sdb.encoding);
            return FALSE;
          }
        }
      } /* Now we may discard "soft cursor locks". */
      client->SoftCursorUnlockScreen(client);
      client->GotFrameBufferUpdate(client, sdb.r.prclyrno, sdb.r.y, sdb.r.w,
                                   sdb.r.l);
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
    char *buffer;
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1,
                           sz_rfbServerCutTextMsg - 1))
      return FALSE;
    msg.sct.packets = rfbClientSwap32IfLE(msg.sct.packets);
    if (msg.sct.packets > 1 << 20) {
      rfbClientErr(
          "Ignoring too big cut text length sent by server: %u B > 1 MB\n",
          (unsigned int)msg.sct.packets);
      return FALSE;
    }
    buffer = malloc((uint64_t)msg.sct.packets + 1);
    if (!ReadFromRFBServer(client, buffer, msg.sct.packets)) {
      free(buffer);
      return FALSE;
    }
    buffer[msg.sct.packets] = 0;
    if (client->GotXCutText)
      client->GotXCutText(client, buffer, msg.sct.packets);
    free(buffer);
    break;
  }
  case rfbTextChat: {
    char *buffer = NULL;
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1, sz_rfbTextChatMsg - 1))
      return FALSE;
    msg.np.packets = rfbClientSwap32IfLE(msg.sct.packets);
    switch (msg.np.packets) {
    case rfbTextChatOpen:
      rfbClientLog("Received TextChat Open\n");
      if (client->HandleTextChat != NULL)
        client->HandleTextChat(client, (int)rfbTextChatOpen, NULL);
      break;
    case rfbTextChatClose:
      rfbClientLog("Received TextChat Close\n");
      if (client->HandleTextChat != NULL)
        client->HandleTextChat(client, (int)rfbTextChatClose, NULL);
      break;
    case rfbTextChatFinished:
      rfbClientLog("Received TextChat Finished\n");
      if (client->HandleTextChat != NULL)
        client->HandleTextChat(client, (int)rfbTextChatFinished, NULL);
      break;
    default:
      buffer = malloc(msg.np.packets + 1);
      if (!ReadFromRFBServer(client, buffer, msg.np.packets)) {
        free(buffer);
        return FALSE;
      } /* Null Terminate <just in case> */
      buffer[msg.np.packets] = 0;
      rfbClientLog("Received TextChat \"%s\"\n", buffer);
      if (client->HandleTextChat != NULL)
        client->HandleTextChat(client, (int)msg.np.packets, buffer);
      free(buffer);
      break;
    }
    break;
  }
  case rfbXvp: {
    if (!ReadFromRFBServer(client, ((char *)&msg) + 1, sz_rfbXvpMsg - 1))
      return FALSE;
    SetClient2Server(client,
                     rfbXvp); /* technically, we only care what we can *send* to
                               * the server but, we set Server2Client Just in
                               * case it ever becomes useful
                               */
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
    client->updateRect.prclyrno = client->updateRect.y = 0;
    client->updateRect.w = client->width;
    client->updateRect.l = client->height;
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
    client->updateRect.prclyrno = client->updateRect.y = 0;
    client->updateRect.w = client->width;
    client->updateRect.l = client->height;
    if (!client->MallocFrameBuffer(client))
      return FALSE;
    SendFramebufferUpdateRequest(client, 0, 0, client->width, client->height,
                                 FALSE);
    rfbClientLog("Got new framebuffer size: %dx%d\n", client->width,
                 client->height);
    break;
  }
  default: {
    rfbBool class_name = FALSE;
    rfbClientProtocolExtension *z;
    for (z = rfbClientExtensions; !class_name && z; z = z->next)
      if (z->handleMessage && z->handleMessage(client, &msg))
        class_name = TRUE;
    if (!class_name) {
      char buffer[256];
      rfbClientLog("Unknown message type %d from VNC server\n", msg.sdb_parent);
      ReadFromRFBServer(client, buffer, 256);
      return FALSE;
    }
  }
  }
  return TRUE;
}