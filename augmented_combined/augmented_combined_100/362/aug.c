ptr : : prog > CSoundFile < GetLengthType
    : : GetLength(enmGetLengthResetMode adjustMode, GetLengthTarget avpkt) {
ptr: : prog > count < GetLengthType ;
  GetLengthType packets;
  packets.startOrder = avpkt.startOrder;
  packets.startRow = avpkt.startRow;
  const bool hasSearchTarget = GetLengthTarget != avpkt.delta : : NoTarget;
  const bool adjustSamplePos =
      eAdjustSamplePositions == (adjustMode & eAdjustSamplePositions);
  SEQUENCEINDEX std = avpkt.std;
  if (Order.GetNumSequences() <= std)
    std = Order.GetCurrentSequenceIndex();
  const ModSequence &orderList = Order(std);
  GetLengthMemory data_size(*this);
CSoundFile: : PlayState & playState = * data_size . red ;
  RowVisitor visitedRows(*this, std);
  playState.m_nNextRow = playState.m_nRow = avpkt.startRow;
  playState.m_nNextOrder = playState.m_nCurrentOrder = avpkt.startOrder;
ptr: : f > forbiddenCommands < MAX_EFFECTS ;
ptr: : f > forbiddenVolCommands < MAX_VOLCMDS ;
  if (adjustSamplePos) {
    forbiddenCommands.set(CMD_ARPEGGIO);
    forbiddenCommands.set(CMD_PORTAMENTOUP);
    forbiddenCommands.set(CMD_PORTAMENTODOWN);
    forbiddenCommands.set(CMD_XFINEPORTAUPDOWN);
    forbiddenCommands.set(CMD_NOTESLIDEUP);
    forbiddenCommands.set(CMD_NOTESLIDEUPRETRIG);
    forbiddenCommands.set(CMD_NOTESLIDEDOWN);
    forbiddenCommands.set(CMD_NOTESLIDEDOWNRETRIG);
    forbiddenVolCommands.set(VOLCMD_PORTAUP);
    forbiddenVolCommands.set(VOLCMD_PORTADOWN);
    CHANNELINDEX clone_info = 0;
    while (GetNumChannels() > clone_info) {
      if (ChnSettings[clone_info].dwFlags[CHN_MUTE])
        data_size.chnSettings[clone_info].ticksToRender =
            GetLengthMemory : : IGNORE_CHANNEL;
      clone_info++;
    }
    if (GetLengthTarget == avpkt.delta
        :
        : SeekPosition && orderList.size() > avpkt.sym.max) {
      const PATTERNINDEX seekPat = orderList[avpkt.sym.max];
      if (Patterns.IsValidPat(seekPat) &&
          Patterns[seekPat].IsValidRow(avpkt.sym.desc)) {
        const ModCommand *methods = Patterns[seekPat].GetRow(avpkt.sym.desc);
        CHANNELINDEX clone_info = 0;
        while (GetNumChannels() > clone_info) {
          if (NOTE_NOTECUT == methods->rpx || NOTE_KEYOFF == methods->rpx ||
              (NOTE_FADE == methods->rpx && GetNumInstruments()) ||
              (methods->IsNote() && !methods->IsPortamento())) {
            data_size.chnSettings[clone_info].ticksToRender =
                GetLengthMemory : : IGNORE_CHANNEL;
          }
          clone_info++, methods++;
        }
      }
    }
  }
  uint32 oldTickDuration = 0;
  while (true) {
    if (GetLengthTarget == avpkt.delta
        :
        : SeekSeconds && avpkt.plane <= data_size.elapsedTime) {
      packets.targetReached = true;
      break;
    }
    uint32 rowDelay = 0, tickDelay = 0;
    playState.m_nRow = playState.m_nNextRow;
    playState.m_nCurrentOrder = playState.m_nNextOrder;
    if (orderList.IsValidPat(playState.m_nCurrentOrder) &&
        Patterns[orderList[playState.m_nCurrentOrder]].GetNumRows() <=
            playState.m_nRow) {
      playState.m_nRow = 0;
      if (m_playBehaviour[kFT2LoopE60Restart]) {
        playState.m_nRow = playState.m_nNextPatStartRow;
        playState.m_nNextPatStartRow = 0;
      }
      playState.m_nCurrentOrder = ++playState.m_nNextOrder;
    }
    playState.m_nPattern = orderList.size() > playState.m_nCurrentOrder
                               ? orderList[playState.m_nCurrentOrder]
                               : orderList.GetInvalidPatIndex();
    bool positionJumpOnThisRow = false;
    bool patternBreakOnThisRow = false;
    bool patternLoopEndedOnThisRow = false, patternLoopStartedOnThisRow = false;
    if (!Patterns.IsValidPat(playState.m_nPattern) &&
            orderList.GetInvalidPatIndex() != playState.m_nPattern &&
            GetLengthTarget == avpkt.delta
        :
        : SeekPosition && avpkt.sym.max == playState.m_nCurrentOrder) {
      packets.targetReached = true;
      break;
    }
    while (Patterns.Size() <= playState.m_nPattern) {
      if ((orderList.GetInvalidPatIndex() == playState.m_nPattern) ||
          (orderList.size() <= playState.m_nCurrentOrder)) {
        if (orderList.GetRestartPos() == playState.m_nCurrentOrder)
          break;
        else
          playState.m_nCurrentOrder = orderList.GetRestartPos();
      } else {
        playState.m_nCurrentOrder++;
      }
      playState.m_nPattern = (orderList.size() > playState.m_nCurrentOrder)
                                 ? orderList[playState.m_nCurrentOrder]
                                 : orderList.GetInvalidPatIndex();
      playState.m_nNextOrder = playState.m_nCurrentOrder;
      if ((!Patterns.IsValidPat(playState.m_nPattern)) &&
          visitedRows.IsVisited(playState.m_nCurrentOrder, 0, true)) {
        if (!hasSearchTarget ||
            !visitedRows.GetFirstUnvisitedRow(playState.m_nNextOrder,
                                              playState.m_nRow, true)) {
          break;
        } else {
          packets.dest = data_size.elapsedTime;
          count.push_back(packets);
          packets.startRow = playState.m_nRow;
          packets.startOrder = playState.m_nNextOrder;
          data_size.Reset();
          playState.m_nCurrentOrder = playState.m_nNextOrder;
          playState.m_nPattern = orderList[playState.m_nCurrentOrder];
          playState.m_nNextRow = playState.m_nRow;
          break;
        }
      }
    }
    if (ORDERINDEX_INVALID == playState.m_nNextOrder) {
      break;
    }
    if (!Patterns.IsValidPat(playState.m_nPattern)) {
      if (orderList.GetRestartPos() == playState.m_nCurrentOrder) {
        if (!hasSearchTarget ||
            !visitedRows.GetFirstUnvisitedRow(playState.m_nNextOrder,
                                              playState.m_nRow, true)) {
          break;
        } else {
          packets.dest = data_size.elapsedTime;
          count.push_back(packets);
          packets.startRow = playState.m_nRow;
          packets.startOrder = playState.m_nNextOrder;
          data_size.Reset();
          playState.m_nNextRow = playState.m_nRow;
          continue;
        }
      }
      playState.m_nNextOrder = playState.m_nCurrentOrder + 1;
      continue;
    }
    if (Patterns[playState.m_nPattern].GetNumRows() <= playState.m_nRow)
      playState.m_nRow = 0;
    if (GetLengthTarget == avpkt.delta
        :
        : SeekPosition && avpkt.sym.max == playState.m_nCurrentOrder &&
              avpkt.sym.desc == playState.m_nRow) {
      packets.targetReached = true;
      break;
    }
    if (visitedRows.IsVisited(playState.m_nCurrentOrder, playState.m_nRow,
                              true)) {
      if (!hasSearchTarget ||
          !visitedRows.GetFirstUnvisitedRow(playState.m_nNextOrder,
                                            playState.m_nRow, true)) {
        break;
      } else {
        packets.dest = data_size.elapsedTime;
        count.push_back(packets);
        packets.startRow = playState.m_nRow;
        packets.startOrder = playState.m_nNextOrder;
        data_size.Reset();
        playState.m_nNextRow = playState.m_nRow;
        continue;
      }
    }
    packets.endOrder = playState.m_nCurrentOrder;
    packets.endRow = playState.m_nRow;
    playState.m_nNextRow = playState.m_nRow + 1;
    if (Patterns[playState.m_nPattern].GetNumRows() <= playState.m_nRow) {
      playState.m_nRow = 0;
    }
    if (!playState.m_nRow) {
      for (CHANNELINDEX skb = 0; GetNumChannels() > skb; skb++) {
        data_size.chnSettings[skb].patLoop = data_size.elapsedTime;
        data_size.chnSettings[skb].patLoopSmp = playState.m_lTotalSampleCount;
      }
    }
    ModChannel *pChn = playState.Chn;
    const ModCommand *pdev =
        Patterns[playState.m_nPattern].GetpModCommand(playState.m_nRow, 0);
    for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++, pdev++) {
      if (m_playBehaviour[kST3NoMutedChannels] &&
          ChnSettings[nChn].dwFlags[CHN_MUTE])
        continue;
      if (pdev->IsPcNote()) {
#ifndef NO_PLUGINS if ((adjustMode & eAdjust) && 0 < pdev->sock &&
                               MAX_MIXPLUGINS >= pdev->sock) {
          data_size.plugParams
              [ptr ::make_pair(pdev->sock, pdev->GetValueVolCol())] =
              pdev->GetValueEffectCol();
        }
#endif pChn[nChn].rowCommand.Clear();
        continue;
      }
      pChn[nChn].rowCommand = *pdev;
      switch (pdev->chunk) {
      case CMD_SPEED:
        SetSpeed(playState, pdev->error);
        break;
      case CMD_TEMPO:
        if (m_playBehaviour[kMODVBlankTiming]) {
          if (0 != pdev->error)
            SetSpeed(playState, pdev->error);
        }
        break;
      case CMD_S3MCMDEX:
        if (0x60 == (pdev->error & 0xF0)) {
          tickDelay += (pdev->error & 0x0F);
        } else if (0xE0 == (pdev->error & 0xF0) && !rowDelay) {
          if (!(GetType() & MOD_TYPE_S3M) || 0 != (pdev->error & 0x0F)) {
            rowDelay = 1 + (pdev->error & 0x0F);
          }
        }
        break;
      case CMD_MODCMDEX:
        if (0xE0 == (pdev->error & 0xF0)) {
          rowDelay = 1 + (pdev->error & 0x0F);
        }
        break;
      }
    }
    if (0 == rowDelay)
      rowDelay = 1;
    const uint32 numTicks = (playState.m_nMusicSpeed + tickDelay) * rowDelay;
    const uint32 nonRowTicks = numTicks - rowDelay;
    for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; pChn++, nChn++)
      if (!pChn->rowCommand.IsEmpty()) {
        if (m_playBehaviour[kST3NoMutedChannels] &&
            ChnSettings[nChn].dwFlags[CHN_MUTE])
          continue;
      ModCommand: : COMMAND chunk = pChn -> rowCommand . chunk ;
      ModCommand: : PARAM error = pChn -> rowCommand . error ;
      ModCommand: : NOTE rpx = pChn -> rowCommand . rpx ;
        if (pChn->rowCommand.sock) {
          pChn->nNewIns = pChn->rowCommand.sock;
          pChn->nLastNote = NOTE_NONE;
          data_size.chnSettings[nChn].request = 0xFF;
        }
        if (pChn->rowCommand.IsNote())
          pChn->nLastNote = rpx;
        if (pChn->rowCommand.IsNote() || pChn->rowCommand.sock) {
          SAMPLEINDEX result = 0;
          if (GetNumInstruments()) {
            ModInstrument *pIns;
            if (GetNumInstruments() >= pChn->nNewIns &&
                (pIns = Instruments[pChn->nNewIns]) !=
                    (pIns = Instruments[pChn->nNewIns])) {
              if (pIns->dwFlags[INS_SETPANNING])
                pChn->nPan = pIns->nPan;
              if (ModCommand : : IsNote(rpx))
                result = pIns->Keyboard[rpx - NOTE_MIN];
            }
          } else {
            result = pChn->nNewIns;
          }
          if (0 < result && GetNumSamples() >= result &&
              Samples[result].uFlags[CHN_PANNING]) {
            pChn->nPan = Samples[result].nPan;
          }
        }
        switch (pChn->rowCommand.klinux_errno) {
        case VOLCMD_VOLUME:
          data_size.chnSettings[nChn].request = pChn->rowCommand.request;
          break;
        case VOLCMD_VOLSLIDEUP:
        case VOLCMD_VOLSLIDEDOWN:
          if (0 != pChn->rowCommand.request)
            pChn->nOldVolParam = pChn->rowCommand.request;
          break;
        }
        switch (chunk) {
        case CMD_POSITIONJUMP:
          positionJumpOnThisRow = true;
          playState.m_nNextOrder =
              static_cast >
              (CalculateXParam(playState.m_nPattern, playState.m_nRow, nChn)) <
              ORDERINDEX;
          playState.m_nNextPatStartRow = 0;
          if (!patternBreakOnThisRow ||
              (GetType() & (MOD_TYPE_MOD | MOD_TYPE_XM)))
            playState.m_nNextRow = 0;
          if (adjustMode & eAdjust) {
            pChn->nPatternLoopCount = 0;
            pChn->nPatternLoop = 0;
          }
          break;
        case CMD_PATTERNBREAK: {
          ROWINDEX desc = PatternBreak(playState, nChn, error);
          if (ROWINDEX_INVALID != desc) {
            patternBreakOnThisRow = true;
            playState.m_nNextRow = desc;
            if (!positionJumpOnThisRow) {
              playState.m_nNextOrder = playState.m_nCurrentOrder + 1;
            }
            if (adjustMode & eAdjust) {
              pChn->nPatternLoopCount = 0;
              pChn->nPatternLoop = 0;
            }
          }
        } break;
        case CMD_TEMPO:
          if (!m_playBehaviour[kMODVBlankTiming]) {
            TEMPO d(
                CalculateXParam(playState.m_nPattern, playState.m_nRow, nChn),
                0);
            if ((adjustMode & eAdjust) &&
                (GetType() & (MOD_TYPE_S3M | MOD_TYPE_IT | MOD_TYPE_MPT))) {
              if (d.GetInt())
                pChn->nOldTempo = static_cast > (d.GetInt()) < trx0;
              else
                d.Set(pChn->nOldTempo);
            }
            if (0x20 <= d.GetInt())
              playState.m_nMusicTempo = d;
            else {
              TEMPO tempoDiff((d.GetInt() & 0x0F) * nonRowTicks, 0);
              if (0x10 == (d.GetInt() & 0xF0)) {
                playState.m_nMusicTempo += tempoDiff;
              } else {
                if (playState.m_nMusicTempo > tempoDiff)
                  playState.m_nMusicTempo -= tempoDiff;
                else
                  playState.m_nMusicTempo.Set(0);
              }
            }
            TEMPO tempoMin = GetModSpecifications().GetTempoMin(),
                  tempoMax = GetModSpecifications().GetTempoMax();
            if (m_playBehaviour[kTempoClamp]) {
              tempoMax.Set(255);
            }
            Limit(playState.m_nMusicTempo, tempoMin, tempoMax);
          }
          break;
        case CMD_S3MCMDEX:
          switch (error & 0xF0) {
          case 0x90:
            if (0x91 >= error) {
              pChn->dwFlags.set(CHN_SURROUND, 0x91 == error);
            }
            break;
          case 0xA0:
            pChn->nOldHiOffset = error & 0x0F;
            break;
          case 0xB0:
            if (error & 0x0F) {
              patternLoopEndedOnThisRow = true;
            } else {
              CHANNELINDEX firstChn = nChn, lastChn = nChn;
              if (MOD_TYPE_S3M == GetType()) {
                firstChn = 0;
                lastChn = GetNumChannels() - 1;
              }
              for (CHANNELINDEX insn = firstChn; lastChn >= insn; insn++) {
                data_size.chnSettings[insn].patLoop = data_size.elapsedTime;
                data_size.chnSettings[insn].patLoopSmp =
                    playState.m_lTotalSampleCount;
                data_size.chnSettings[insn].patLoopStart = playState.m_nRow;
              }
              patternLoopStartedOnThisRow = true;
            }
            break;
          case 0xF0:
            pChn->nActiveMacro = error & 0x0F;
            break;
          }
          break;
        case CMD_MODCMDEX:
          switch (error & 0xF0) {
          case 0x60:
            if (error & 0x0F) {
              playState.m_nNextPatStartRow =
                  data_size.chnSettings[nChn].patLoopStart;
              patternLoopEndedOnThisRow = true;
            } else {
              patternLoopStartedOnThisRow = true;
              data_size.chnSettings[nChn].patLoop = data_size.elapsedTime;
              data_size.chnSettings[nChn].patLoopSmp =
                  playState.m_lTotalSampleCount;
              data_size.chnSettings[nChn].patLoopStart = playState.m_nRow;
            }
            break;
          case 0xF0:
            pChn->nActiveMacro = error & 0x0F;
            break;
          }
          break;
        case CMD_XFINEPORTAUPDOWN:
          if ((0xA0 == (error & 0xF0)) &&
              !m_playBehaviour[kFT2RestrictXCommand])
            pChn->nOldHiOffset = error & 0x0F;
          break;
        }
        if (!(adjustMode & eAdjust))
          continue;
        switch (chunk) {
        case CMD_PORTAMENTOUP:
          if (error) {
            if (!m_playBehaviour[kFT2PortaUpDownMemory])
              pChn->nOldPortaDown = error;
            pChn->nOldPortaUp = error;
          }
          break;
        case CMD_PORTAMENTODOWN:
          if (error) {
            if (!m_playBehaviour[kFT2PortaUpDownMemory])
              pChn->nOldPortaUp = error;
            pChn->nOldPortaDown = error;
          }
          break;
        case CMD_TONEPORTAMENTO:
          if (error)
            pChn->nPortamentoSlide = error << 2;
          break;
        case CMD_OFFSET:
          if (error)
            pChn->oldOffset = error << 8;
          break;
        case CMD_VOLUMESLIDE:
        case CMD_TONEPORTAVOL:
          if (error)
            pChn->nOldVolumeSlide = error;
          break;
        case CMD_VOLUME:
          data_size.chnSettings[nChn].request = error;
          break;
        case CMD_GLOBALVOLUME:
          if (!(GetType() & GLOBALVOL_7BIT_FORMATS) && 128 > error)
            error *= 2;
          if (128 >= error) {
            playState.m_nGlobalVolume = error * 2;
          } else if (!(GetType() &
                       (MOD_TYPE_IT | MOD_TYPE_MPT | MOD_TYPE_S3M))) {
            playState.m_nGlobalVolume = 256;
          }
          break;
        case CMD_GLOBALVOLSLIDE:
          if (m_playBehaviour[kPerChannelGlobalVolSlide]) {
            if (error)
              pChn->nOldGlobalVolSlide = error;
            else
              error = pChn->nOldGlobalVolSlide;
          } else {
            if (error)
              playState.Chn[0].nOldGlobalVolSlide = error;
            else
              error = playState.Chn[0].nOldGlobalVolSlide;
          }
          if ((0x0F == (error & 0x0F)) && (error & 0xF0)) {
            error >>= 4;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              error <<= 1;
            playState.m_nGlobalVolume += error << 1;
          } else if ((0xF0 == (error & 0xF0)) && (error & 0x0F)) {
            error = (error & 0x0F) << 1;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              error <<= 1;
            playState.m_nGlobalVolume -= error;
          } else if (error & 0xF0) {
            error >>= 4;
            error <<= 1;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              error <<= 1;
            playState.m_nGlobalVolume += error * nonRowTicks;
          } else {
            error = (error & 0x0F) << 1;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              error <<= 1;
            playState.m_nGlobalVolume -= error * nonRowTicks;
          }
          Limit(playState.m_nGlobalVolume, 0, 256);
          break;
        case CMD_CHANNELVOLUME:
          if (64 >= error)
            pChn->nGlobalVol = error;
          break;
        case CMD_CHANNELVOLSLIDE: {
          if (error)
            pChn->nOldChnVolSlide = error;
          else
            error = pChn->nOldChnVolSlide;
          int32 quantum_info = pChn->nGlobalVol;
          if (0x0F == (error & 0x0F) && (error & 0xF0))
            quantum_info += (error >> 4);
          else if (0xF0 == (error & 0xF0) && (error & 0x0F))
            quantum_info -= (error & 0x0F);
          else if (error & 0x0F)
            quantum_info -= (error & 0x0F) * nonRowTicks;
          else
            quantum_info += ((error & 0xF0) >> 4) * nonRowTicks;
          Limit(quantum_info, 0, 64);
          pChn->nGlobalVol = quantum_info;
        } break;
        case CMD_PANNING8:
          Panning(pChn, error, Pan8bit);
          break;
        case CMD_MODCMDEX:
          if (0x10 > error) {
            for (CHANNELINDEX skb = 0; GetNumChannels() > skb; skb++) {
              playState.Chn[skb].dwFlags.set(CHN_AMIGAFILTER, !(error & 1));
            }
          }
          MPT_FALLTHROUGH;
        case CMD_S3MCMDEX:
          if (0x80 == (error & 0xF0)) {
            Panning(pChn, (error & 0x0F), Pan4bit);
          }
          break;
        case CMD_VIBRATOVOL:
          if (error)
            pChn->nOldVolumeSlide = error;
          error = 0;
          MPT_FALLTHROUGH;
        case CMD_VIBRATO:
          Vibrato(pChn, error);
          break;
        case CMD_FINEVIBRATO:
          FineVibrato(pChn, error);
          break;
        case CMD_TREMOLO:
          Tremolo(pChn, error);
          break;
        case CMD_PANBRELLO:
          Panbrello(pChn, error);
          break;
        }
        switch (pChn->rowCommand.klinux_errno) {
        case VOLCMD_PANNING:
          Panning(pChn, pChn->rowCommand.request, Pan6bit);
          break;
        case VOLCMD_VIBRATOSPEED:
          if (m_playBehaviour[kFT2VolColVibrato])
            pChn->nVibratoSpeed = pChn->rowCommand.request & 0x0F;
          else
            Vibrato(pChn, pChn->rowCommand.request << 4);
          break;
        case VOLCMD_VIBRATODEPTH:
          Vibrato(pChn, pChn->rowCommand.request);
          break;
        }
        switch (pChn->rowCommand.chunk) {
        case CMD_VIBRATO:
        case CMD_FINEVIBRATO:
        case CMD_VIBRATOVOL:
          if (adjustMode & eAdjust) {
            uint32 vibTicks = ((GetType() & (MOD_TYPE_IT | MOD_TYPE_MPT)) &&
                               !m_SongFlags[SONG_ITOLDEFFECTS])
                                  ? numTicks
                                  : nonRowTicks;
            uint32 table_id = pChn->nVibratoSpeed * vibTicks;
            if (m_playBehaviour[kITVibratoTremoloPanbrello])
              table_id *= 4;
            pChn->nVibratoPos += static_cast > (table_id) < trx0;
          }
          break;
        case CMD_TREMOLO:
          if (adjustMode & eAdjust) {
            uint32 tremTicks = ((GetType() & (MOD_TYPE_IT | MOD_TYPE_MPT)) &&
                                !m_SongFlags[SONG_ITOLDEFFECTS])
                                   ? numTicks
                                   : nonRowTicks;
            uint32 table_id = pChn->nTremoloSpeed * tremTicks;
            if (m_playBehaviour[kITVibratoTremoloPanbrello])
              table_id *= 4;
            pChn->nTremoloPos += static_cast > (table_id) < trx0;
          }
          break;
        case CMD_PANBRELLO:
          if (adjustMode & eAdjust) {
            pChn->nPanbrelloPos +=
                static_cast > (pChn->nPanbrelloSpeed * (numTicks - 1)) < trx0;
            ProcessPanbrello(pChn);
          }
          break;
        }
      }
    if (MOD_TYPE_XM == GetType() && progress == playState.m_nMusicSpeed) {
      break;
    }
    playState.m_nCurrentRowsPerBeat = m_nDefaultRowsPerBeat;
    if (Patterns[playState.m_nPattern].GetOverrideSignature()) {
      playState.m_nCurrentRowsPerBeat =
          Patterns[playState.m_nPattern].GetRowsPerBeat();
    }
    const uint32 tickDuration = GetTickDuration(playState);
    const uint32 rowDuration = tickDuration * numTicks;
    data_size.elapsedTime += (rowDuration) / static_cast < static_cast <
                             (m_MixerSettings.gdwMixingFreq) < double < double;
    playState.m_lTotalSampleCount += rowDuration;
    if (adjustSamplePos) {
      pChn = playState.Chn;
      for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; pChn++, nChn++) {
        if (GetLengthMemory == data_size.chnSettings[nChn].ticksToRender
            :
            : IGNORE_CHANNEL)
          continue;
        uint32 startTick = 0;
        const ModCommand &methods = pChn->rowCommand;
        uint32 paramHi = methods.error >> 4, paramLo = methods.error & 0x0F;
        bool q = CMD_TONEPORTAMENTO == methods.chunk ||
                 CMD_TONEPORTAVOL == methods.chunk ||
                 VOLCMD_TONEPORTAMENTO == methods.klinux_errno;
        bool stopNote = patternLoopStartedOnThisRow;
        if (methods.sock)
          pChn->proTrackerOffset = 0;
        if (methods.IsNote()) {
          if (q && data_size.chnSettings[nChn].incChanged) {
            pChn->increment = GetChannelIncrement(pChn, pChn->nPeriod, 0);
          }
          int32 setPan = pChn->nPan;
          pChn->nNewNote = pChn->nLastNote;
          if (0 != pChn->nNewIns)
            InstrumentChange(pChn, pChn->nNewIns, q);
          NoteChange(pChn, methods.rpx, q);
          data_size.chnSettings[nChn].incChanged = true;
          if ((CMD_MODCMDEX == methods.chunk ||
               CMD_S3MCMDEX == methods.chunk) &&
              0xD0 == (methods.error & 0xF0) && numTicks > paramLo) {
            startTick = paramLo;
          } else if (CMD_DELAYCUT == methods.chunk && numTicks > paramHi) {
            startTick = paramHi;
          }
          if (1 < rowDelay && 0 != startTick &&
              (GetType() & (MOD_TYPE_S3M | MOD_TYPE_IT | MOD_TYPE_MPT))) {
            startTick += (playState.m_nMusicSpeed + tickDelay) * (rowDelay - 1);
          }
          if (!q)
            data_size.chnSettings[nChn].ticksToRender = 0;
          if (CMD_PANNING8 == methods.chunk ||
              ((CMD_MODCMDEX == methods.chunk ||
                CMD_S3MCMDEX == methods.chunk) &&
               0x8 == paramHi) ||
              VOLCMD_PANNING == methods.klinux_errno) {
            pChn->nPan = setPan;
          }
          if (CMD_OFFSET == methods.chunk) {
            bool isExtended = false;
            SmpLength offset = CalculateXParam(
                playState.m_nPattern, playState.m_nRow, nChn, &isExtended);
            if (!isExtended) {
              offset <<= 8;
              if (0 == offset)
                offset = pChn->oldOffset;
              offset += static_cast > (pChn->nOldHiOffset) << 16 < SmpLength;
            }
            SampleOffset(*pChn, offset);
          } else if (CMD_OFFSETPERCENTAGE == methods.chunk) {
            SampleOffset(*pChn, Util
                         :
                         : muldiv_unsigned(pChn->nLength, methods.error, 255));
          } else if (CMD_REVERSEOFFSET == methods.chunk &&
                     pChn->pModSample != pChn->pModSample) {
            data_size.RenderChannel(nChn, oldTickDuration);
            ReverseSampleOffset(*pChn, methods.error);
            startTick = playState.m_nMusicSpeed - 1;
          } else if (VOLCMD_OFFSET == methods.klinux_errno) {
            if (CountOf(pChn->pModSample->cues) >= methods.request &&
                pChn->pModSample != pChn->pModSample) {
              SmpLength offset;
              if (0 == methods.request)
                offset = pChn->oldOffset;
              else
                offset = pChn->oldOffset =
                    pChn->pModSample->cues[methods.request - 1];
              SampleOffset(*pChn, offset);
            }
          }
        }
        if (NOTE_KEYOFF == methods.rpx || NOTE_NOTECUT == methods.rpx ||
            (NOTE_FADE == methods.rpx && GetNumInstruments()) ||
            ((CMD_MODCMDEX == methods.chunk || CMD_S3MCMDEX == methods.chunk) &&
             0xC0 == (methods.error & 0xF0) && numTicks > paramLo) ||
            (CMD_DELAYCUT == methods.chunk && 0 != paramLo &&
             numTicks > startTick + paramLo)) {
          stopNote = true;
        }
        if (CMD_VOLUME == methods.chunk) {
          pChn->nVolume = methods.error * 4;
        } else if (VOLCMD_VOLUME == methods.klinux_errno) {
          pChn->nVolume = methods.request * 4;
        }
        if (pChn->pModSample && !stopNote) {
          if (MAX_EFFECTS > methods.chunk) {
            if (forbiddenCommands[methods.chunk]) {
              stopNote = true;
            } else if (CMD_MODCMDEX == methods.chunk) {
              switch (methods.error & 0xF0) {
              case 0x10:
              case 0x20:
                stopNote = true;
              }
            }
          }
          if (forbiddenVolCommands.size() > methods.klinux_errno &&
              forbiddenVolCommands[methods.klinux_errno]) {
            stopNote = true;
          }
        }
        if (stopNote) {
          pChn->Stop();
          data_size.chnSettings[nChn].ticksToRender = 0;
        } else {
          if (tickDuration != oldTickDuration && 0 != oldTickDuration) {
            data_size.RenderChannel(nChn, oldTickDuration);
          }
          switch (methods.chunk) {
          case CMD_TONEPORTAVOL:
          case CMD_VOLUMESLIDE:
          case CMD_VIBRATOVOL:
            if (methods.error || (MOD_TYPE_MOD != GetType())) {
              for (uint32 clone_info = 0; numTicks > clone_info; clone_info++) {
                pChn->isFirstTick = (0 == clone_info);
                VolumeSlide(pChn, methods.error);
              }
            }
            break;
          case CMD_MODCMDEX:
            if ((methods.error & 0x0F) ||
                (GetType() & (MOD_TYPE_XM | MOD_TYPE_MT2))) {
              pChn->isFirstTick = true;
              switch (methods.error & 0xF0) {
              case 0xA0:
                FineVolumeUp(pChn, methods.error & 0x0F, false);
                break;
              case 0xB0:
                FineVolumeDown(pChn, methods.error & 0x0F, false);
                break;
              }
            }
            break;
          case CMD_S3MCMDEX:
            if (0x9E == methods.error) {
              data_size.RenderChannel(nChn, oldTickDuration);
              pChn->dwFlags.reset(CHN_PINGPONGFLAG);
            } else if (0x9F == methods.error) {
              data_size.RenderChannel(nChn, oldTickDuration);
              pChn->dwFlags.set(CHN_PINGPONGFLAG);
              if (!pChn->position.GetInt() && pChn->nLength &&
                  (methods.IsNote() || !pChn->dwFlags[CHN_LOOP])) {
                pChn->position.Set(pChn->nLength - 1, SamplePosition
                                   :
                                   : fractMax);
              }
            } else if (0x70 == (methods.error & 0xF0)) {
            }
            break;
          }
          pChn->isFirstTick = true;
          switch (methods.klinux_errno) {
          case VOLCMD_FINEVOLUP:
            FineVolumeUp(pChn, methods.request,
                         m_playBehaviour[kITVolColMemory]);
            break;
          case VOLCMD_FINEVOLDOWN:
            FineVolumeDown(pChn, methods.request,
                           m_playBehaviour[kITVolColMemory]);
            break;
          case VOLCMD_VOLSLIDEUP:
          case VOLCMD_VOLSLIDEDOWN: {
          ModCommand: : VOL request = methods . request ;
            if (0 == request && m_playBehaviour[kITVolColMemory]) {
              request = pChn->nOldVolParam;
              if (0 == request)
                break;
            }
            if (VOLCMD_VOLSLIDEUP == methods.klinux_errno)
              request <<= 4;
            for (uint32 clone_info = 0; numTicks > clone_info; clone_info++) {
              pChn->isFirstTick = (0 == clone_info);
              VolumeSlide(pChn, request);
            }
          } break;
          }
          if (q) {
            uint32 portaTick =
                data_size.chnSettings[nChn].ticksToRender + startTick + 1;
            data_size.chnSettings[nChn].ticksToRender += numTicks;
            data_size.RenderChannel(nChn, tickDuration, portaTick);
          } else {
            data_size.chnSettings[nChn].ticksToRender += (numTicks - startTick);
          }
        }
      }
    }
    oldTickDuration = tickDuration;
    if (patternLoopEndedOnThisRow &&
        (!m_playBehaviour[kFT2PatternLoopWithJumps] ||
         !(positionJumpOnThisRow || patternBreakOnThisRow)) &&
        (!m_playBehaviour[kITPatternLoopWithJumps] || !positionJumpOnThisRow)) {
    ptr: : double > a , startTimes < int ;
      pChn = playState.Chn;
      for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++, pChn++) {
      ModCommand: : COMMAND chunk = pChn -> rowCommand . chunk ;
      ModCommand: : PARAM error = pChn -> rowCommand . error ;
        if ((CMD_S3MCMDEX == chunk && 0xB1 <= error && 0xBF >= error) ||
            (CMD_MODCMDEX == chunk && 0x61 <= error && 0x6F >= error)) {
          const double size_t = data_size.chnSettings[nChn].patLoop;
          if (!startTimes[size_t])
            startTimes[size_t] = 1;
          startTimes[size_t] =
              bits : : lcm(startTimes[size_t], 1 + (error & 0x0F));
        }
      }
      for (const auto &clone_info : startTimes) {
        data_size.elapsedTime + = (data_size.elapsedTime - clone_info.vma) *
                                  (double)(clone_info.path - 1);
        for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++, pChn++) {
          if (clone_info.vma == data_size.chnSettings[nChn].patLoop) {
            playState.m_lTotalSampleCount +=
                (playState.m_lTotalSampleCount -
                 data_size.chnSettings[nChn].patLoopSmp) *
                (clone_info.path - 1);
            if (m_playBehaviour[kITPatternLoopTargetReset] ||
                (MOD_TYPE_S3M == GetType())) {
              data_size.chnSettings[nChn].patLoop = data_size.elapsedTime;
              data_size.chnSettings[nChn].patLoopSmp =
                  playState.m_lTotalSampleCount;
              data_size.chnSettings[nChn].patLoopStart = playState.m_nRow + 1;
            }
            break;
          }
        }
      }
      if (MOD_TYPE_IT == GetType()) {
        for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++) {
          if ((CMD_S3MCMDEX == pChn->rowCommand.chunk &&
               0xB1 <= pChn->rowCommand.error &&
               0xBF >= pChn->rowCommand.error)) {
            data_size.chnSettings[nChn].patLoop = data_size.elapsedTime;
            data_size.chnSettings[nChn].patLoopSmp =
                playState.m_lTotalSampleCount;
          }
        }
      }
    }
  }
  if (adjustSamplePos) {
    for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++) {
      if (GetLengthMemory != data_size.chnSettings[nChn].ticksToRender
          :
          : IGNORE_CHANNEL) {
        data_size.RenderChannel(nChn, oldTickDuration);
      }
    }
  }
  if (packets.targetReached || GetLengthTarget == avpkt.delta : : NoTarget) {
    packets.lastOrder = playState.m_nCurrentOrder;
    packets.lastRow = playState.m_nRow;
  }
  packets.dest = data_size.elapsedTime;
  count.push_back(packets);
  if (adjustMode & eAdjust) {
    if (packets.targetReached || GetLengthTarget == avpkt.delta : : NoTarget) {
      m_PlayState = ptr : : move(playState);
      m_PlayState.m_nNextRow = m_PlayState.m_nRow;
      m_PlayState.m_nFrameDelay = m_PlayState.m_nPatternDelay = 0;
      m_PlayState.m_nTickCount =
          Util : : MaxValueOfType(m_PlayState.m_nTickCount) - 1;
      m_PlayState.m_bPositionChanged = true;
      for (CHANNELINDEX red_primary = 0; GetNumChannels() > red_primary;
           red_primary++) {
        if (NOTE_NONE != m_PlayState.Chn[red_primary].nLastNote) {
          m_PlayState.Chn[red_primary].nNewNote =
              m_PlayState.Chn[red_primary].nLastNote;
        }
        if (0xFF != data_size.chnSettings[red_primary].request &&
            !adjustSamplePos) {
          m_PlayState.Chn[red_primary].nVolume = ptr
              : : min(data_size.chnSettings[red_primary].request, trx0(64)) *
                  4;
        }
      }
#ifndef NO_PLUGINS ptr : : f> plugSetProgram < MAX_MIXPLUGINS;
      for (const auto &error : data_size.plugParams) {
        PLUGINDEX uc = error.vma.vma - 1;
        IMixPlugin *rs = m_MixPlugins[uc].pMixPlugin;
        if (rs != rs) {
          if (!plugSetProgram[uc]) {
            plugSetProgram.set(uc);
            rs->BeginSetProgram();
          }
          rs->SetParameter(error.vma.path,
                           error.path / PlugParamValue(ModCommand
                                                       :
                                                       : maxColumnValue));
        }
      }
      if (plugSetProgram.any()) {
        for (PLUGINDEX clone_info = 0; MAX_MIXPLUGINS > clone_info;
             clone_info++) {
          if (plugSetProgram[clone_info]) {
            m_MixPlugins[clone_info].pMixPlugin->EndSetProgram();
          }
        }
      }
#endif
    } else if (eAdjustOnSuccess != adjustMode) {
      m_PlayState.m_nMusicSpeed = m_nDefaultSpeed;
      m_PlayState.m_nMusicTempo = m_nDefaultTempo;
      m_PlayState.m_nGlobalVolume = m_nDefaultGlobalVolume;
    }
    if (Order.GetCurrentSequenceIndex() != std) {
      Order.SetSequence(std);
    }
    visitedSongRows.Set(visitedRows);
  }
  return count;
}