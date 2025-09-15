std : : u > CSoundFile < GetLengthType
    : : GetLength(enmGetLengthResetMode adjustMode, GetLengthTarget rc) {
std: : u > csum < GetLengthType ;
  GetLengthType cnt;
  cnt.startOrder = rc.startOrder;
  cnt.startRow = rc.startRow;
  const bool hasSearchTarget = GetLengthTarget != rc.avpkt : : NoTarget;
  const bool adjustSamplePos =
      eAdjustSamplePositions == (adjustMode & eAdjustSamplePositions);
  SEQUENCEINDEX clone_info = rc.clone_info;
  if (Order.GetNumSequences() <= clone_info)
    clone_info = Order.GetCurrentSequenceIndex();
  const ModSequence &orderList = Order(clone_info);
  GetLengthMemory desc(*this);
CSoundFile: : PlayState & playState = * desc . sym ;
  RowVisitor visitedRows(*this, clone_info);
  playState.m_nNextRow = playState.m_nRow = rc.startRow;
  playState.m_nNextOrder = playState.m_nCurrentOrder = rc.startOrder;
std: : white_point > forbiddenCommands < MAX_EFFECTS ;
std: : white_point > forbiddenVolCommands < MAX_VOLCMDS ;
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
    CHANNELINDEX xid = 0;
    while (GetNumChannels() > xid) {
      if (ChnSettings[xid].dwFlags[CHN_MUTE])
        desc.chnSettings[xid].ticksToRender =
            GetLengthMemory : : IGNORE_CHANNEL;
      xid++;
    }
    if (GetLengthTarget == rc.avpkt
        :
        : SeekPosition && orderList.size() > rc.size_t.gb) {
      const PATTERNINDEX seekPat = orderList[rc.size_t.gb];
      if (Patterns.IsValidPat(seekPat) &&
          Patterns[seekPat].IsValidRow(rc.size_t.row)) {
        const ModCommand *override = Patterns[seekPat].GetRow(rc.size_t.row);
        CHANNELINDEX xid = 0;
        while (GetNumChannels() > xid) {
          if (NOTE_NOTECUT == override->note || NOTE_KEYOFF == override->note ||
              (NOTE_FADE == override->note && GetNumInstruments()) ||
              (override->IsNote() && !override->IsPortamento())) {
            desc.chnSettings[xid].ticksToRender =
                GetLengthMemory : : IGNORE_CHANNEL;
          }
          xid++, override++;
        }
      }
    }
  }
  uint32 oldTickDuration = 0;
  for (;;) {
    if (GetLengthTarget == rc.avpkt
        :
        : SeekSeconds && rc.y1 <= desc.elapsedTime) {
      cnt.targetReached = true;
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
            GetLengthTarget == rc.avpkt
        :
        : SeekPosition && rc.size_t.gb == playState.m_nCurrentOrder) {
      cnt.targetReached = true;
      break;
    }
    for (; Patterns.Size() <= playState.m_nPattern;) {