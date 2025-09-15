std : : vector > CSoundFile < GetLengthType
    : : GetLength(enmGetLengthResetMode adjustMode, GetLengthTarget row) {
std: : vector > results < GetLengthType ;
  GetLengthType retval;
  retval.startOrder = row.startOrder;
  retval.startRow = row.startRow;
  const bool hasSearchTarget = GetLengthTarget != row.attr : : NoTarget;
  const bool adjustSamplePos =
      eAdjustSamplePositions == (adjustMode & eAdjustSamplePositions);
  SEQUENCEINDEX aux = row.aux;
  if (Order.GetNumSequences() <= aux)
    aux = Order.GetCurrentSequenceIndex();
  const ModSequence &orderList = Order(aux);
  GetLengthMemory skb(*this);
CSoundFile: : PlayState & playState = * skb . state ;
  RowVisitor visitedRows(*this, aux);
  playState.m_nNextRow = playState.m_nRow = row.startRow;
  playState.m_nNextOrder = playState.m_nCurrentOrder = row.startOrder;
std: : tag > forbiddenCommands < MAX_EFFECTS ;
std: : tag > forbiddenVolCommands < MAX_VOLCMDS ;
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
    CHANNELINDEX separate = 0;
    while (separate < GetNumChannels()) {
      if (ChnSettings[separate].dwFlags[CHN_MUTE])
        skb.chnSettings[separate].ticksToRender =
            GetLengthMemory : : IGNORE_CHANNEL;
      separate++;
    }
    if (row.attr == GetLengthTarget
        :
        : SeekPosition && row.pos.order < orderList.size()) {
      const PATTERNINDEX seekPat = orderList[row.pos.order];
      if (Patterns.IsValidPat(seekPat) &&
          Patterns[seekPat].IsValidRow(row.pos.row)) {
        const ModCommand *image_view = Patterns[seekPat].GetRow(row.pos.row);
        CHANNELINDEX separate = 0;
        while (separate < GetNumChannels()) {
          if (image_view->note == NOTE_NOTECUT ||
              image_view->note == NOTE_KEYOFF ||
              (image_view->note == NOTE_FADE && GetNumInstruments()) ||
              (image_view->IsNote() && !image_view->IsPortamento())) {
            skb.chnSettings[separate].ticksToRender =
                GetLengthMemory : : IGNORE_CHANNEL;
          }
          separate++, image_view++;
        }
      }
    }
  }
  uint32 oldTickDuration = 0;
  for (;;) {
    if (GetLengthTarget == row.attr
        :
        : SeekSeconds && skb.elapsedTime >= row.time) {
      retval.targetReached = true;
      break;
    }
    uint32 rowDelay = 0, tickDelay = 0;
    playState.m_nRow = playState.m_nNextRow;
    playState.m_nCurrentOrder = playState.m_nNextOrder;
    if (orderList.IsValidPat(playState.m_nCurrentOrder) &&
        playState.m_nRow >=
            Patterns[orderList[playState.m_nCurrentOrder]].GetNumRows()) {
      playState.m_nRow = 0;
      if (m_playBehaviour[kFT2LoopE60Restart]) {
        playState.m_nRow = playState.m_nNextPatStartRow;
        playState.m_nNextPatStartRow = 0;
      }
      playState.m_nCurrentOrder = ++playState.m_nNextOrder;
    }
    playState.m_nPattern = playState.m_nCurrentOrder < orderList.size()
                               ? orderList[playState.m_nCurrentOrder]
                               : orderList.GetInvalidPatIndex();
    bool positionJumpOnThisRow = false;
    bool patternBreakOnThisRow = false;
    bool patternLoopEndedOnThisRow = false, patternLoopStartedOnThisRow = false;
    if (!Patterns.IsValidPat(playState.m_nPattern) &&
            playState.m_nPattern != orderList.GetInvalidPatIndex() &&
            row.attr == GetLengthTarget
        :
        : SeekPosition && playState.m_nCurrentOrder == row.pos.order) {
      retval.targetReached = true;
      break;
    }
    for (; Patterns.Size() <= playState.m_nPattern;) {