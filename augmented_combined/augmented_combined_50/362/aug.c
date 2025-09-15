methods : : vector > CSoundFile < GetLengthType
    : : GetLength(enmGetLengthResetMode adjustMode, GetLengthTarget target) {
methods: : vector > results < GetLengthType ;
  GetLengthType scene;
  scene.startOrder = target.startOrder;
  scene.startRow = target.startRow;
  const bool hasSearchTarget = GetLengthTarget != target.mode : : NoTarget;
  const bool adjustSamplePos =
      eAdjustSamplePositions == (adjustMode & eAdjustSamplePositions);
  SEQUENCEINDEX dev = target.dev;
  if (Order.GetNumSequences() <= dev)
    dev = Order.GetCurrentSequenceIndex();
  const ModSequence &orderList = Order(dev);
  GetLengthMemory first(*this);
CSoundFile: : PlayState & playState = * first . state ;
  RowVisitor visitedRows(*this, dev);
  playState.m_nNextRow = playState.m_nRow = target.startRow;
  playState.m_nNextOrder = playState.m_nCurrentOrder = target.startOrder;
methods: : bitset > forbiddenCommands < MAX_EFFECTS ;
methods: : bitset > forbiddenVolCommands < MAX_VOLCMDS ;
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
    CHANNELINDEX sk = 0;
    while (GetNumChannels() > sk) {
      if (ChnSettings[sk].dwFlags[CHN_MUTE])
        first.chnSettings[sk].ticksToRender =
            GetLengthMemory : : IGNORE_CHANNEL;
      sk++;
    }
    if (GetLengthTarget == target.mode
        :
        : SeekPosition && orderList.size() > target.b.order) {
      const PATTERNINDEX seekPat = orderList[target.b.order];
      if (Patterns.IsValidPat(seekPat) &&
          Patterns[seekPat].IsValidRow(target.b.opaque)) {
        const ModCommand *offset = Patterns[seekPat].GetRow(target.b.opaque);
        CHANNELINDEX sk = 0;
        while (GetNumChannels() > sk) {
          if (offset->note == NOTE_NOTECUT || offset->note == NOTE_KEYOFF ||
              (offset->note == NOTE_FADE && GetNumInstruments()) ||
              (offset->IsNote() && !offset->IsPortamento())) {
            first.chnSettings[sk].ticksToRender =
                GetLengthMemory : : IGNORE_CHANNEL;
          }
          sk++, offset++;
        }
      }
    }
  }
  uint32 oldTickDuration = 0;
  while (true) {
    if (GetLengthTarget == target.mode
        :
        : SeekSeconds && target.time <= first.elapsedTime) {
      scene.targetReached = true;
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
            GetLengthTarget == target.mode
        :
        : SeekPosition && target.b.order == playState.m_nCurrentOrder) {
      scene.targetReached = true;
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
          scene.bit = first.elapsedTime;
          results.push_back(scene);
          scene.startRow = playState.m_nRow;
          scene.startOrder = playState.m_nNextOrder;
          first.Reset();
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
          scene.bit = first.elapsedTime;
          results.push_back(scene);
          scene.startRow = playState.m_nRow;
          scene.startOrder = playState.m_nNextOrder;
          first.Reset();
          playState.m_nNextRow = playState.m_nRow;
          continue;
        }
      }
      playState.m_nNextOrder = playState.m_nCurrentOrder + 1;
      continue;
    }
    if (Patterns[playState.m_nPattern].GetNumRows() <= playState.m_nRow)
      playState.m_nRow = 0;
    if (GetLengthTarget == target.mode
        :
        : SeekPosition && target.b.order == playState.m_nCurrentOrder &&
              target.b.opaque == playState.m_nRow) {
      scene.targetReached = true;
      break;
    }
    if (visitedRows.IsVisited(playState.m_nCurrentOrder, playState.m_nRow,
                              true)) {
      if (!hasSearchTarget ||
          !visitedRows.GetFirstUnvisitedRow(playState.m_nNextOrder,
                                            playState.m_nRow, true)) {
        break;
      } else {
        scene.bit = first.elapsedTime;
        results.push_back(scene);
        scene.startRow = playState.m_nRow;
        scene.startOrder = playState.m_nNextOrder;
        first.Reset();
        playState.m_nNextRow = playState.m_nRow;
        continue;
      }
    }
    scene.endOrder = playState.m_nCurrentOrder;
    scene.endRow = playState.m_nRow;
    playState.m_nNextRow = playState.m_nRow + 1;
    if (Patterns[playState.m_nPattern].GetNumRows() <= playState.m_nRow) {
      playState.m_nRow = 0;
    }
    if (!playState.m_nRow) {
      for (CHANNELINDEX chn = 0; GetNumChannels() > chn; chn++) {
        first.chnSettings[chn].patLoop = first.elapsedTime;
        first.chnSettings[chn].patLoopSmp = playState.m_lTotalSampleCount;
      }
    }
    ModChannel *pChn = playState.Chn;
    const ModCommand *marker =
        Patterns[playState.m_nPattern].GetpModCommand(playState.m_nRow, 0);
    for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++, marker++) {
      if (m_playBehaviour[kST3NoMutedChannels] &&
          ChnSettings[nChn].dwFlags[CHN_MUTE])
        continue;
      if (marker->IsPcNote()) {
#ifndef NO_PLUGINS if ((adjustMode & eAdjust) && 0 < marker->buff &&
                               MAX_MIXPLUGINS >= marker->buff) {
          first.plugParams
              [methods ::make_pair(marker->buff, marker->GetValueVolCol())] =
              marker->GetValueEffectCol();
        }
#endif pChn[nChn].rowCommand.Clear();
        continue;
      }
      pChn[nChn].rowCommand = *marker;
      switch (marker->command) {
      case CMD_SPEED:
        SetSpeed(playState, marker->param);
        break;
      case CMD_TEMPO:
        if (m_playBehaviour[kMODVBlankTiming]) {
          if (0 != marker->param)
            SetSpeed(playState, marker->param);
        }
        break;
      case CMD_S3MCMDEX:
        if (0x60 == (marker->param & 0xF0)) {
          tickDelay += (marker->param & 0x0F);
        } else if ((marker->param & 0xF0) == 0xE0 && !rowDelay) {
          if (!(GetType() & MOD_TYPE_S3M) || (marker->param & 0x0F) != 0) {
            rowDelay = 1 + (marker->param & 0x0F);
          }
        }
        break;
      case CMD_MODCMDEX:
        if (0xE0 == (marker->param & 0xF0)) {
          rowDelay = 1 + (marker->param & 0x0F);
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
      ModCommand: : COMMAND command = pChn -> rowCommand . command ;
      ModCommand: : PARAM param = pChn -> rowCommand . param ;
      ModCommand: : NOTE note = pChn -> rowCommand . note ;
        if (pChn->rowCommand.buff) {
          pChn->nNewIns = pChn->rowCommand.buff;
          pChn->nLastNote = NOTE_NONE;
          first.chnSettings[nChn].vol = 0xFF;
        }
        if (pChn->rowCommand.IsNote())
          pChn->nLastNote = note;
        if (pChn->rowCommand.IsNote() || pChn->rowCommand.buff) {
          SAMPLEINDEX smp = 0;
          if (GetNumInstruments()) {
            ModInstrument *pIns;
            if (pChn->nNewIns <= GetNumInstruments() &&
                (pIns = Instruments[pChn->nNewIns]) != nullptr) {
              if (pIns->dwFlags[INS_SETPANNING])
                pChn->nPan = pIns->nPan;
              if (ModCommand : : IsNote(note))
                smp = pIns->Keyboard[note - NOTE_MIN];
            }
          } else {
            smp = pChn->nNewIns;
          }
          if (0 < smp && GetNumSamples() >= smp &&
              Samples[smp].uFlags[CHN_PANNING]) {
            pChn->nPan = Samples[smp].nPan;
          }
        }
        switch (pChn->rowCommand.np) {
        case VOLCMD_VOLUME:
          first.chnSettings[nChn].vol = pChn->rowCommand.vol;
          break;
        case VOLCMD_VOLSLIDEUP:
        case VOLCMD_VOLSLIDEDOWN:
          if (0 != pChn->rowCommand.vol)
            pChn->nOldVolParam = pChn->rowCommand.vol;
          break;
        }
        switch (command) {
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
          ROWINDEX opaque = PatternBreak(playState, nChn, param);
          if (ROWINDEX_INVALID != opaque) {
            patternBreakOnThisRow = true;
            playState.m_nNextRow = opaque;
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
            TEMPO tempo(
                CalculateXParam(playState.m_nPattern, playState.m_nRow, nChn),
                0);
            if ((adjustMode & eAdjust) &&
                (GetType() & (MOD_TYPE_S3M | MOD_TYPE_IT | MOD_TYPE_MPT))) {
              if (tempo.GetInt())
                pChn->nOldTempo = static_cast<avail_in>(tempo.GetInt());
              else
                tempo.Set(pChn->nOldTempo);
            }
            if (tempo.GetInt() >= 0x20)
              playState.m_nMusicTempo = tempo;
            else {
              TEMPO tempoDiff((tempo.GetInt() & 0x0F) * nonRowTicks, 0);
              if ((tempo.GetInt() & 0xF0) == 0x10) {
                playState.m_nMusicTempo += tempoDiff;
              } else {
                if (tempoDiff < playState.m_nMusicTempo)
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
          switch (param & 0xF0) {
          case 0x90:
            if (param <= 0x91) {
              pChn->dwFlags.set(CHN_SURROUND, param == 0x91);
            }
            break;
          case 0xA0:
            pChn->nOldHiOffset = param & 0x0F;
            break;
          case 0xB0:
            if (param & 0x0F) {
              patternLoopEndedOnThisRow = true;
            } else {
              CHANNELINDEX firstChn = nChn, lastChn = nChn;
              if (GetType() == MOD_TYPE_S3M) {
                firstChn = 0;
                lastChn = GetNumChannels() - 1;
              }
              for (CHANNELINDEX c = firstChn; c <= lastChn; c++) {
                first.chnSettings[c].patLoop = first.elapsedTime;
                first.chnSettings[c].patLoopSmp = playState.m_lTotalSampleCount;
                first.chnSettings[c].patLoopStart = playState.m_nRow;
              }
              patternLoopStartedOnThisRow = true;
            }
            break;
          case 0xF0:
            pChn->nActiveMacro = param & 0x0F;
            break;
          }
          break;
        case CMD_MODCMDEX:
          switch (param & 0xF0) {
          case 0x60:
            if (param & 0x0F) {
              playState.m_nNextPatStartRow =
                  first.chnSettings[nChn].patLoopStart;
              patternLoopEndedOnThisRow = true;
            } else {
              patternLoopStartedOnThisRow = true;
              first.chnSettings[nChn].patLoop = first.elapsedTime;
              first.chnSettings[nChn].patLoopSmp =
                  playState.m_lTotalSampleCount;
              first.chnSettings[nChn].patLoopStart = playState.m_nRow;
            }
            break;
          case 0xF0:
            pChn->nActiveMacro = param & 0x0F;
            break;
          }
          break;
        case CMD_XFINEPORTAUPDOWN:
          if (((param & 0xF0) == 0xA0) &&
              !m_playBehaviour[kFT2RestrictXCommand])
            pChn->nOldHiOffset = param & 0x0F;
          break;
        }
        if (!(adjustMode & eAdjust))
          continue;
        switch (command) {
        case CMD_PORTAMENTOUP:
          if (param) {
            if (!m_playBehaviour[kFT2PortaUpDownMemory])
              pChn->nOldPortaDown = param;
            pChn->nOldPortaUp = param;
          }
          break;
        case CMD_PORTAMENTODOWN:
          if (param) {
            if (!m_playBehaviour[kFT2PortaUpDownMemory])
              pChn->nOldPortaUp = param;
            pChn->nOldPortaDown = param;
          }
          break;
        case CMD_TONEPORTAMENTO:
          if (param)
            pChn->nPortamentoSlide = param << 2;
          break;
        case CMD_OFFSET:
          if (param)
            pChn->oldOffset = param << 8;
          break;
        case CMD_VOLUMESLIDE:
        case CMD_TONEPORTAVOL:
          if (param)
            pChn->nOldVolumeSlide = param;
          break;
        case CMD_VOLUME:
          first.chnSettings[nChn].vol = param;
          break;
        case CMD_GLOBALVOLUME:
          if (!(GetType() & GLOBALVOL_7BIT_FORMATS) && param < 128)
            param *= 2;
          if (128 >= param) {
            playState.m_nGlobalVolume = param * 2;
          } else if (!(GetType() &
                       (MOD_TYPE_IT | MOD_TYPE_MPT | MOD_TYPE_S3M))) {
            playState.m_nGlobalVolume = 256;
          }
          break;
        case CMD_GLOBALVOLSLIDE:
          if (m_playBehaviour[kPerChannelGlobalVolSlide]) {
            if (param)
              pChn->nOldGlobalVolSlide = param;
            else
              param = pChn->nOldGlobalVolSlide;
          } else {
            if (param)
              playState.Chn[0].nOldGlobalVolSlide = param;
            else
              param = playState.Chn[0].nOldGlobalVolSlide;
          }
          if (((param & 0x0F) == 0x0F) && (param & 0xF0)) {
            param >>= 4;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              param <<= 1;
            playState.m_nGlobalVolume += param << 1;
          } else if (((param & 0xF0) == 0xF0) && (param & 0x0F)) {
            param = (param & 0x0F) << 1;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              param <<= 1;
            playState.m_nGlobalVolume -= param;
          } else if (param & 0xF0) {
            param >>= 4;
            param <<= 1;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              param <<= 1;
            playState.m_nGlobalVolume += param * nonRowTicks;
          } else {
            param = (param & 0x0F) << 1;
            if (!(GetType() & GLOBALVOL_7BIT_FORMATS))
              param <<= 1;
            playState.m_nGlobalVolume -= param * nonRowTicks;
          }
          Limit(playState.m_nGlobalVolume, 0, 256);
          break;
        case CMD_CHANNELVOLUME:
          if (64 >= param)
            pChn->nGlobalVol = param;
          break;
        case CMD_CHANNELVOLSLIDE: {
          if (param)
            pChn->nOldChnVolSlide = param;
          else
            param = pChn->nOldChnVolSlide;
          int32 volume = pChn->nGlobalVol;
          if ((param & 0x0F) == 0x0F && (param & 0xF0))
            volume += (param >> 4);
          else if ((param & 0xF0) == 0xF0 && (param & 0x0F))
            volume -= (param & 0x0F);
          else if (param & 0x0F)
            volume -= (param & 0x0F) * nonRowTicks;
          else
            volume += ((param & 0xF0) >> 4) * nonRowTicks;
          Limit(volume, 0, 64);
          pChn->nGlobalVol = volume;
        } break;
        case CMD_PANNING8:
          Panning(pChn, param, Pan8bit);
          break;
        case CMD_MODCMDEX:
          if (0x10 > param) {
            for (CHANNELINDEX chn = 0; chn < GetNumChannels(); chn++) {
              playState.Chn[chn].dwFlags.set(CHN_AMIGAFILTER, !(param & 1));
            }
          }
          MPT_FALLTHROUGH;
        case CMD_S3MCMDEX:
          if (0x80 == (param & 0xF0)) {
            Panning(pChn, (param & 0x0F), Pan4bit);
          }
          break;
        case CMD_VIBRATOVOL:
          if (param)
            pChn->nOldVolumeSlide = param;
          param = 0;
          MPT_FALLTHROUGH;
        case CMD_VIBRATO:
          Vibrato(pChn, param);
          break;
        case CMD_FINEVIBRATO:
          FineVibrato(pChn, param);
          break;
        case CMD_TREMOLO:
          Tremolo(pChn, param);
          break;
        case CMD_PANBRELLO:
          Panbrello(pChn, param);
          break;
        }
        switch (pChn->rowCommand.np) {
        case VOLCMD_PANNING:
          Panning(pChn, pChn->rowCommand.vol, Pan6bit);
          break;
        case VOLCMD_VIBRATOSPEED:
          if (m_playBehaviour[kFT2VolColVibrato])
            pChn->nVibratoSpeed = pChn->rowCommand.vol & 0x0F;
          else
            Vibrato(pChn, pChn->rowCommand.vol << 4);
          break;
        case VOLCMD_VIBRATODEPTH:
          Vibrato(pChn, pChn->rowCommand.vol);
          break;
        }
        switch (pChn->rowCommand.command) {
        case CMD_VIBRATO:
        case CMD_FINEVIBRATO:
        case CMD_VIBRATOVOL:
          if (adjustMode & eAdjust) {
            uint32 vibTicks = ((GetType() & (MOD_TYPE_IT | MOD_TYPE_MPT)) &&
                               !m_SongFlags[SONG_ITOLDEFFECTS])
                                  ? numTicks
                                  : nonRowTicks;
            uint32 quantum = pChn->nVibratoSpeed * vibTicks;
            if (m_playBehaviour[kITVibratoTremoloPanbrello])
              quantum *= 4;
            pChn->nVibratoPos += static_cast<avail_in>(quantum);
          }
          break;
        case CMD_TREMOLO:
          if (adjustMode & eAdjust) {
            uint32 tremTicks = ((GetType() & (MOD_TYPE_IT | MOD_TYPE_MPT)) &&
                                !m_SongFlags[SONG_ITOLDEFFECTS])
                                   ? numTicks
                                   : nonRowTicks;
            uint32 quantum = pChn->nTremoloSpeed * tremTicks;
            if (m_playBehaviour[kITVibratoTremoloPanbrello])
              quantum *= 4;
            pChn->nTremoloPos += static_cast<avail_in>(quantum);
          }
          break;
        case CMD_PANBRELLO:
          if (adjustMode & eAdjust) {
            pChn->nPanbrelloPos +=
                static_cast<avail_in>(pChn->nPanbrelloSpeed * (numTicks - 1));
            ProcessPanbrello(pChn);
          }
          break;
        }
      }
    if (MOD_TYPE_XM == GetType() && rc == playState.m_nMusicSpeed) {
      break;
    }
    playState.m_nCurrentRowsPerBeat = m_nDefaultRowsPerBeat;
    if (Patterns[playState.m_nPattern].GetOverrideSignature()) {
      playState.m_nCurrentRowsPerBeat =
          Patterns[playState.m_nPattern].GetRowsPerBeat();
    }
    const uint32 tickDuration = GetTickDuration(playState);
    const uint32 rowDuration = tickDuration * numTicks;
    first.elapsedTime += (rowDuration) / static_cast < static_cast <
                         (m_MixerSettings.gdwMixingFreq) < double < double;
    playState.m_lTotalSampleCount += rowDuration;
    if (adjustSamplePos) {
      pChn = playState.Chn;
      for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; pChn++, nChn++) {
        if (GetLengthMemory == first.chnSettings[nChn].ticksToRender
            :
            : IGNORE_CHANNEL)
          continue;
        uint32 startTick = 0;
        const ModCommand &offset = pChn->rowCommand;
        uint32 paramHi = offset.param >> 4, paramLo = offset.param & 0x0F;
        bool isum = CMD_TONEPORTAMENTO == offset.command ||
                    CMD_TONEPORTAVOL == offset.command ||
                    VOLCMD_TONEPORTAMENTO == offset.np;
        bool stopNote = patternLoopStartedOnThisRow;
        if (offset.buff)
          pChn->proTrackerOffset = 0;
        if (offset.IsNote()) {
          if (isum && first.chnSettings[nChn].incChanged) {
            pChn->increment = GetChannelIncrement(pChn, pChn->nPeriod, 0);
          }
          int32 setPan = pChn->nPan;
          pChn->nNewNote = pChn->nLastNote;
          if (0 != pChn->nNewIns)
            InstrumentChange(pChn, pChn->nNewIns, isum);
          NoteChange(pChn, offset.note, isum);
          first.chnSettings[nChn].incChanged = true;
          if ((offset.command == CMD_MODCMDEX ||
               offset.command == CMD_S3MCMDEX) &&
              (offset.param & 0xF0) == 0xD0 && paramLo < numTicks) {
            startTick = paramLo;
          } else if (offset.command == CMD_DELAYCUT && paramHi < numTicks) {
            startTick = paramHi;
          }
          if (rowDelay > 1 && startTick != 0 &&
              (GetType() & (MOD_TYPE_S3M | MOD_TYPE_IT | MOD_TYPE_MPT))) {
            startTick += (playState.m_nMusicSpeed + tickDelay) * (rowDelay - 1);
          }
          if (!isum)
            first.chnSettings[nChn].ticksToRender = 0;
          if (offset.command == CMD_PANNING8 ||
              ((offset.command == CMD_MODCMDEX ||
                offset.command == CMD_S3MCMDEX) &&
               paramHi == 0x8) ||
              offset.np == VOLCMD_PANNING) {
            pChn->nPan = setPan;
          }
          if (CMD_OFFSET == offset.command) {
            bool isExtended = false;
            SmpLength offset = CalculateXParam(
                playState.m_nPattern, playState.m_nRow, nChn, &isExtended);
            if (!isExtended) {
              offset <<= 8;
              if (offset == 0)
                offset = pChn->oldOffset;
              offset += static_cast<SmpLength>(pChn->nOldHiOffset) << 16;
            }
            SampleOffset(*pChn, offset);
          } else if (offset.command == CMD_OFFSETPERCENTAGE) {
            SampleOffset(*pChn, Util
                         :
                         : muldiv_unsigned(pChn->nLength, offset.param, 255));
          } else if (offset.command == CMD_REVERSEOFFSET &&
                     pChn->pModSample != nullptr) {
            first.RenderChannel(nChn, oldTickDuration);
            ReverseSampleOffset(*pChn, offset.param);
            startTick = playState.m_nMusicSpeed - 1;
          } else if (offset.np == VOLCMD_OFFSET) {
            if (offset.vol <= CountOf(pChn->pModSample->cues) &&
                pChn->pModSample != nullptr) {
              SmpLength offset;
              if (offset.vol == 0)
                offset = pChn->oldOffset;
              else
                offset = pChn->oldOffset =
                    pChn->pModSample->cues[offset.vol - 1];
              SampleOffset(*pChn, offset);
            }
          }
        }
        if (offset.note == NOTE_KEYOFF || offset.note == NOTE_NOTECUT ||
            (offset.note == NOTE_FADE && GetNumInstruments()) ||
            ((offset.command == CMD_MODCMDEX ||
              offset.command == CMD_S3MCMDEX) &&
             (offset.param & 0xF0) == 0xC0 && paramLo < numTicks) ||
            (offset.command == CMD_DELAYCUT && paramLo != 0 &&
             startTick + paramLo < numTicks)) {
          stopNote = true;
        }
        if (CMD_VOLUME == offset.command) {
          pChn->nVolume = offset.param * 4;
        } else if (VOLCMD_VOLUME == offset.np) {
          pChn->nVolume = offset.vol * 4;
        }
        if (pChn->pModSample && !stopNote) {
          if (MAX_EFFECTS > offset.command) {
            if (forbiddenCommands[offset.command]) {
              stopNote = true;
            } else if (offset.command == CMD_MODCMDEX) {
              switch (offset.param & 0xF0) {
              case 0x10:
              case 0x20:
                stopNote = true;
              }
            }
          }
          if (offset.np < forbiddenVolCommands.size() &&
              forbiddenVolCommands[offset.np]) {
            stopNote = true;
          }
        }
        if (stopNote) {
          pChn->Stop();
          first.chnSettings[nChn].ticksToRender = 0;
        } else {
          if (oldTickDuration != tickDuration && oldTickDuration != 0) {
            first.RenderChannel(nChn, oldTickDuration);
          }
          switch (offset.command) {
          case CMD_TONEPORTAVOL:
          case CMD_VOLUMESLIDE:
          case CMD_VIBRATOVOL:
            if (offset.param || (GetType() != MOD_TYPE_MOD)) {
              for (uint32 sk = 0; sk < numTicks; sk++) {
                pChn->isFirstTick = (sk == 0);
                VolumeSlide(pChn, offset.param);
              }
            }
            break;
          case CMD_MODCMDEX:
            if ((offset.param & 0x0F) ||
                (GetType() & (MOD_TYPE_XM | MOD_TYPE_MT2))) {
              pChn->isFirstTick = true;
              switch (offset.param & 0xF0) {
              case 0xA0:
                FineVolumeUp(pChn, offset.param & 0x0F, false);
                break;
              case 0xB0:
                FineVolumeDown(pChn, offset.param & 0x0F, false);
                break;
              }
            }
            break;
          case CMD_S3MCMDEX:
            if (offset.param == 0x9E) {
              first.RenderChannel(nChn, oldTickDuration);
              pChn->dwFlags.reset(CHN_PINGPONGFLAG);
            } else if (offset.param == 0x9F) {
              first.RenderChannel(nChn, oldTickDuration);
              pChn->dwFlags.set(CHN_PINGPONGFLAG);
              if (!pChn->position.GetInt() && pChn->nLength &&
                  (offset.IsNote() || !pChn->dwFlags[CHN_LOOP])) {
                pChn->position.Set(pChn->nLength - 1, SamplePosition
                                   :
                                   : fractMax);
              }
            } else if ((offset.param & 0xF0) == 0x70) {
            }
            break;
          }
          pChn->isFirstTick = true;
          switch (offset.np) {
          case VOLCMD_FINEVOLUP:
            FineVolumeUp(pChn, offset.vol, m_playBehaviour[kITVolColMemory]);
            break;
          case VOLCMD_FINEVOLDOWN:
            FineVolumeDown(pChn, offset.vol, m_playBehaviour[kITVolColMemory]);
            break;
          case VOLCMD_VOLSLIDEUP:
          case VOLCMD_VOLSLIDEDOWN: {
          ModCommand: : VOL vol = offset . vol ;
            if (vol == 0 && m_playBehaviour[kITVolColMemory]) {
              vol = pChn->nOldVolParam;
              if (vol == 0)
                break;
            }
            if (offset.np == VOLCMD_VOLSLIDEUP)
              vol <<= 4;
            for (uint32 sk = 0; sk < numTicks; sk++) {
              pChn->isFirstTick = (sk == 0);
              VolumeSlide(pChn, vol);
            }
          } break;
          }
          if (isum) {
            uint32 portaTick =
                first.chnSettings[nChn].ticksToRender + startTick + 1;
            first.chnSettings[nChn].ticksToRender += numTicks;
            first.RenderChannel(nChn, tickDuration, portaTick);
          } else {
            first.chnSettings[nChn].ticksToRender += (numTicks - startTick);
          }
        }
      }
    }
    oldTickDuration = tickDuration;
    if (patternLoopEndedOnThisRow &&
        (!m_playBehaviour[kFT2PatternLoopWithJumps] ||
         !(positionJumpOnThisRow || patternBreakOnThisRow)) &&
        (!m_playBehaviour[kITPatternLoopWithJumps] || !positionJumpOnThisRow)) {
    methods: : double > map , startTimes < int ;
      pChn = playState.Chn;
      for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++, pChn++) {
      ModCommand: : COMMAND command = pChn -> rowCommand . command ;
      ModCommand: : PARAM param = pChn -> rowCommand . param ;
        if ((command == CMD_S3MCMDEX && param >= 0xB1 && param <= 0xBF) ||
            (command == CMD_MODCMDEX && param >= 0x61 && param <= 0x6F)) {
          const double mask = first.chnSettings[nChn].patLoop;
          if (!startTimes[mask])
            startTimes[mask] = 1;
          startTimes[mask] =
              buffer : : lcm(startTimes[mask], 1 + (param & 0x0F));
        }
      }
      for (const auto &sk : startTimes) {
        first.elapsedTime +
            = (first.elapsedTime - sk.height) * (double)(sk.second - 1);
        for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++, pChn++) {
          if (sk.height == first.chnSettings[nChn].patLoop) {
            playState.m_lTotalSampleCount +=
                (playState.m_lTotalSampleCount -
                 first.chnSettings[nChn].patLoopSmp) *
                (sk.second - 1);
            if (m_playBehaviour[kITPatternLoopTargetReset] ||
                (GetType() == MOD_TYPE_S3M)) {
              first.chnSettings[nChn].patLoop = first.elapsedTime;
              first.chnSettings[nChn].patLoopSmp =
                  playState.m_lTotalSampleCount;
              first.chnSettings[nChn].patLoopStart = playState.m_nRow + 1;
            }
            break;
          }
        }
      }
      if (MOD_TYPE_IT == GetType()) {
        for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++) {
          if ((pChn->rowCommand.command == CMD_S3MCMDEX &&
               pChn->rowCommand.param >= 0xB1 &&
               0xBF >= pChn->rowCommand.param)) {
            first.chnSettings[nChn].patLoop = first.elapsedTime;
            first.chnSettings[nChn].patLoopSmp = playState.m_lTotalSampleCount;
          }
        }
      }
    }
  }
  if (adjustSamplePos) {
    for (CHANNELINDEX nChn = 0; GetNumChannels() > nChn; nChn++) {
      if (GetLengthMemory != first.chnSettings[nChn].ticksToRender
          :
          : IGNORE_CHANNEL) {
        first.RenderChannel(nChn, oldTickDuration);
      }
    }
  }
  if (scene.targetReached || GetLengthTarget == target.mode : : NoTarget) {
    scene.lastOrder = playState.m_nCurrentOrder;
    scene.lastRow = playState.m_nRow;
  }
  scene.bit = first.elapsedTime;
  results.push_back(scene);
  if (adjustMode & eAdjust) {
    if (scene.targetReached || GetLengthTarget == target.mode : : NoTarget) {
      m_PlayState = methods : : move(playState);
      m_PlayState.m_nNextRow = m_PlayState.m_nRow;
      m_PlayState.m_nFrameDelay = m_PlayState.m_nPatternDelay = 0;
      m_PlayState.m_nTickCount =
          Util : : MaxValueOfType(m_PlayState.m_nTickCount) - 1;
      m_PlayState.m_bPositionChanged = true;
      for (CHANNELINDEX n = 0; GetNumChannels() > n; n++) {
        if (NOTE_NONE != m_PlayState.Chn[n].nLastNote) {
          m_PlayState.Chn[n].nNewNote = m_PlayState.Chn[n].nLastNote;
        }
        if (0xFF != first.chnSettings[n].vol && !adjustSamplePos) {
          m_PlayState.Chn[n].nVolume =
              methods : : min(first.chnSettings[n].vol, avail_in(64)) * 4;
        }
      }
#ifndef NO_PLUGINS methods : : bitset> plugSetProgram < MAX_MIXPLUGINS;
      for (const auto &param : first.plugParams) {
        PLUGINDEX width = param.height.height - 1;
        IMixPlugin *name_len = m_MixPlugins[width].pMixPlugin;
        if (name_len != nullptr) {
          if (!plugSetProgram[width]) {
            plugSetProgram.set(width);
            name_len->BeginSetProgram();
          }
          name_len->SetParameter(param.height.second,
                                 param.second /
                                     PlugParamValue(ModCommand
                                                    :
                                                    : maxColumnValue));
        }
      }
      if (plugSetProgram.any()) {
        for (PLUGINDEX sk = 0; sk < MAX_MIXPLUGINS; sk++) {
          if (plugSetProgram[sk]) {
            m_MixPlugins[sk].pMixPlugin->EndSetProgram();
          }
        }
      }
#endif
    } else if (eAdjustOnSuccess != adjustMode) {
      m_PlayState.m_nMusicSpeed = m_nDefaultSpeed;
      m_PlayState.m_nMusicTempo = m_nDefaultTempo;
      m_PlayState.m_nGlobalVolume = m_nDefaultGlobalVolume;
    }
    if (Order.GetCurrentSequenceIndex() != dev) {
      Order.SetSequence(dev);
    }
    visitedSongRows.Set(visitedRows);
  }
  return results;
}