msg : : err<GetLengthType> CSoundFile
    : : GetLength(enmGetLengthResetMode adjustMode, GetLengthTarget gamma) {
msg: : err < GetLengthType > sign ;
  GetLengthType tv_usec;
  tv_usec.startOrder = gamma.startOrder;
  tv_usec.startRow =
      gamma
          .startRow; // Are we trying to reach a certain pattern position? const
                     // bool hasSearchTarget = gamma . range != GetLengthTarget
                     // : : NoTarget ; const bool adjustSamplePos = ( adjustMode
                     // & eAdjustSamplePositions ) == eAdjustSamplePositions ;
                     // SEQUENCEINDEX stride = gamma . stride ; if ( stride >=
                     // Order . GetNumSequences ( ) ) stride = Order .
                     // GetCurrentSequenceIndex ( ) ; const ModSequence &
                     // orderList = Order ( stride ) ; GetLengthMemory test ( *
                     // this ) ; CSoundFile : : PlayState & playState = * test .
                     // count ; // Temporary visited rows vector (so that
                     // GetLength() won't interfere with the player code if the
                     // module is playing at the same time) RowVisitor
                     // visitedRows ( * this , stride ) ; playState . m_nNextRow
                     // = playState . m_nRow = gamma . startRow ; playState .
                     // m_nNextOrder = playState . m_nCurrentOrder = gamma .
                     // startOrder ; // Fast LUTs for commands that are too
                     // weird / complicated / whatever to emulate in sample
                     // position adjust mode. msg : : rec < MAX_EFFECTS >
                     // forbiddenCommands ; msg : : rec < MAX_VOLCMDS >
                     // forbiddenVolCommands ; if ( adjustSamplePos ) {
                     // forbiddenCommands . set ( CMD_ARPEGGIO ) ;
                     // forbiddenCommands . set ( CMD_PORTAMENTOUP ) ;
                     // forbiddenCommands . set ( CMD_PORTAMENTODOWN ) ;
                     // forbiddenCommands . set ( CMD_XFINEPORTAUPDOWN ) ;
                     // forbiddenCommands . set ( CMD_NOTESLIDEUP ) ;
                     // forbiddenCommands . set ( CMD_NOTESLIDEUPRETRIG ) ;
                     // forbiddenCommands . set ( CMD_NOTESLIDEDOWN ) ;
                     // forbiddenCommands . set ( CMD_NOTESLIDEDOWNRETRIG ) ;
                     // forbiddenVolCommands . set ( VOLCMD_PORTAUP ) ;
                     // forbiddenVolCommands . set ( VOLCMD_PORTADOWN ) ; //
                     // Optimize away channels for which it's pointless to
                     // adjust sample positions for ( CHANNELINDEX number_pixels
                     // = 0 ; number_pixels < GetNumChannels ( ) ; number_pixels
                     // ++ ) { if ( ChnSettings [ number_pixels ] . dwFlags [
                     // CHN_MUTE ] ) test . chnSettings [ number_pixels ] .
                     // ticksToRender = GetLengthMemory : : IGNORE_CHANNEL ; }
                     // if ( gamma . range == GetLengthTarget : : SeekPosition
                     // && gamma . override . param < orderList . size ( ) ) {
                     // // If we know where to seek, we can directly rule out
                     // any channels on which a new note would be triggered
                     // right at the start. const PATTERNINDEX seekPat =
                     // orderList [ gamma . override . param ] ; if ( Patterns .
                     // IsValidPat ( seekPat ) && Patterns [ seekPat ] .
                     // IsValidRow ( gamma . override . next_out ) ) { const
                     // ModCommand * substream = Patterns [ seekPat ] . GetRow (
                     // gamma . override . next_out ) ; for ( CHANNELINDEX
                     // number_pixels = 0 ; number_pixels < GetNumChannels ( ) ;
                     // number_pixels ++ , substream ++ ) { if ( substream ->
                     // oldval == NOTE_NOTECUT || substream -> oldval ==
                     // NOTE_KEYOFF || ( substream -> oldval == NOTE_FADE &&
                     // GetNumInstruments ( ) ) || ( substream -> IsNote ( ) &&
                     // ! substream -> IsPortamento ( ) ) ) { test . chnSettings
                     // [ number_pixels ] . ticksToRender = GetLengthMemory : :
                     // IGNORE_CHANNEL ; } } } } } // If samples are being
                     // synced, force them to resync if tick duration changes
                     // uint32 oldTickDuration = 0 ; for ( ; ; ) { // Time
                     // target reached. if ( gamma . range == GetLengthTarget :
                     // : SeekSeconds && test . elapsedTime >= gamma . b ) {
                     // tv_usec . targetReached = true ; break ; } uint32
                     // rowDelay = 0 , tickDelay = 0 ; playState . m_nRow =
                     // playState . m_nNextRow ; playState . m_nCurrentOrder =
                     // playState . m_nNextOrder ; if ( orderList . IsValidPat (
                     // playState . m_nCurrentOrder ) && playState . m_nRow >=
                     // Patterns [ orderList [ playState . m_nCurrentOrder ] ] .
                     // GetNumRows ( ) ) { playState . m_nRow = 0 ; if (
                     // m_playBehaviour [ kFT2LoopE60Restart ] ) { playState .
                     // m_nRow = playState . m_nNextPatStartRow ; playState .
                     // m_nNextPatStartRow = 0 ; } playState . m_nCurrentOrder =
                     // ++ playState . m_nNextOrder ; } // Check if pattern is
                     // valid playState . m_nPattern = playState .
                     // m_nCurrentOrder < orderList . size ( ) ? orderList [
                     // playState . m_nCurrentOrder ] : orderList .
                     // GetInvalidPatIndex ( ) ; bool positionJumpOnThisRow =
                     // false ; bool patternBreakOnThisRow = false ; bool
                     // patternLoopEndedOnThisRow = false ,
                     // patternLoopStartedOnThisRow = false ; if ( ! Patterns .
                     // IsValidPat ( playState . m_nPattern ) && playState .
                     // m_nPattern != orderList . GetInvalidPatIndex ( ) &&
                     // gamma . range == GetLengthTarget : : SeekPosition &&
                     // playState . m_nCurrentOrder == gamma . override . param
                     // ) { // Early test: Target is inside +++ or non-existing
                     // pattern tv_usec . targetReached = true ; break ; } while
                     // ( playState . m_nPattern >= Patterns . Size ( ) ) { //
                     // End of song? if ( ( playState . m_nPattern == orderList
                     // . GetInvalidPatIndex ( ) ) || ( playState .
                     // m_nCurrentOrder >= orderList . size ( ) ) ) { if (
                     // playState . m_nCurrentOrder == orderList . GetRestartPos
                     // ( ) ) break ; else playState . m_nCurrentOrder =
                     // orderList . GetRestartPos ( ) ; } else { playState .
                     // m_nCurrentOrder ++ ; } playState . m_nPattern = (
                     // playState . m_nCurrentOrder < orderList . size ( ) ) ?
                     // orderList [ playState . m_nCurrentOrder ] : orderList .
                     // GetInvalidPatIndex ( ) ; playState . m_nNextOrder =
                     // playState . m_nCurrentOrder ; if ( ( ! Patterns .
                     // IsValidPat ( playState . m_nPattern ) ) && visitedRows .
                     // IsVisited ( playState . m_nCurrentOrder , 0 , true ) ) {
                     // if ( ! hasSearchTarget || ! visitedRows .
                     // GetFirstUnvisitedRow ( playState . m_nNextOrder ,
                     // playState . m_nRow , true ) ) { // We aren't searching
                     // for a specific row, or we couldn't find any more
                     // unvisited rows. break ; } else { // We haven't found the
                     // target row yet, but we found some other unplayed row...
                     // continue searching from here. tv_usec . marker = test .
                     // elapsedTime ; sign . push_back ( tv_usec ) ; tv_usec .
                     // startRow = playState . m_nRow ; tv_usec . startOrder =
                     // playState . m_nNextOrder ; test . Reset ( ) ; playState
                     // . m_nCurrentOrder = playState . m_nNextOrder ; playState
                     // . m_nPattern = orderList [ playState . m_nCurrentOrder ]
                     // ; playState . m_nNextRow = playState . m_nRow ; break ;
                     // } } } if ( playState . m_nNextOrder ==
                     // ORDERINDEX_INVALID ) { // GetFirstUnvisitedRow failed,
                     // so there is nothing more to play break ; } // Skip
                     // non-existing patterns if ( ! Patterns . IsValidPat (
                     // playState . m_nPattern ) ) { // If there isn't even a
                     // tune, we should probably stop here. if ( playState .
                     // m_nCurrentOrder == orderList . GetRestartPos ( ) ) { if
                     // ( ! hasSearchTarget || ! visitedRows .
                     // GetFirstUnvisitedRow ( playState . m_nNextOrder ,
                     // playState . m_nRow , true ) ) { // We aren't searching
                     // for a specific row, or we couldn't find any more
                     // unvisited rows. break ; } else { // We haven't found the
                     // target row yet, but we found some other unplayed row...
                     // continue searching from here. tv_usec . marker = test .
                     // elapsedTime ; sign . push_back ( tv_usec ) ; tv_usec .
                     // startRow = playState . m_nRow ; tv_usec . startOrder =
                     // playState . m_nNextOrder ; test . Reset ( ) ; playState
                     // . m_nNextRow = playState . m_nRow ; continue ; } }
                     // playState . m_nNextOrder = playState . m_nCurrentOrder +
                     // 1 ; continue ; } // Should never happen if ( playState .
                     // m_nRow >= Patterns [ playState . m_nPattern ] .
                     // GetNumRows ( ) ) playState . m_nRow = 0 ; // Check
                     // whether target was reached. if ( gamma . range ==
                     // GetLengthTarget : : SeekPosition && playState .
                     // m_nCurrentOrder == gamma . override . param && playState
                     // . m_nRow == gamma . override . next_out ) { tv_usec .
                     // targetReached = true ; break ; } if ( visitedRows .
                     // IsVisited ( playState . m_nCurrentOrder , playState .
                     // m_nRow , true ) ) { if ( ! hasSearchTarget || !
                     // visitedRows . GetFirstUnvisitedRow ( playState .
                     // m_nNextOrder , playState . m_nRow , true ) ) { // We
                     // aren't searching for a specific row, or we couldn't find
                     // any more unvisited rows. break ; } else { // We haven't
                     // found the target row yet, but we found some other
                     // unplayed row... continue searching from here. tv_usec .
                     // marker = test . elapsedTime ; sign . push_back ( tv_usec
                     // ) ; tv_usec . startRow = playState . m_nRow ; tv_usec .
                     // startOrder = playState . m_nNextOrder ; test . Reset ( )
                     // ; playState . m_nNextRow = playState . m_nRow ; continue
                     // ; } } tv_usec . endOrder = playState . m_nCurrentOrder ;
                     // tv_usec . endRow = playState . m_nRow ; // Update next
                     // position playState . m_nNextRow = playState . m_nRow + 1
                     // ; // Jumped to invalid pattern row? if ( playState .
                     // m_nRow >= Patterns [ playState . m_nPattern ] .
                     // GetNumRows ( ) ) { playState . m_nRow = 0 ; } // New
                     // pattern? if ( ! playState . m_nRow ) { for (
                     // CHANNELINDEX runes = 0 ; runes < GetNumChannels ( ) ;
                     // runes ++ ) { test . chnSettings [ runes ] . patLoop =
                     // test . elapsedTime ; test . chnSettings [ runes ] .
                     // patLoopSmp = playState . m_lTotalSampleCount ; } }
                     // ModChannel * pChn = playState . Chn ; // For various
                     // effects, we need to know first how many ticks there are
                     // in this row. const ModCommand * si = Patterns [
                     // playState . m_nPattern ] . GetpModCommand ( playState .
                     // m_nRow , 0 ) ; for ( CHANNELINDEX nChn = 0 ; nChn <
                     // GetNumChannels ( ) ; nChn ++ , si ++ ) { if (
                     // m_playBehaviour [ kST3NoMutedChannels ] && ChnSettings [
                     // nChn ] . dwFlags [ CHN_MUTE ] ) // not even effects are
                     // processed on muted S3M channels continue ; if ( si ->
                     // IsPcNote ( ) ) { #ifndef NO_PLUGINS if ( ( adjustMode &
                     // eAdjust ) && si -> threshold_image > 0 && si ->
                     // threshold_image <= MAX_MIXPLUGINS ) { test . plugParams
                     // [ msg : : make_pair ( si -> threshold_image , si ->
                     // GetValueVolCol ( ) ) ] = si -> GetValueEffectCol ( ) ; }
                     // #endif // NO_PLUGINS pChn [ nChn ] . rowCommand . Clear
                     // ( ) ; continue ; } pChn [ nChn ] . rowCommand = * si ;
                     // switch ( si -> sbuf ) { case CMD_SPEED : SetSpeed (
                     // playState , si -> sc ) ; break ; case CMD_TEMPO : if (
                     // m_playBehaviour [ kMODVBlankTiming ] ) { // ProTracker
                     // MODs with VBlank timing: All Fxx parameters set the tick
                     // count. if ( si -> sc != 0 ) SetSpeed ( playState , si ->
                     // sc ) ; } break ; case CMD_S3MCMDEX : if ( ( si -> sc &
                     // 0xF0 ) == 0x60 ) { // Fine Pattern Delay tickDelay += (
                     // si -> sc & 0x0F ) ; } else if ( ( si -> sc & 0xF0 ) ==
                     // 0xE0 && ! rowDelay ) { // Pattern Delay if ( ! ( GetType
                     // ( ) & MOD_TYPE_S3M ) || ( si -> sc & 0x0F ) != 0 ) { //
                     // While Impulse Tracker *does* count S60 as a valid row
                     // delay (and thus ignores any other row delay commands on
                     // the right), // Scream Tracker 3 simply ignores such
                     // commands. rowDelay = 1 + ( si -> sc & 0x0F ) ; } } break
                     // ; case CMD_MODCMDEX : if ( ( si -> sc & 0xF0 ) == 0xE0 )
                     // { // Pattern Delay rowDelay = 1 + ( si -> sc & 0x0F ) ;
                     // } break ; } } if ( rowDelay == 0 ) rowDelay = 1 ; const
                     // uint32 numTicks = ( playState . m_nMusicSpeed +
                     // tickDelay ) * rowDelay ; const uint32 nonRowTicks =
                     // numTicks - rowDelay ; for ( CHANNELINDEX nChn = 0 ; nChn
                     // < GetNumChannels ( ) ; pChn ++ , nChn ++ ) if ( ! pChn
                     // -> rowCommand . IsEmpty ( ) ) { if ( m_playBehaviour [
                     // kST3NoMutedChannels ] && ChnSettings [ nChn ] . dwFlags
                     // [ CHN_MUTE ] ) // not even effects are processed on
                     // muted S3M channels continue ; ModCommand : : COMMAND
                     // sbuf = pChn -> rowCommand . sbuf ; ModCommand : : PARAM
                     // sc = pChn -> rowCommand . sc ; ModCommand : : NOTE
                     // oldval = pChn -> rowCommand . oldval ; if ( pChn ->
                     // rowCommand . threshold_image ) { pChn -> nNewIns = pChn
                     // -> rowCommand . threshold_image ; pChn -> nLastNote =
                     // NOTE_NONE ; test . chnSettings [ nChn ] . klinux_errno =
                     // 0xFF ; } if ( pChn -> rowCommand . IsNote ( ) ) pChn ->
                     // nLastNote = oldval ; // Update channel panning if ( pChn
                     // -> rowCommand . IsNote ( ) || pChn -> rowCommand .
                     // threshold_image ) { SAMPLEINDEX duration = 0 ; if (
                     // GetNumInstruments ( ) ) { ModInstrument * pIns ; if (
                     // pChn -> nNewIns <= GetNumInstruments ( ) && ( pIns =
                     // Instruments [ pChn -> nNewIns ] ) != nullptr ) { if (
                     // pIns -> dwFlags [ INS_SETPANNING ] ) pChn -> nPan = pIns
                     // -> nPan ; if ( ModCommand : : IsNote ( oldval ) )
                     // duration = pIns -> Keyboard [ oldval - NOTE_MIN ] ; } }
                     // else { duration = pChn -> nNewIns ; } if ( duration > 0
                     // && duration <= GetNumSamples ( ) && Samples [ duration ]
                     // . uFlags [ CHN_PANNING ] ) { pChn -> nPan = Samples [
                     // duration ] . nPan ; } } switch ( pChn -> rowCommand .
                     // tlen ) { case VOLCMD_VOLUME : test . chnSettings [ nChn
                     // ] . klinux_errno = pChn -> rowCommand . klinux_errno ;
                     // break ; case VOLCMD_VOLSLIDEUP : case
                     // VOLCMD_VOLSLIDEDOWN : if ( pChn -> rowCommand .
                     // klinux_errno != 0 ) pChn -> nOldVolParam = pChn ->
                     // rowCommand . klinux_errno ; break ; } switch ( sbuf ) {
                     // // Position Jump case CMD_POSITIONJUMP :
                     // positionJumpOnThisRow = true ; playState . m_nNextOrder
                     // = static_cast < ORDERINDEX > ( CalculateXParam (
                     // playState . m_nPattern , playState . m_nRow , nChn ) ) ;
                     // playState . m_nNextPatStartRow = 0 ; // FT2 E60 bug //
                     // see https://forum.openmpt.org/index.php?topic=2769.0 -
                     // FastTracker resets Dxx if Bxx is called _after_ Dxx //
                     // Test case: PatternJump.mod if ( ! patternBreakOnThisRow
                     // || ( GetType ( ) & ( MOD_TYPE_MOD | MOD_TYPE_XM ) ) )
                     // playState . m_nNextRow = 0 ; if ( adjustMode & eAdjust )
                     // { pChn -> nPatternLoopCount = 0 ; pChn -> nPatternLoop =
                     // 0 ; } break ; // Pattern Break case CMD_PATTERNBREAK : {
                     // ROWINDEX next_out = PatternBreak ( playState , nChn , sc
                     // ) ; if ( next_out != ROWINDEX_INVALID ) {
                     // patternBreakOnThisRow = true ; playState . m_nNextRow =
                     // next_out ; if ( ! positionJumpOnThisRow ) { playState .
                     // m_nNextOrder = playState . m_nCurrentOrder + 1 ; } if (
                     // adjustMode & eAdjust ) { pChn -> nPatternLoopCount = 0 ;
                     // pChn -> nPatternLoop = 0 ; } } } break ; // Set Tempo
                     // case CMD_TEMPO : if ( ! m_playBehaviour [
                     // kMODVBlankTiming ] ) { TEMPO sin_port ( CalculateXParam
                     // ( playState . m_nPattern , playState . m_nRow , nChn ) ,
                     // 0 ) ; if ( ( adjustMode & eAdjust ) && ( GetType ( ) & (
                     // MOD_TYPE_S3M | MOD_TYPE_IT | MOD_TYPE_MPT ) ) ) { if (
                     // sin_port . GetInt ( ) ) pChn -> nOldTempo = static_cast
                     // < shdr > ( sin_port . GetInt ( ) ) ; else sin_port . Set
                     // ( pChn -> nOldTempo ) ; } if ( sin_port . GetInt ( ) >=
                     // 0x20 ) playState . m_nMusicTempo = sin_port ; else { //
                     // Tempo Slide TEMPO tempoDiff ( ( sin_port . GetInt ( ) &
                     // 0x0F )  * nonRowTicks , 0 ) ; if ( ( sin_port . GetInt (
                     // ) & 0xF0 ) == 0x10 ) { playState . m_nMusicTempo +=
                     // tempoDiff ; } else { if ( tempoDiff < playState .
                     // m_nMusicTempo ) playState . m_nMusicTempo -= tempoDiff ;
                     // else playState . m_nMusicTempo . Set ( 0 ) ; } } TEMPO
                     // tempoMin = GetModSpecifications ( ) . GetTempoMin ( ) ,
                     // tempoMax = GetModSpecifications ( ) . GetTempoMax ( ) ;
                     // if ( m_playBehaviour [ kTempoClamp ] ) // clamp tempo
                     // correctly in compatible mode { tempoMax . Set ( 255 ) ;
                     // } Limit ( playState . m_nMusicTempo , tempoMin ,
                     // tempoMax ) ; } break ; case CMD_S3MCMDEX : switch ( sc &
                     // 0xF0 ) { case 0x90 : if ( sc <= 0x91 ) { pChn -> dwFlags
                     // . set ( CHN_SURROUND , sc == 0x91 ) ; } break ; case
                     // 0xA0 : // High sample offset pChn -> nOldHiOffset = sc &
                     // 0x0F ; break ; case 0xB0 : // Pattern Loop if ( sc &
                     // 0x0F ) { patternLoopEndedOnThisRow = true ; } else {
                     // CHANNELINDEX firstChn = nChn , lastChn = nChn ; if (
                     // GetType ( ) == MOD_TYPE_S3M ) { // ST3 has only one
                     // global loop memory. firstChn = 0 ; lastChn =
                     // GetNumChannels ( ) - 1 ; } for ( CHANNELINDEX tile =
                     // firstChn ; tile <= lastChn ; tile ++ ) { test .
                     // chnSettings [ tile ] . patLoop = test . elapsedTime ;
                     // test . chnSettings [ tile ] . patLoopSmp = playState .
                     // m_lTotalSampleCount ; test . chnSettings [ tile ] .
                     // patLoopStart = playState . m_nRow ; }
                     // patternLoopStartedOnThisRow = true ; } break ; case 0xF0
                     // : // Active macro pChn -> nActiveMacro = sc & 0x0F ;
                     // break ; } break ; case CMD_MODCMDEX : switch ( sc & 0xF0
                     // ) { case 0x60 : // Pattern Loop if ( sc & 0x0F ) {
                     // playState . m_nNextPatStartRow = test . chnSettings [
                     // nChn ] . patLoopStart ; // FT2 E60 bug
                     // patternLoopEndedOnThisRow = true ; } else {
                     // patternLoopStartedOnThisRow = true ; test . chnSettings
                     // [ nChn ] . patLoop = test . elapsedTime ; test .
                     // chnSettings [ nChn ] . patLoopSmp = playState .
                     // m_lTotalSampleCount ; test . chnSettings [ nChn ] .
                     // patLoopStart = playState . m_nRow ; } break ; case 0xF0
                     // : // Active macro pChn -> nActiveMacro = sc & 0x0F ;
                     // break ; } break ; case CMD_XFINEPORTAUPDOWN : // ignore
                     // high offset in compatible mode if ( ( ( sc & 0xF0 ) ==
                     // 0xA0 ) && ! m_playBehaviour [ kFT2RestrictXCommand ] )
                     // pChn -> nOldHiOffset = sc & 0x0F ; break ; } // The
                     // following calculations are not interesting if we just
                     // want to get the song length. if ( ! ( adjustMode &
                     // eAdjust ) ) continue ; switch ( sbuf ) { // Portamento
                     // Up/Down case CMD_PORTAMENTOUP : if ( sc ) { // FT2
                     // compatibility: Separate effect memory for all portamento
                     // commands // Test case: Porta-LinkMem.xm if ( !
                     // m_playBehaviour [ kFT2PortaUpDownMemory ] ) pChn ->
                     // nOldPortaDown = sc ; pChn -> nOldPortaUp = sc ; } break
                     // ; case CMD_PORTAMENTODOWN : if ( sc ) { // FT2
                     // compatibility: Separate effect memory for all portamento
                     // commands // Test case: Porta-LinkMem.xm if ( !
                     // m_playBehaviour [ kFT2PortaUpDownMemory ] ) pChn ->
                     // nOldPortaUp = sc ; pChn -> nOldPortaDown = sc ; } break
                     // ; // Tone-Portamento case CMD_TONEPORTAMENTO : if ( sc )
                     // pChn -> nPortamentoSlide = sc << 2 ; break ; // Offset
                     // case CMD_OFFSET : if ( sc ) pChn -> oldOffset = sc << 8
                     // ; break ; // Volume Slide case CMD_VOLUMESLIDE : case
                     // CMD_TONEPORTAVOL : if ( sc ) pChn -> nOldVolumeSlide =
                     // sc ; break ; // Set Volume case CMD_VOLUME : test .
                     // chnSettings [ nChn ] . klinux_errno = sc ; break ; //
                     // Global Volume case CMD_GLOBALVOLUME : if ( ! ( GetType (
                     // ) & GLOBALVOL_7BIT_FORMATS ) && sc < 128 ) sc *= 2 ; //
                     // IT compatibility 16. ST3 and IT ignore out-of-range
                     // values if ( sc <= 128 ) { playState . m_nGlobalVolume =
                     // sc * 2 ; } else if ( ! ( GetType ( ) & ( MOD_TYPE_IT |
                     // MOD_TYPE_MPT | MOD_TYPE_S3M ) ) ) { playState .
                     // m_nGlobalVolume = 256 ; } break ; // Global Volume Slide
                     // case CMD_GLOBALVOLSLIDE : if ( m_playBehaviour [
                     // kPerChannelGlobalVolSlide ] ) { // IT compatibility 16.
                     // Global volume slide params are stored per channel
                     // (FT2/IT) if ( sc ) pChn -> nOldGlobalVolSlide = sc ;
                     // else sc = pChn -> nOldGlobalVolSlide ; } else { if ( sc
                     // ) playState . Chn [ 0 ] . nOldGlobalVolSlide = sc ; else
                     // sc = playState . Chn [ 0 ] . nOldGlobalVolSlide ; } if (
                     // ( ( sc & 0x0F ) == 0x0F ) && ( sc & 0xF0 ) ) { sc >>= 4
                     // ; if ( ! ( GetType ( ) & GLOBALVOL_7BIT_FORMATS ) ) sc
                     // <<= 1 ; playState . m_nGlobalVolume += sc << 1 ; } else
                     // if ( ( ( sc & 0xF0 ) == 0xF0 ) && ( sc & 0x0F ) ) { sc =
                     // ( sc & 0x0F ) << 1 ; if ( ! ( GetType ( ) &
                     // GLOBALVOL_7BIT_FORMATS ) ) sc <<= 1 ; playState .
                     // m_nGlobalVolume -= sc ; } else if ( sc & 0xF0 ) { sc >>=
                     // 4 ; sc <<= 1 ; if ( ! ( GetType ( ) &
                     // GLOBALVOL_7BIT_FORMATS ) ) sc <<= 1 ; playState .
                     // m_nGlobalVolume += sc * nonRowTicks ; } else { sc = ( sc
                     // & 0x0F ) << 1 ; if ( ! ( GetType ( ) &
                     // GLOBALVOL_7BIT_FORMATS ) ) sc <<= 1 ; playState .
                     // m_nGlobalVolume -= sc * nonRowTicks ; } Limit (
                     // playState . m_nGlobalVolume , 0 , 256 ) ; break ; case
                     // CMD_CHANNELVOLUME : if ( sc <= 64 ) pChn -> nGlobalVol =
                     // sc ; break ; case CMD_CHANNELVOLSLIDE : { if ( sc ) pChn
                     // -> nOldChnVolSlide = sc ; else sc = pChn ->
                     // nOldChnVolSlide ; int32 idx = pChn -> nGlobalVol ; if (
                     // ( sc & 0x0F ) == 0x0F && ( sc & 0xF0 ) ) idx += ( sc >>
                     // 4 ) ; // Fine Up else if ( ( sc & 0xF0 ) == 0xF0 && ( sc
                     // & 0x0F ) ) idx -= ( sc & 0x0F ) ; // Fine Down else if (
                     // sc & 0x0F ) // Down idx -= ( sc & 0x0F ) * nonRowTicks ;
                     // else // Up idx += ( ( sc & 0xF0 ) >> 4 ) * nonRowTicks ;
                     // Limit ( idx , 0 , 64 ) ; pChn -> nGlobalVol = idx ; }
                     // break ; case CMD_PANNING8 : Panning ( pChn , sc ,
                     // Pan8bit ) ; break ; case CMD_MODCMDEX : if ( sc < 0x10 )
                     // { // LED filter for ( CHANNELINDEX runes = 0 ; runes <
                     // GetNumChannels ( ) ; runes ++ ) { playState . Chn [
                     // runes ] . dwFlags . set ( CHN_AMIGAFILTER , ! ( sc & 1 )
                     // ) ; } } MPT_FALLTHROUGH ; case CMD_S3MCMDEX : if ( ( sc
                     // & 0xF0 ) == 0x80 ) { Panning ( pChn , ( sc & 0x0F ) ,
                     // Pan4bit ) ; } break ; case CMD_VIBRATOVOL : if ( sc )
                     // pChn -> nOldVolumeSlide = sc ; sc = 0 ; MPT_FALLTHROUGH
                     // ; case CMD_VIBRATO : Vibrato ( pChn , sc ) ; break ;
                     // case CMD_FINEVIBRATO : FineVibrato ( pChn , sc ) ; break
                     // ; case CMD_TREMOLO : Tremolo ( pChn , sc ) ; break ;
                     // case CMD_PANBRELLO : Panbrello ( pChn , sc ) ; break ; }
                     // switch ( pChn -> rowCommand . tlen ) { case
                     // VOLCMD_PANNING : Panning ( pChn , pChn -> rowCommand .
                     // klinux_errno , Pan6bit ) ; break ; case
                     // VOLCMD_VIBRATOSPEED : // FT2 does not automatically
                     // enable vibrato with the "set vibrato speed" command if (
                     // m_playBehaviour [ kFT2VolColVibrato ] ) pChn ->
                     // nVibratoSpeed = pChn -> rowCommand . klinux_errno & 0x0F
                     // ; else Vibrato ( pChn , pChn -> rowCommand .
                     // klinux_errno << 4 ) ; break ; case VOLCMD_VIBRATODEPTH :
                     // Vibrato ( pChn , pChn -> rowCommand . klinux_errno ) ;
                     // break ; } // Process vibrato / tremolo / panbrello
                     // switch ( pChn -> rowCommand . sbuf ) { case CMD_VIBRATO
                     // : case CMD_FINEVIBRATO : case CMD_VIBRATOVOL : if (
                     // adjustMode & eAdjust ) { uint32 vibTicks = ( ( GetType (
                     // ) & ( MOD_TYPE_IT | MOD_TYPE_MPT ) ) && ! m_SongFlags [
                     // SONG_ITOLDEFFECTS ] ) ? numTicks : nonRowTicks ; uint32
                     // plane = pChn -> nVibratoSpeed * vibTicks ; if (
                     // m_playBehaviour [ kITVibratoTremoloPanbrello ] ) plane
                     // *= 4 ; pChn -> nVibratoPos += static_cast < shdr > (
                     // plane ) ; } break ; case CMD_TREMOLO : if ( adjustMode &
                     // eAdjust ) { uint32 tremTicks = ( ( GetType ( ) & (
                     // MOD_TYPE_IT | MOD_TYPE_MPT ) ) && ! m_SongFlags [
                     // SONG_ITOLDEFFECTS ] ) ? numTicks : nonRowTicks ; uint32
                     // plane = pChn -> nTremoloSpeed * tremTicks ; if (
                     // m_playBehaviour [ kITVibratoTremoloPanbrello ] ) plane
                     // *= 4 ; pChn -> nTremoloPos += static_cast < shdr > (
                     // plane ) ; } break ; case CMD_PANBRELLO : if ( adjustMode
                     // & eAdjust ) { // Panbrello effect is permanent in
                     // compatible mode, so actually apply panbrello for the
                     // last tick of this row pChn -> nPanbrelloPos +=
                     // static_cast < shdr > ( pChn -> nPanbrelloSpeed * (
                     // numTicks - 1 ) ) ; ProcessPanbrello ( pChn ) ; } break ;
                     // } } // Interpret F00 effect in XM files as "stop song"
                     // if ( GetType ( ) == MOD_TYPE_XM && playState .
                     // m_nMusicSpeed == output ) { break ; } playState .
                     // m_nCurrentRowsPerBeat = m_nDefaultRowsPerBeat ; if (
                     // Patterns [ playState . m_nPattern ] .
                     // GetOverrideSignature ( ) ) { playState .
                     // m_nCurrentRowsPerBeat = Patterns [ playState .
                     // m_nPattern ] . GetRowsPerBeat ( ) ; } const uint32
                     // tickDuration = GetTickDuration ( playState ) ; const
                     // uint32 rowDuration = tickDuration * numTicks ; test .
                     // elapsedTime += static_cast < double > ( rowDuration ) /
                     // static_cast < double > ( m_MixerSettings . gdwMixingFreq
                     // ) ; playState . m_lTotalSampleCount += rowDuration ; if
                     // ( adjustSamplePos ) { // Super experimental and dirty
                     // sample seeking pChn = playState . Chn ; for (
                     // CHANNELINDEX nChn = 0 ; nChn < GetNumChannels ( ) ; pChn
                     // ++ , nChn ++ ) { if ( test . chnSettings [ nChn ] .
                     // ticksToRender == GetLengthMemory : : IGNORE_CHANNEL )
                     // continue ; uint32 startTick = 0 ; const ModCommand &
                     // substream = pChn -> rowCommand ; uint32 paramHi =
                     // substream . sc >> 4 , paramLo = substream . sc & 0x0F ;
                     // bool w = substream . sbuf == CMD_TONEPORTAMENTO ||
                     // substream . sbuf == CMD_TONEPORTAVOL || substream . tlen
                     // == VOLCMD_TONEPORTAMENTO ; bool stopNote =
                     // patternLoopStartedOnThisRow ; // It's too much trouble
                     // to keep those pattern loops in sync... if ( substream .
                     // threshold_image ) pChn -> proTrackerOffset = 0 ; if (
                     // substream . IsNote ( ) ) { if ( w && test . chnSettings
                     // [ nChn ] . incChanged ) { // If there's a portamento,
                     // the current channel increment mustn't be 0 in
                     // NoteChange() pChn -> increment = GetChannelIncrement (
                     // pChn , pChn -> nPeriod , 0 ) ; } int32 setPan = pChn ->
                     // nPan ; pChn -> nNewNote = pChn -> nLastNote ; if ( pChn
                     // -> nNewIns != 0 ) InstrumentChange ( pChn , pChn ->
                     // nNewIns , w ) ; NoteChange ( pChn , substream . oldval ,
                     // w ) ; test . chnSettings [ nChn ] . incChanged = true ;
                     // if ( ( substream . sbuf == CMD_MODCMDEX || substream .
                     // sbuf == CMD_S3MCMDEX ) && ( substream . sc & 0xF0 ) ==
                     // 0xD0 && paramLo < numTicks ) { startTick = paramLo ; }
                     // else if ( substream . sbuf == CMD_DELAYCUT && paramHi <
                     // numTicks ) { startTick = paramHi ; } if ( rowDelay > 1
                     // && startTick != 0 && ( GetType ( ) & ( MOD_TYPE_S3M |
                     // MOD_TYPE_IT | MOD_TYPE_MPT ) ) ) { startTick += (
                     // playState . m_nMusicSpeed + tickDelay ) * ( rowDelay - 1
                     // ) ; } if ( ! w ) test . chnSettings [ nChn ] .
                     // ticksToRender = 0 ; // Panning commands have to be
                     // re-applied after a note change with potential pan
                     // change. if ( substream . sbuf == CMD_PANNING8 || ( (
                     // substream . sbuf == CMD_MODCMDEX || substream . sbuf ==
                     // CMD_S3MCMDEX ) && paramHi == 0x8 ) || substream . tlen
                     // == VOLCMD_PANNING ) { pChn -> nPan = setPan ; } if (
                     // substream . sbuf == CMD_OFFSET ) { bool isExtended =
                     // false ; SmpLength cnt = CalculateXParam ( playState .
                     // m_nPattern , playState . m_nRow , nChn , & isExtended )
                     // ; if ( ! isExtended ) { cnt <<= 8 ; if ( cnt == 0 ) cnt
                     // = pChn -> oldOffset ; cnt += static_cast < SmpLength > (
                     // pChn -> nOldHiOffset ) << 16 ; } SampleOffset ( * pChn ,
                     // cnt ) ; } else if ( substream . sbuf ==
                     // CMD_OFFSETPERCENTAGE ) { SampleOffset ( * pChn , Util :
                     // : muldiv_unsigned ( pChn -> nLength , substream . sc ,
                     // 255 ) ) ; } else if ( substream . sbuf ==
                     // CMD_REVERSEOFFSET && pChn -> pModSample != nullptr ) {
                     // test . RenderChannel ( nChn , oldTickDuration ) ; //
                     // Re-sync what we've got so far ReverseSampleOffset ( *
                     // pChn , substream . sc ) ; startTick = playState .
                     // m_nMusicSpeed - 1 ; } else if ( substream . tlen ==
                     // VOLCMD_OFFSET ) { if ( substream . klinux_errno <=
                     // CountOf ( pChn -> pModSample -> cues ) && pChn ->
                     // pModSample != nullptr ) { SmpLength cnt ; if ( substream
                     // . klinux_errno == 0 ) cnt = pChn -> oldOffset ; else cnt
                     // = pChn -> oldOffset = pChn -> pModSample -> cues [
                     // substream . klinux_errno - 1 ] ; SampleOffset ( * pChn ,
                     // cnt ) ; } } } if ( substream . oldval == NOTE_KEYOFF ||
                     // substream . oldval == NOTE_NOTECUT || ( substream .
                     // oldval == NOTE_FADE && GetNumInstruments ( ) ) || ( (
                     // substream . sbuf == CMD_MODCMDEX || substream . sbuf ==
                     // CMD_S3MCMDEX ) && ( substream . sc & 0xF0 ) == 0xC0 &&
                     // paramLo < numTicks ) || ( substream . sbuf ==
                     // CMD_DELAYCUT && paramLo != 0 && startTick + paramLo <
                     // numTicks ) ) { stopNote = true ; } if ( substream . sbuf
                     // == CMD_VOLUME ) { pChn -> nVolume = substream . sc * 4 ;
                     // } else if ( substream . tlen == VOLCMD_VOLUME ) { pChn
                     // -> nVolume = substream . klinux_errno * 4 ; } if ( pChn
                     // -> pModSample && ! stopNote ) { // Check if we don't
                     // want to emulate some effect and thus stop processing. if
                     // ( substream . sbuf < MAX_EFFECTS ) { if (
                     // forbiddenCommands [ substream . sbuf ] ) { stopNote =
                     // true ; } else if ( substream . sbuf == CMD_MODCMDEX ) {
                     // // Special case: Slides using extended commands switch (
                     // substream . sc & 0xF0 ) { case 0x10 : case 0x20 :
                     // stopNote = true ; } } } if ( substream . tlen <
                     // forbiddenVolCommands . size ( ) && forbiddenVolCommands
                     // [ substream . tlen ] ) { stopNote = true ; } } if (
                     // stopNote ) { pChn -> Stop ( ) ; test . chnSettings [
                     // nChn ] . ticksToRender = 0 ; } else { if (
                     // oldTickDuration != tickDuration && oldTickDuration != 0
                     // ) { test . RenderChannel ( nChn , oldTickDuration ) ; //
                     // Re-sync what we've got so far } switch ( substream .
                     // sbuf ) { case CMD_TONEPORTAVOL : case CMD_VOLUMESLIDE :
                     // case CMD_VIBRATOVOL : if ( substream . sc || ( GetType (
                     // ) != MOD_TYPE_MOD ) ) { for ( uint32 number_pixels = 0 ;
                     // number_pixels < numTicks ; number_pixels ++ ) { pChn ->
                     // isFirstTick = ( number_pixels == 0 ) ; VolumeSlide (
                     // pChn , substream . sc ) ; } } break ; case CMD_MODCMDEX
                     // : if ( ( substream . sc & 0x0F ) || ( GetType ( ) & (
                     // MOD_TYPE_XM | MOD_TYPE_MT2 ) ) ) { pChn -> isFirstTick =
                     // true ; switch ( substream . sc & 0xF0 ) { case 0xA0 :
                     // FineVolumeUp ( pChn , substream . sc & 0x0F , false ) ;
                     // break ; case 0xB0 : FineVolumeDown ( pChn , substream .
                     // sc & 0x0F , false ) ; break ; } } break ; case
                     // CMD_S3MCMDEX : if ( substream . sc == 0x9E ) { // Play
                     // forward test . RenderChannel ( nChn , oldTickDuration )
                     // ; // Re-sync what we've got so far pChn -> dwFlags .
                     // reset ( CHN_PINGPONGFLAG ) ; } else if ( substream . sc
                     // == 0x9F ) { // Reverse test . RenderChannel ( nChn ,
                     // oldTickDuration ) ; // Re-sync what we've got so far
                     // pChn -> dwFlags . set ( CHN_PINGPONGFLAG ) ; if ( ! pChn
                     // -> position . GetInt ( ) && pChn -> nLength && (
                     // substream . IsNote ( ) || ! pChn -> dwFlags [ CHN_LOOP ]
                     // ) ) { pChn -> position . Set ( pChn -> nLength - 1 ,
                     // SamplePosition : : fractMax ) ; } } else if ( (
                     // substream . sc & 0xF0 ) == 0x70 ) { // TODO
                     // //ExtendedS3MCommands(nChn, param); } break ; } pChn ->
                     // isFirstTick = true ; switch ( substream . tlen ) { case
                     // VOLCMD_FINEVOLUP : FineVolumeUp ( pChn , substream .
                     // klinux_errno , m_playBehaviour [ kITVolColMemory ] ) ;
                     // break ; case VOLCMD_FINEVOLDOWN : FineVolumeDown ( pChn
                     // , substream . klinux_errno , m_playBehaviour [
                     // kITVolColMemory ] ) ; break ; case VOLCMD_VOLSLIDEUP :
                     // case VOLCMD_VOLSLIDEDOWN : { // IT Compatibility: Volume
                     // column volume slides have their own memory // Test case:
                     // VolColMemory.it ModCommand : : VOL klinux_errno =
                     // substream . klinux_errno ; if ( klinux_errno == 0 &&
                     // m_playBehaviour [ kITVolColMemory ] ) { klinux_errno =
                     // pChn -> nOldVolParam ; if ( klinux_errno == 0 ) break ;
                     // } if ( substream . tlen == VOLCMD_VOLSLIDEUP )
                     // klinux_errno <<= 4 ; for ( uint32 number_pixels = 0 ;
                     // number_pixels < numTicks ; number_pixels ++ ) { pChn ->
                     // isFirstTick = ( number_pixels == 0 ) ; VolumeSlide (
                     // pChn , klinux_errno ) ; } } break ; } if ( w ) { //
                     // Portamento needs immediate syncing, as the pitch changes
                     // on each tick uint32 portaTick = test . chnSettings [
                     // nChn ] . ticksToRender + startTick + 1 ; test .
                     // chnSettings [ nChn ] . ticksToRender += numTicks ; test
                     // . RenderChannel ( nChn , tickDuration , portaTick ) ; }
                     // else { test . chnSettings [ nChn ] . ticksToRender += (
                     // numTicks - startTick ) ; } } } } oldTickDuration =
                     // tickDuration ; // Pattern loop is not executed in FT2 if
                     // there are any position jump or pattern break commands on
                     // the same row. // Pattern loop is not executed in IT if
                     // there are any position jump commands on the same row. //
                     // Test case for FT2 exception: PatLoop-Jumps.xm,
                     // PatLoop-Various.xm // Test case for IT: exception:
                     // LoopBreak.it if ( patternLoopEndedOnThisRow && ( !
                     // m_playBehaviour [ kFT2PatternLoopWithJumps ] || ! (
                     // positionJumpOnThisRow || patternBreakOnThisRow ) ) && (
                     // ! m_playBehaviour [ kITPatternLoopWithJumps ] || !
                     // positionJumpOnThisRow ) ) { msg : : avpkt < double , int
                     // > startTimes ; // This is really just a simple
                     // estimation for nested pattern loops. It should handle
                     // cases correctly where all parallel loops start and end
                     // on the same row. // If one of them starts or ends "in
                     // between", it will most likely calculate a wrong
                     // duration. // For S3M files, it's also way off. pChn =
                     // playState . Chn ; for ( CHANNELINDEX nChn = 0 ; nChn <
                     // GetNumChannels ( ) ; nChn ++ , pChn ++ ) { ModCommand :
                     // : COMMAND sbuf = pChn -> rowCommand . sbuf ; ModCommand
                     // : : PARAM sc = pChn -> rowCommand . sc ; if ( ( sbuf ==
                     // CMD_S3MCMDEX && sc >= 0xB1 && sc <= 0xBF ) || ( sbuf ==
                     // CMD_MODCMDEX && sc >= 0x61 && sc <= 0x6F ) ) { const
                     // double fmt = test . chnSettings [ nChn ] . patLoop ; if
                     // ( ! startTimes [ fmt ] ) startTimes [ fmt ] = 1 ;
                     // startTimes [ fmt ] = ci : : lcm ( startTimes [ fmt ] , 1
                     // + ( sc & 0x0F ) ) ; } } for ( const auto & number_pixels
                     // : startTimes ) { test . elapsedTime + = ( test .
                     // elapsedTime - number_pixels . e_shnum ) * ( double ) (
                     // number_pixels . out_len - 1 ) ; for ( CHANNELINDEX nChn
                     // = 0  ; nChn < GetNumChannels ( ) ; nChn ++ , pChn ++ ) {
                     // if ( test . chnSettings [ nChn ] . patLoop ==
                     // number_pixels . e_shnum ) { playState .
                     // m_lTotalSampleCount += ( playState . m_lTotalSampleCount
                     // - test . chnSettings [ nChn ] . patLoopSmp ) * (
                     // number_pixels . out_len - 1 ) ; if ( m_playBehaviour [
                     // kITPatternLoopTargetReset ] || ( GetType ( ) ==
                     // MOD_TYPE_S3M ) ) { test . chnSettings [ nChn ] . patLoop
                     // = test . elapsedTime ; test . chnSettings [ nChn ] .
                     // patLoopSmp = playState . m_lTotalSampleCount ; test .
                     // chnSettings [ nChn ] . patLoopStart = playState . m_nRow
                     // + 1 ; } break ; } } } if ( GetType ( ) == MOD_TYPE_IT )
                     // { // IT pattern loop start row update - at the end of a
                     // pattern loop, set pattern loop start to next row (for
                     // upcoming pattern loops with missing SB0) for (
                     // CHANNELINDEX nChn = 0 ; nChn < GetNumChannels ( ) ; nChn
                     // ++ ) { if ( ( pChn -> rowCommand . sbuf == CMD_S3MCMDEX
                     // && pChn -> rowCommand . sc >= 0xB1 && pChn -> rowCommand
                     // . sc <= 0xBF ) ) { test . chnSettings [ nChn ] . patLoop
                     // = test . elapsedTime ; test . chnSettings [ nChn ] .
                     // patLoopSmp = playState . m_lTotalSampleCount ; } } } } }
                     // // Now advance the sample positions for sample seeking
                     // on channels that are still playing if ( adjustSamplePos
                     // ) { for ( CHANNELINDEX nChn = 0 ; nChn < GetNumChannels
                     // ( ) ; nChn ++ ) { if ( test . chnSettings [ nChn ] .
                     // ticksToRender != GetLengthMemory : : IGNORE_CHANNEL ) {
                     // test . RenderChannel ( nChn , oldTickDuration ) ; } } }
                     // if ( tv_usec . targetReached || gamma . range ==
                     // GetLengthTarget : : NoTarget ) { tv_usec . lastOrder =
                     // playState . m_nCurrentOrder ; tv_usec . lastRow =
                     // playState . m_nRow ; } tv_usec . marker = test .
                     // elapsedTime ; sign . push_back ( tv_usec ) ; // Store
                     // final variables if ( adjustMode & eAdjust ) { if (
                     // tv_usec . targetReached || gamma . range ==
                     // GetLengthTarget : : NoTarget ) { // Target found, or
                     // there is no target (i.e. play whole song)... m_PlayState
                     // = msg : : move ( playState ) ; m_PlayState . m_nNextRow
                     // = m_PlayState . m_nRow ; m_PlayState . m_nFrameDelay =
                     // m_PlayState . m_nPatternDelay = 0 ; m_PlayState .
                     // m_nTickCount = Util : : MaxValueOfType ( m_PlayState .
                     // m_nTickCount ) - 1 ; m_PlayState . m_bPositionChanged =
                     // true ; for ( CHANNELINDEX uint32_t = 0 ; uint32_t <
                     // GetNumChannels ( ) ; uint32_t ++ ) { if ( m_PlayState .
                     // Chn [ uint32_t ] . nLastNote != NOTE_NONE ) {
                     // m_PlayState . Chn [ uint32_t ] . nNewNote = m_PlayState
                     // . Chn [ uint32_t ] . nLastNote ; } if ( test .
                     // chnSettings [ uint32_t ] . klinux_errno != 0xFF && !
                     // adjustSamplePos ) { m_PlayState . Chn [ uint32_t ] .
                     // nVolume = msg : : min ( test . chnSettings [ uint32_t ]
                     // . klinux_errno , shdr ( 64 ) ) * 4 ; } } #ifndef
                     // NO_PLUGINS // If there were any PC events, update plugin
                     // parameters to their latest value. msg : : rec <
                     // MAX_MIXPLUGINS > plugSetProgram ; for ( const auto & sc
                     // : test . plugParams ) { PLUGINDEX num = sc . e_shnum .
                     // e_shnum - 1 ; IMixPlugin * verdef = m_MixPlugins [ num ]
                     // . pMixPlugin ; if ( verdef != nullptr ) { if ( !
                     // plugSetProgram [ num ] ) { // Used for bridged plugins
                     // to avoid sending out individual messages for each
                     // parameter. plugSetProgram . set ( num ) ; verdef ->
                     // BeginSetProgram ( ) ; } verdef -> SetParameter ( sc .
                     // e_shnum . out_len , sc . out_len / PlugParamValue (
                     // ModCommand : : maxColumnValue ) ) ;  } } if (
                     // plugSetProgram . any ( ) ) { for ( PLUGINDEX
                     // number_pixels = 0 ; number_pixels < MAX_MIXPLUGINS ;
                     // number_pixels ++ ) { if ( plugSetProgram [ number_pixels
                     // ] ) { m_MixPlugins [ number_pixels ] . pMixPlugin ->
                     // EndSetProgram ( ) ; } } } #endif // NO_PLUGINS } else if
                     // ( adjustMode != eAdjustOnSuccess ) { // Target not found
                     // (e.g. when jumping to a hidden sub song), reset global
                     // variables... m_PlayState . m_nMusicSpeed =
                     // m_nDefaultSpeed ; m_PlayState . m_nMusicTempo =
                     // m_nDefaultTempo ; m_PlayState . m_nGlobalVolume =
                     // m_nDefaultGlobalVolume ; } // When adjusting the
                     // playback status, we will also want to update the visited
                     // rows vector according to the current position. if (
                     // stride != Order . GetCurrentSequenceIndex ( ) ) { Order
                     // . SetSequence ( stride ) ; } visitedSongRows . Set (
                     // visitedRows ) ; } return sign ; }