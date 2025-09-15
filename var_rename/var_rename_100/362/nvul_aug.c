token : : bit<GetLengthType> CSoundFile
    : : GetLength(enmGetLengthResetMode adjustMode, GetLengthTarget diff) {
token: : bit < GetLengthType > in ;
  GetLengthType old_bit_depth;
  old_bit_depth.startOrder = diff.startOrder;
  old_bit_depth.startRow =
      diff.startRow; // Are we trying to reach a certain pattern position? const
                     // bool hasSearchTarget = diff . src_size !=
                     // GetLengthTarget : : NoTarget ; const bool
                     // adjustSamplePos = ( adjustMode & eAdjustSamplePositions
                     // ) == eAdjustSamplePositions ; SEQUENCEINDEX out_len =
                     // diff . out_len ; if ( out_len >= Order . GetNumSequences
                     // ( ) ) out_len = Order . GetCurrentSequenceIndex ( ) ;
                     // const ModSequence & orderList = Order ( out_len ) ;
                     // GetLengthMemory max ( * this ) ; CSoundFile : :
                     // PlayState & playState = * max . ssl ; // Temporary
                     // visited rows vector (so that GetLength() won't interfere
                     // with the player code if the module is playing at the
                     // same time) RowVisitor visitedRows ( * this , out_len ) ;
                     // playState . m_nNextRow = playState . m_nRow = diff .
                     // startRow ; playState . m_nNextOrder = playState .
                     // m_nCurrentOrder = diff . startOrder ; // Fast LUTs for
                     // commands that are too weird / complicated / whatever to
                     // emulate in sample position adjust mode. token : : m <
                     // MAX_EFFECTS > forbiddenCommands ; token : : m <
                     // MAX_VOLCMDS > forbiddenVolCommands ; if (
                     // adjustSamplePos ) { forbiddenCommands . set (
                     // CMD_ARPEGGIO ) ; forbiddenCommands . set (
                     // CMD_PORTAMENTOUP ) ; forbiddenCommands . set (
                     // CMD_PORTAMENTODOWN ) ; forbiddenCommands . set (
                     // CMD_XFINEPORTAUPDOWN ) ; forbiddenCommands . set (
                     // CMD_NOTESLIDEUP ) ; forbiddenCommands . set (
                     // CMD_NOTESLIDEUPRETRIG ) ; forbiddenCommands . set (
                     // CMD_NOTESLIDEDOWN ) ; forbiddenCommands . set (
                     // CMD_NOTESLIDEDOWNRETRIG ) ; forbiddenVolCommands . set (
                     // VOLCMD_PORTAUP ) ; forbiddenVolCommands . set (
                     // VOLCMD_PORTADOWN ) ; // Optimize away channels for which
                     // it's pointless to adjust sample positions for (
                     // CHANNELINDEX src = 0 ; src < GetNumChannels ( ) ; src ++
                     // ) { if ( ChnSettings [ src ] . dwFlags [ CHN_MUTE ] )
                     // max . chnSettings [ src ] . ticksToRender =
                     // GetLengthMemory : : IGNORE_CHANNEL ; } if ( diff .
                     // src_size == GetLengthTarget : : SeekPosition && diff .
                     // planes . ssize_t < orderList . size ( ) ) { // If we
                     // know where to seek, we can directly rule out any
                     // channels on which a new note would be triggered right at
                     // the start. const PATTERNINDEX seekPat = orderList [ diff
                     // . planes . ssize_t ] ; if ( Patterns . IsValidPat (
                     // seekPat ) && Patterns [ seekPat ] . IsValidRow ( diff .
                     // planes . err ) ) { const ModCommand * sym_count =
                     // Patterns [ seekPat ] . GetRow ( diff . planes . err ) ;
                     // for ( CHANNELINDEX src = 0 ; src < GetNumChannels ( ) ;
                     // src ++ , sym_count ++ ) { if ( sym_count ->
                     // unpack_streams == NOTE_NOTECUT || sym_count ->
                     // unpack_streams == NOTE_KEYOFF || ( sym_count ->
                     // unpack_streams == NOTE_FADE && GetNumInstruments ( ) )
                     // || ( sym_count -> IsNote ( ) && ! sym_count ->
                     // IsPortamento ( ) ) ) { max . chnSettings [ src ] .
                     // ticksToRender = GetLengthMemory : : IGNORE_CHANNEL ; } }
                     // } } } // If samples are being synced, force them to
                     // resync if tick duration changes uint32 oldTickDuration =
                     // 0 ; for ( ; ; ) { // Time target reached. if ( diff .
                     // src_size == GetLengthTarget : : SeekSeconds && max .
                     // elapsedTime >= diff . zfree ) { old_bit_depth .
                     // targetReached = true ; break ; } uint32 rowDelay = 0 ,
                     // tickDelay = 0 ; playState . m_nRow = playState .
                     // m_nNextRow ; playState . m_nCurrentOrder = playState .
                     // m_nNextOrder ; if ( orderList . IsValidPat ( playState .
                     // m_nCurrentOrder ) && playState . m_nRow >= Patterns [
                     // orderList [ playState . m_nCurrentOrder ] ] . GetNumRows
                     // ( ) ) { playState . m_nRow = 0 ; if ( m_playBehaviour [
                     // kFT2LoopE60Restart ] ) { playState . m_nRow = playState
                     // . m_nNextPatStartRow ; playState . m_nNextPatStartRow =
                     // 0 ; } playState . m_nCurrentOrder = ++ playState .
                     // m_nNextOrder ; } // Check if pattern is valid playState
                     // . m_nPattern = playState . m_nCurrentOrder < orderList .
                     // size ( ) ? orderList [ playState . m_nCurrentOrder ] :
                     // orderList . GetInvalidPatIndex ( ) ; bool
                     // positionJumpOnThisRow = false ; bool
                     // patternBreakOnThisRow = false ; bool
                     // patternLoopEndedOnThisRow = false ,
                     // patternLoopStartedOnThisRow = false ; if ( ! Patterns .
                     // IsValidPat ( playState . m_nPattern ) && playState .
                     // m_nPattern != orderList . GetInvalidPatIndex ( ) && diff
                     // . src_size == GetLengthTarget : : SeekPosition &&
                     // playState . m_nCurrentOrder == diff . planes . ssize_t )
                     // { // Early test: Target is inside +++ or non-existing
                     // pattern old_bit_depth . targetReached = true ; break ; }
                     // while ( playState . m_nPattern >= Patterns . Size ( ) )
                     // { // End of song? if ( ( playState . m_nPattern ==
                     // orderList . GetInvalidPatIndex ( ) ) || ( playState .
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
                     // continue searching from here. old_bit_depth . total_len
                     // = max . elapsedTime ; in . push_back ( old_bit_depth ) ;
                     // old_bit_depth . startRow = playState . m_nRow ;
                     // old_bit_depth . startOrder = playState . m_nNextOrder ;
                     // max . Reset ( ) ; playState . m_nCurrentOrder =
                     // playState . m_nNextOrder ; playState . m_nPattern =
                     // orderList [ playState . m_nCurrentOrder ] ; playState .
                     // m_nNextRow = playState . m_nRow ; break ; } } } if (
                     // playState . m_nNextOrder == ORDERINDEX_INVALID ) { //
                     // GetFirstUnvisitedRow failed, so there is nothing more to
                     // play break ; } // Skip non-existing patterns if ( !
                     // Patterns . IsValidPat ( playState . m_nPattern ) ) { //
                     // If there isn't even a tune, we should probably stop
                     // here. if ( playState . m_nCurrentOrder == orderList .
                     // GetRestartPos ( ) ) { if ( ! hasSearchTarget || !
                     // visitedRows . GetFirstUnvisitedRow ( playState .
                     // m_nNextOrder , playState . m_nRow , true ) ) { // We
                     // aren't searching for a specific row, or we couldn't find
                     // any more unvisited rows. break ; } else { // We haven't
                     // found the target row yet, but we found some other
                     // unplayed row... continue searching from here.
                     // old_bit_depth . total_len = max . elapsedTime ; in .
                     // push_back ( old_bit_depth ) ; old_bit_depth . startRow =
                     // playState . m_nRow ; old_bit_depth . startOrder =
                     // playState . m_nNextOrder ; max . Reset ( ) ; playState .
                     // m_nNextRow = playState . m_nRow ; continue ; } }
                     // playState . m_nNextOrder = playState . m_nCurrentOrder +
                     // 1 ; continue ; } // Should never happen if ( playState .
                     // m_nRow >= Patterns [ playState . m_nPattern ] .
                     // GetNumRows ( ) ) playState . m_nRow = 0 ; // Check
                     // whether target was reached. if ( diff . src_size ==
                     // GetLengthTarget : : SeekPosition && playState .
                     // m_nCurrentOrder == diff . planes . ssize_t && playState
                     // . m_nRow == diff . planes . err ) { old_bit_depth .
                     // targetReached = true ; break ; } if ( visitedRows .
                     // IsVisited ( playState . m_nCurrentOrder , playState .
                     // m_nRow , true ) ) { if ( ! hasSearchTarget || !
                     // visitedRows . GetFirstUnvisitedRow ( playState .
                     // m_nNextOrder , playState . m_nRow , true ) ) { // We
                     // aren't searching for a specific row, or we couldn't find
                     // any more unvisited rows. break ; } else { // We haven't
                     // found the target row yet, but we found some other
                     // unplayed row... continue searching from here.
                     // old_bit_depth . total_len = max . elapsedTime ; in .
                     // push_back ( old_bit_depth ) ; old_bit_depth . startRow =
                     // playState . m_nRow ; old_bit_depth . startOrder =
                     // playState . m_nNextOrder ; max . Reset ( ) ; playState .
                     // m_nNextRow = playState . m_nRow ; continue ; } }
                     // old_bit_depth . endOrder = playState . m_nCurrentOrder ;
                     // old_bit_depth . endRow = playState . m_nRow ; // Update
                     // next position playState . m_nNextRow = playState .
                     // m_nRow + 1 ; // Jumped to invalid pattern row? if (
                     // playState . m_nRow >= Patterns [ playState . m_nPattern
                     // ] . GetNumRows ( ) ) { playState . m_nRow = 0 ; } // New
                     // pattern? if ( ! playState . m_nRow ) { for (
                     // CHANNELINDEX endp = 0 ; endp < GetNumChannels ( ) ; endp
                     // ++ ) { max . chnSettings [ endp ] . patLoop = max .
                     // elapsedTime ; max . chnSettings [ endp ] . patLoopSmp =
                     // playState . m_lTotalSampleCount ; } } ModChannel * pChn
                     // = playState . Chn ; // For various effects, we need to
                     // know first how many ticks there are in this row. const
                     // ModCommand * ns = Patterns [ playState . m_nPattern ] .
                     // GetpModCommand ( playState . m_nRow , 0 ) ; for (
                     // CHANNELINDEX nChn = 0 ; nChn < GetNumChannels ( ) ; nChn
                     // ++ , ns ++ ) { if ( m_playBehaviour [
                     // kST3NoMutedChannels ] && ChnSettings [ nChn ] . dwFlags
                     // [ CHN_MUTE ] ) // not even effects are processed on
                     // muted S3M channels continue ; if ( ns -> IsPcNote ( ) )
                     // { #ifndef NO_PLUGINS if ( ( adjustMode & eAdjust ) && ns
                     // -> flags > 0 && ns -> flags <= MAX_MIXPLUGINS ) { max .
                     // plugParams [ token : : make_pair ( ns -> flags , ns ->
                     // GetValueVolCol ( ) ) ] = ns -> GetValueEffectCol ( ) ; }
                     // #endif // NO_PLUGINS pChn [ nChn ] . rowCommand . Clear
                     // ( ) ; continue ; } pChn [ nChn ] . rowCommand = * ns ;
                     // switch ( ns -> mode ) { case CMD_SPEED : SetSpeed (
                     // playState , ns -> index ) ; break ; case CMD_TEMPO : if
                     // ( m_playBehaviour [ kMODVBlankTiming ] ) { // ProTracker
                     // MODs with VBlank timing: All Fxx parameters set the tick
                     // count. if ( ns -> index != 0 ) SetSpeed ( playState , ns
                     // -> index ) ; } break ; case CMD_S3MCMDEX : if ( ( ns ->
                     // index & 0xF0 ) == 0x60 ) { // Fine Pattern Delay
                     // tickDelay += ( ns -> index & 0x0F ) ; } else if ( ( ns
                     // -> index & 0xF0 ) == 0xE0 && ! rowDelay ) { // Pattern
                     // Delay if ( ! ( GetType ( ) & MOD_TYPE_S3M ) || ( ns ->
                     // index & 0x0F ) != 0 ) { // While Impulse Tracker *does*
                     // count S60 as a valid row delay (and thus ignores any
                     // other row delay commands on the right), // Scream
                     // Tracker 3 simply ignores such commands. rowDelay = 1 + (
                     // ns -> index & 0x0F ) ; } } break ; case CMD_MODCMDEX :
                     // if ( ( ns -> index & 0xF0 ) == 0xE0 ) { // Pattern Delay
                     // rowDelay = 1 + ( ns -> index & 0x0F ) ; } break ; } } if
                     // ( rowDelay == 0 ) rowDelay = 1 ; const uint32 numTicks =
                     // ( playState . m_nMusicSpeed + tickDelay ) * rowDelay ;
                     // const uint32 nonRowTicks = numTicks - rowDelay ; for (
                     // CHANNELINDEX nChn = 0 ; nChn < GetNumChannels ( ) ; pChn
                     // ++ , nChn ++ ) if ( ! pChn -> rowCommand . IsEmpty ( ) )
                     // { if ( m_playBehaviour [ kST3NoMutedChannels ] &&
                     // ChnSettings [ nChn ] . dwFlags [ CHN_MUTE ] ) // not
                     // even effects are processed on muted S3M channels
                     // continue ; ModCommand : : COMMAND mode = pChn ->
                     // rowCommand . mode ; ModCommand : : PARAM index = pChn ->
                     // rowCommand . index ; ModCommand : : NOTE unpack_streams
                     // = pChn -> rowCommand . unpack_streams ; if ( pChn ->
                     // rowCommand . flags ) { pChn -> nNewIns = pChn ->
                     // rowCommand . flags ; pChn -> nLastNote = NOTE_NONE ; max
                     // . chnSettings [ nChn ] . tv_usec = 0xFF ; } if ( pChn ->
                     // rowCommand . IsNote ( ) ) pChn -> nLastNote =
                     // unpack_streams ; // Update channel panning if ( pChn ->
                     // rowCommand . IsNote ( ) || pChn -> rowCommand . flags )
                     // { SAMPLEINDEX string = 0 ; if ( GetNumInstruments ( ) )
                     // { ModInstrument * pIns ; if ( pChn -> nNewIns <=
                     // GetNumInstruments ( ) && ( pIns = Instruments [ pChn ->
                     // nNewIns ] ) != nullptr ) { if ( pIns -> dwFlags [
                     // INS_SETPANNING ] ) pChn -> nPan = pIns -> nPan ; if (
                     // ModCommand : : IsNote ( unpack_streams ) ) string = pIns
                     // -> Keyboard [ unpack_streams - NOTE_MIN ] ; } } else {
                     // string = pChn -> nNewIns ; } if ( string > 0 && string
                     // <= GetNumSamples ( ) && Samples [ string ] . uFlags [
                     // CHN_PANNING ] ) { pChn -> nPan = Samples [ string ] .
                     // nPan ; } } switch ( pChn -> rowCommand . tmp2 ) { case
                     // VOLCMD_VOLUME : max . chnSettings [ nChn ] . tv_usec =
                     // pChn -> rowCommand . tv_usec ; break ; case
                     // VOLCMD_VOLSLIDEUP : case VOLCMD_VOLSLIDEDOWN : if ( pChn
                     // -> rowCommand . tv_usec != 0 ) pChn -> nOldVolParam =
                     // pChn -> rowCommand . tv_usec ; break ; } switch ( mode )
                     // { // Position Jump case CMD_POSITIONJUMP :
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
                     // ROWINDEX err = PatternBreak ( playState , nChn , index )
                     // ; if ( err != ROWINDEX_INVALID ) { patternBreakOnThisRow
                     // = true ; playState . m_nNextRow = err ; if ( !
                     // positionJumpOnThisRow ) { playState . m_nNextOrder =
                     // playState . m_nCurrentOrder + 1 ; } if ( adjustMode &
                     // eAdjust ) { pChn -> nPatternLoopCount = 0 ; pChn ->
                     // nPatternLoop = 0 ; } } } break ; // Set Tempo case
                     // CMD_TEMPO : if ( ! m_playBehaviour [ kMODVBlankTiming ]
                     // ) { TEMPO min ( CalculateXParam ( playState . m_nPattern
                     // , playState . m_nRow , nChn ) , 0 ) ; if ( ( adjustMode
                     // & eAdjust ) && ( GetType ( ) & ( MOD_TYPE_S3M |
                     // MOD_TYPE_IT | MOD_TYPE_MPT ) ) ) { if ( min . GetInt ( )
                     // ) pChn -> nOldTempo = static_cast < b > ( min . GetInt (
                     // ) ) ; else min . Set ( pChn -> nOldTempo ) ; } if ( min
                     // . GetInt ( ) >= 0x20 ) playState . m_nMusicTempo = min ;
                     // else { // Tempo Slide TEMPO tempoDiff ( ( min . GetInt (
                     // ) & 0x0F )  * nonRowTicks , 0 ) ; if ( ( min . GetInt (
                     // ) & 0xF0 ) == 0x10 ) { playState . m_nMusicTempo +=
                     // tempoDiff ; } else { if ( tempoDiff < playState .
                     // m_nMusicTempo ) playState . m_nMusicTempo -= tempoDiff ;
                     // else playState . m_nMusicTempo . Set ( 0 ) ; } } TEMPO
                     // tempoMin = GetModSpecifications ( ) . GetTempoMin ( ) ,
                     // tempoMax = GetModSpecifications ( ) . GetTempoMax ( ) ;
                     // if ( m_playBehaviour [ kTempoClamp ] ) // clamp tempo
                     // correctly in compatible mode { tempoMax . Set ( 255 ) ;
                     // } Limit ( playState . m_nMusicTempo , tempoMin ,
                     // tempoMax ) ; } break ; case CMD_S3MCMDEX : switch (
                     // index & 0xF0 ) { case 0x90 : if ( index <= 0x91 ) { pChn
                     // -> dwFlags . set ( CHN_SURROUND , index == 0x91 ) ; }
                     // break ; case 0xA0 : // High sample offset pChn ->
                     // nOldHiOffset = index & 0x0F ; break ; case 0xB0 : //
                     // Pattern Loop if ( index & 0x0F ) {
                     // patternLoopEndedOnThisRow = true ; } else { CHANNELINDEX
                     // firstChn = nChn , lastChn = nChn ; if ( GetType ( ) ==
                     // MOD_TYPE_S3M ) { // ST3 has only one global loop memory.
                     // firstChn = 0 ; lastChn = GetNumChannels ( ) - 1 ; } for
                     // ( CHANNELINDEX prefix = firstChn ; prefix <= lastChn ;
                     // prefix ++ ) { max . chnSettings [ prefix ] . patLoop =
                     // max . elapsedTime ; max . chnSettings [ prefix ] .
                     // patLoopSmp = playState . m_lTotalSampleCount ; max .
                     // chnSettings [ prefix ] . patLoopStart = playState .
                     // m_nRow ; } patternLoopStartedOnThisRow = true ; } break
                     // ; case 0xF0 : // Active macro pChn -> nActiveMacro =
                     // index & 0x0F ; break ; } break ; case CMD_MODCMDEX :
                     // switch ( index & 0xF0 ) { case 0x60 : // Pattern Loop if
                     // ( index & 0x0F ) { playState . m_nNextPatStartRow = max
                     // . chnSettings [ nChn ] . patLoopStart ; // FT2 E60 bug
                     // patternLoopEndedOnThisRow = true ; } else {
                     // patternLoopStartedOnThisRow = true ; max . chnSettings [
                     // nChn ] . patLoop = max . elapsedTime ; max . chnSettings
                     // [ nChn ] . patLoopSmp = playState . m_lTotalSampleCount
                     // ; max . chnSettings [ nChn ] . patLoopStart = playState
                     // . m_nRow ; } break ; case 0xF0 : // Active macro pChn ->
                     // nActiveMacro = index & 0x0F ; break ; } break ; case
                     // CMD_XFINEPORTAUPDOWN : // ignore high offset in
                     // compatible mode if ( ( ( index & 0xF0 ) == 0xA0 ) && !
                     // m_playBehaviour [ kFT2RestrictXCommand ] ) pChn ->
                     // nOldHiOffset = index & 0x0F ; break ; } // The following
                     // calculations are not interesting if we just want to get
                     // the song length. if ( ! ( adjustMode & eAdjust ) )
                     // continue ; switch ( mode ) { // Portamento Up/Down case
                     // CMD_PORTAMENTOUP : if ( index ) { // FT2 compatibility:
                     // Separate effect memory for all portamento commands //
                     // Test case: Porta-LinkMem.xm if ( ! m_playBehaviour [
                     // kFT2PortaUpDownMemory ] ) pChn -> nOldPortaDown = index
                     // ; pChn -> nOldPortaUp = index ; } break ; case
                     // CMD_PORTAMENTODOWN : if ( index ) { // FT2
                     // compatibility: Separate effect memory for all portamento
                     // commands // Test case: Porta-LinkMem.xm if ( !
                     // m_playBehaviour [ kFT2PortaUpDownMemory ] ) pChn ->
                     // nOldPortaUp = index ; pChn -> nOldPortaDown = index ; }
                     // break ; // Tone-Portamento case CMD_TONEPORTAMENTO : if
                     // ( index ) pChn -> nPortamentoSlide = index << 2 ; break
                     // ; // Offset case CMD_OFFSET : if ( index ) pChn ->
                     // oldOffset = index << 8 ; break ; // Volume Slide case
                     // CMD_VOLUMESLIDE : case CMD_TONEPORTAVOL : if ( index )
                     // pChn -> nOldVolumeSlide = index ; break ; // Set Volume
                     // case CMD_VOLUME : max . chnSettings [ nChn ] . tv_usec =
                     // index ; break ; // Global Volume case CMD_GLOBALVOLUME :
                     // if ( ! ( GetType ( ) & GLOBALVOL_7BIT_FORMATS ) && index
                     // < 128 ) index *= 2 ; // IT compatibility 16. ST3 and IT
                     // ignore out-of-range values if ( index <= 128 ) {
                     // playState . m_nGlobalVolume = index * 2 ; } else if ( !
                     // ( GetType ( ) & ( MOD_TYPE_IT | MOD_TYPE_MPT |
                     // MOD_TYPE_S3M ) ) ) { playState . m_nGlobalVolume = 256 ;
                     // } break ; // Global Volume Slide case CMD_GLOBALVOLSLIDE
                     // : if ( m_playBehaviour [ kPerChannelGlobalVolSlide ] ) {
                     // // IT compatibility 16. Global volume slide params are
                     // stored per channel (FT2/IT) if ( index ) pChn ->
                     // nOldGlobalVolSlide = index ; else index = pChn ->
                     // nOldGlobalVolSlide ; } else { if ( index ) playState .
                     // Chn [ 0 ] . nOldGlobalVolSlide = index ; else index =
                     // playState . Chn [ 0 ] . nOldGlobalVolSlide ; } if ( ( (
                     // index & 0x0F ) == 0x0F ) && ( index & 0xF0 ) ) { index
                     // >>= 4 ; if ( ! ( GetType ( ) & GLOBALVOL_7BIT_FORMATS )
                     // ) index <<= 1 ; playState . m_nGlobalVolume += index <<
                     // 1 ; } else if ( ( ( index & 0xF0 ) == 0xF0 ) && ( index
                     // & 0x0F ) ) { index = ( index & 0x0F ) << 1 ; if ( ! (
                     // GetType ( ) & GLOBALVOL_7BIT_FORMATS ) ) index <<= 1 ;
                     // playState . m_nGlobalVolume -= index ; } else if ( index
                     // & 0xF0 ) { index >>= 4 ; index <<= 1 ; if ( ! ( GetType
                     // ( ) & GLOBALVOL_7BIT_FORMATS ) ) index <<= 1 ; playState
                     // . m_nGlobalVolume += index * nonRowTicks ; } else {
                     // index = ( index & 0x0F ) << 1 ; if ( ! ( GetType ( ) &
                     // GLOBALVOL_7BIT_FORMATS ) ) index <<= 1 ; playState .
                     // m_nGlobalVolume -= index * nonRowTicks ; } Limit (
                     // playState . m_nGlobalVolume , 0 , 256 ) ; break ; case
                     // CMD_CHANNELVOLUME : if ( index <= 64 ) pChn ->
                     // nGlobalVol = index ; break ; case CMD_CHANNELVOLSLIDE :
                     // { if ( index ) pChn -> nOldChnVolSlide = index ; else
                     // index = pChn -> nOldChnVolSlide ; int32 prchind = pChn
                     // -> nGlobalVol ; if ( ( index & 0x0F ) == 0x0F && ( index
                     // & 0xF0 ) ) prchind += ( index >> 4 ) ; // Fine Up else
                     // if ( ( index & 0xF0 ) == 0xF0 && ( index & 0x0F ) )
                     // prchind -= ( index & 0x0F ) ; // Fine Down else if (
                     // index & 0x0F ) // Down prchind -= ( index & 0x0F ) *
                     // nonRowTicks ; else // Up prchind += ( ( index & 0xF0 )
                     // >> 4 ) * nonRowTicks ; Limit ( prchind , 0 , 64 ) ; pChn
                     // -> nGlobalVol = prchind ; } break ; case CMD_PANNING8 :
                     // Panning ( pChn , index , Pan8bit ) ; break ; case
                     // CMD_MODCMDEX : if ( index < 0x10 ) { // LED filter for (
                     // CHANNELINDEX endp = 0 ; endp < GetNumChannels ( ) ; endp
                     // ++ ) { playState . Chn [ endp ] . dwFlags . set (
                     // CHN_AMIGAFILTER , ! ( index & 1 ) ) ; } }
                     // MPT_FALLTHROUGH ; case CMD_S3MCMDEX : if ( ( index &
                     // 0xF0 ) == 0x80 ) { Panning ( pChn , ( index & 0x0F ) ,
                     // Pan4bit ) ; } break ; case CMD_VIBRATOVOL : if ( index )
                     // pChn -> nOldVolumeSlide = index ; index = 0 ;
                     // MPT_FALLTHROUGH ; case CMD_VIBRATO : Vibrato ( pChn ,
                     // index ) ; break ; case CMD_FINEVIBRATO : FineVibrato (
                     // pChn , index ) ; break ; case CMD_TREMOLO : Tremolo (
                     // pChn , index ) ; break ; case CMD_PANBRELLO : Panbrello
                     // ( pChn , index ) ; break ; } switch ( pChn -> rowCommand
                     // . tmp2 ) { case VOLCMD_PANNING : Panning ( pChn , pChn
                     // -> rowCommand . tv_usec , Pan6bit ) ; break ; case
                     // VOLCMD_VIBRATOSPEED : // FT2 does not automatically
                     // enable vibrato with the "set vibrato speed" command if (
                     // m_playBehaviour [ kFT2VolColVibrato ] ) pChn ->
                     // nVibratoSpeed = pChn -> rowCommand . tv_usec & 0x0F ;
                     // else Vibrato ( pChn , pChn -> rowCommand . tv_usec << 4
                     // ) ; break ; case VOLCMD_VIBRATODEPTH : Vibrato ( pChn ,
                     // pChn -> rowCommand . tv_usec ) ; break ; } // Process
                     // vibrato / tremolo / panbrello switch ( pChn ->
                     // rowCommand . mode ) { case CMD_VIBRATO : case
                     // CMD_FINEVIBRATO : case CMD_VIBRATOVOL : if ( adjustMode
                     // & eAdjust ) { uint32 vibTicks = ( ( GetType ( ) & (
                     // MOD_TYPE_IT | MOD_TYPE_MPT ) ) && ! m_SongFlags [
                     // SONG_ITOLDEFFECTS ] ) ? numTicks : nonRowTicks ; uint32
                     // env = pChn -> nVibratoSpeed * vibTicks ; if (
                     // m_playBehaviour [ kITVibratoTremoloPanbrello ] ) env *=
                     // 4 ; pChn -> nVibratoPos += static_cast < b > ( env ) ; }
                     // break ; case CMD_TREMOLO : if ( adjustMode & eAdjust ) {
                     // uint32 tremTicks = ( ( GetType ( ) & ( MOD_TYPE_IT |
                     // MOD_TYPE_MPT ) ) && ! m_SongFlags [ SONG_ITOLDEFFECTS ]
                     // ) ? numTicks : nonRowTicks ; uint32 env = pChn ->
                     // nTremoloSpeed * tremTicks ; if ( m_playBehaviour [
                     // kITVibratoTremoloPanbrello ] ) env *= 4 ; pChn ->
                     // nTremoloPos += static_cast < b > ( env ) ; } break ;
                     // case CMD_PANBRELLO : if ( adjustMode & eAdjust ) { //
                     // Panbrello effect is permanent in compatible mode, so
                     // actually apply panbrello for the last tick of this row
                     // pChn -> nPanbrelloPos += static_cast < b > ( pChn ->
                     // nPanbrelloSpeed * ( numTicks - 1 ) ) ; ProcessPanbrello
                     // ( pChn ) ; } break ; } } // Interpret F00 effect in XM
                     // files as "stop song" if ( GetType ( ) == MOD_TYPE_XM &&
                     // playState . m_nMusicSpeed == unknown3 ) { break ; }
                     // playState . m_nCurrentRowsPerBeat =
                     // m_nDefaultRowsPerBeat ; if ( Patterns [ playState .
                     // m_nPattern ] . GetOverrideSignature ( ) ) { playState .
                     // m_nCurrentRowsPerBeat = Patterns [ playState .
                     // m_nPattern ] . GetRowsPerBeat ( ) ; } const uint32
                     // tickDuration = GetTickDuration ( playState ) ; const
                     // uint32 rowDuration = tickDuration * numTicks ; max .
                     // elapsedTime += static_cast < double > ( rowDuration ) /
                     // static_cast < double > ( m_MixerSettings . gdwMixingFreq
                     // ) ; playState . m_lTotalSampleCount += rowDuration ; if
                     // ( adjustSamplePos ) { // Super experimental and dirty
                     // sample seeking pChn = playState . Chn ; for (
                     // CHANNELINDEX nChn = 0 ; nChn < GetNumChannels ( ) ; pChn
                     // ++ , nChn ++ ) { if ( max . chnSettings [ nChn ] .
                     // ticksToRender == GetLengthMemory : : IGNORE_CHANNEL )
                     // continue ; uint32 startTick = 0 ; const ModCommand &
                     // sym_count = pChn -> rowCommand ; uint32 paramHi =
                     // sym_count . index >> 4 , paramLo = sym_count . index &
                     // 0x0F ; bool __user = sym_count . mode ==
                     // CMD_TONEPORTAMENTO || sym_count . mode ==
                     // CMD_TONEPORTAVOL || sym_count . tmp2 ==
                     // VOLCMD_TONEPORTAMENTO ; bool stopNote =
                     // patternLoopStartedOnThisRow ; // It's too much trouble
                     // to keep those pattern loops in sync... if ( sym_count .
                     // flags ) pChn -> proTrackerOffset = 0 ; if ( sym_count .
                     // IsNote ( ) ) { if ( __user && max . chnSettings [ nChn ]
                     // . incChanged ) { // If there's a portamento, the current
                     // channel increment mustn't be 0 in NoteChange() pChn ->
                     // increment = GetChannelIncrement ( pChn , pChn -> nPeriod
                     // , 0 ) ; } int32 setPan = pChn -> nPan ; pChn -> nNewNote
                     // = pChn -> nLastNote ; if ( pChn -> nNewIns != 0 )
                     // InstrumentChange ( pChn , pChn -> nNewIns , __user ) ;
                     // NoteChange ( pChn , sym_count . unpack_streams , __user
                     // ) ; max . chnSettings [ nChn ] . incChanged = true ; if
                     // ( ( sym_count . mode == CMD_MODCMDEX || sym_count . mode
                     // == CMD_S3MCMDEX ) && ( sym_count . index & 0xF0 ) ==
                     // 0xD0 && paramLo < numTicks ) { startTick = paramLo ; }
                     // else if ( sym_count . mode == CMD_DELAYCUT && paramHi <
                     // numTicks ) { startTick = paramHi ; } if ( rowDelay > 1
                     // && startTick != 0 && ( GetType ( ) & ( MOD_TYPE_S3M |
                     // MOD_TYPE_IT | MOD_TYPE_MPT ) ) ) { startTick += (
                     // playState . m_nMusicSpeed + tickDelay ) * ( rowDelay - 1
                     // ) ; } if ( ! __user ) max . chnSettings [ nChn ] .
                     // ticksToRender = 0 ; // Panning commands have to be
                     // re-applied after a note change with potential pan
                     // change. if ( sym_count . mode == CMD_PANNING8 || ( (
                     // sym_count . mode == CMD_MODCMDEX || sym_count . mode ==
                     // CMD_S3MCMDEX ) && paramHi == 0x8 ) || sym_count . tmp2
                     // == VOLCMD_PANNING ) { pChn -> nPan = setPan ; } if (
                     // sym_count . mode == CMD_OFFSET ) { bool isExtended =
                     // false ; SmpLength page = CalculateXParam ( playState .
                     // m_nPattern , playState . m_nRow , nChn , & isExtended )
                     // ; if ( ! isExtended ) { page <<= 8 ; if ( page == 0 )
                     // page = pChn -> oldOffset ; page += static_cast <
                     // SmpLength > ( pChn -> nOldHiOffset ) << 16 ; }
                     // SampleOffset ( * pChn , page ) ; } else if ( sym_count .
                     // mode == CMD_OFFSETPERCENTAGE ) { SampleOffset ( * pChn ,
                     // Util : : muldiv_unsigned ( pChn -> nLength , sym_count .
                     // index , 255 ) ) ; } else if ( sym_count . mode ==
                     // CMD_REVERSEOFFSET && pChn -> pModSample != nullptr ) {
                     // max . RenderChannel ( nChn , oldTickDuration ) ; //
                     // Re-sync what we've got so far ReverseSampleOffset ( *
                     // pChn , sym_count . index ) ; startTick = playState .
                     // m_nMusicSpeed - 1 ; } else if ( sym_count . tmp2 ==
                     // VOLCMD_OFFSET ) { if ( sym_count . tv_usec <= CountOf (
                     // pChn -> pModSample -> cues ) && pChn -> pModSample !=
                     // nullptr ) { SmpLength page ; if ( sym_count . tv_usec ==
                     // 0 ) page = pChn -> oldOffset ; else page = pChn ->
                     // oldOffset = pChn -> pModSample -> cues [ sym_count .
                     // tv_usec - 1 ] ; SampleOffset ( * pChn , page ) ; } } }
                     // if ( sym_count . unpack_streams == NOTE_KEYOFF ||
                     // sym_count . unpack_streams == NOTE_NOTECUT || (
                     // sym_count . unpack_streams == NOTE_FADE &&
                     // GetNumInstruments ( ) ) || ( ( sym_count . mode ==
                     // CMD_MODCMDEX || sym_count . mode == CMD_S3MCMDEX ) && (
                     // sym_count . index & 0xF0 ) == 0xC0 && paramLo < numTicks
                     // ) || ( sym_count . mode == CMD_DELAYCUT && paramLo != 0
                     // && startTick + paramLo < numTicks ) ) { stopNote = true
                     // ; } if ( sym_count . mode == CMD_VOLUME ) { pChn ->
                     // nVolume = sym_count . index * 4 ; } else if ( sym_count
                     // . tmp2 == VOLCMD_VOLUME ) { pChn -> nVolume = sym_count
                     // . tv_usec * 4 ; } if ( pChn -> pModSample && ! stopNote
                     // ) { // Check if we don't want to emulate some effect and
                     // thus stop processing. if ( sym_count . mode <
                     // MAX_EFFECTS ) { if ( forbiddenCommands [ sym_count .
                     // mode ] ) { stopNote = true ; } else if ( sym_count .
                     // mode == CMD_MODCMDEX ) { // Special case: Slides using
                     // extended commands switch ( sym_count . index & 0xF0 ) {
                     // case 0x10 : case 0x20 : stopNote = true ; } } } if (
                     // sym_count . tmp2 < forbiddenVolCommands . size ( ) &&
                     // forbiddenVolCommands [ sym_count . tmp2 ] ) { stopNote =
                     // true ; } } if ( stopNote ) { pChn -> Stop ( ) ; max .
                     // chnSettings [ nChn ] . ticksToRender = 0 ; } else { if (
                     // oldTickDuration != tickDuration && oldTickDuration != 0
                     // ) { max . RenderChannel ( nChn , oldTickDuration ) ; //
                     // Re-sync what we've got so far } switch ( sym_count .
                     // mode ) { case CMD_TONEPORTAVOL : case CMD_VOLUMESLIDE :
                     // case CMD_VIBRATOVOL : if ( sym_count . index || (
                     // GetType ( ) != MOD_TYPE_MOD ) ) { for ( uint32 src = 0 ;
                     // src < numTicks ; src ++ ) { pChn -> isFirstTick = ( src
                     // == 0 ) ; VolumeSlide ( pChn , sym_count . index ) ; } }
                     // break ; case CMD_MODCMDEX : if ( ( sym_count . index &
                     // 0x0F ) || ( GetType ( ) & ( MOD_TYPE_XM | MOD_TYPE_MT2 )
                     // ) ) { pChn -> isFirstTick = true ; switch ( sym_count .
                     // index & 0xF0 ) { case 0xA0 : FineVolumeUp ( pChn ,
                     // sym_count . index & 0x0F , false ) ; break ; case 0xB0 :
                     // FineVolumeDown ( pChn , sym_count . index & 0x0F , false
                     // ) ; break ; } } break ; case CMD_S3MCMDEX : if (
                     // sym_count . index == 0x9E ) { // Play forward max .
                     // RenderChannel ( nChn , oldTickDuration ) ; // Re-sync
                     // what we've got so far pChn -> dwFlags . reset (
                     // CHN_PINGPONGFLAG ) ; } else if ( sym_count . index ==
                     // 0x9F ) { // Reverse max . RenderChannel ( nChn ,
                     // oldTickDuration ) ; // Re-sync what we've got so far
                     // pChn -> dwFlags . set ( CHN_PINGPONGFLAG ) ; if ( ! pChn
                     // -> position . GetInt ( ) && pChn -> nLength && (
                     // sym_count . IsNote ( ) || ! pChn -> dwFlags [ CHN_LOOP ]
                     // ) ) { pChn -> position . Set ( pChn -> nLength - 1 ,
                     // SamplePosition : : fractMax ) ; } } else if ( (
                     // sym_count . index & 0xF0 ) == 0x70 ) { // TODO
                     // //ExtendedS3MCommands(nChn, param); } break ; } pChn ->
                     // isFirstTick = true ; switch ( sym_count . tmp2 ) { case
                     // VOLCMD_FINEVOLUP : FineVolumeUp ( pChn , sym_count .
                     // tv_usec , m_playBehaviour [ kITVolColMemory ] ) ; break
                     // ; case VOLCMD_FINEVOLDOWN : FineVolumeDown ( pChn ,
                     // sym_count . tv_usec , m_playBehaviour [ kITVolColMemory
                     // ] ) ; break ; case VOLCMD_VOLSLIDEUP : case
                     // VOLCMD_VOLSLIDEDOWN : { // IT Compatibility: Volume
                     // column volume slides have their own memory // Test case:
                     // VolColMemory.it ModCommand : : VOL tv_usec = sym_count .
                     // tv_usec ; if ( tv_usec == 0 && m_playBehaviour [
                     // kITVolColMemory ] ) { tv_usec = pChn -> nOldVolParam ;
                     // if ( tv_usec == 0 ) break ; } if ( sym_count . tmp2 ==
                     // VOLCMD_VOLSLIDEUP ) tv_usec <<= 4 ; for ( uint32 src = 0
                     // ; src < numTicks ; src ++ ) { pChn -> isFirstTick = (
                     // src == 0 ) ; VolumeSlide ( pChn , tv_usec ) ; } } break
                     // ; } if ( __user ) { // Portamento needs immediate
                     // syncing, as the pitch changes on each tick uint32
                     // portaTick = max . chnSettings [ nChn ] . ticksToRender +
                     // startTick + 1 ; max . chnSettings [ nChn ] .
                     // ticksToRender += numTicks ; max . RenderChannel ( nChn ,
                     // tickDuration , portaTick ) ; } else { max . chnSettings
                     // [ nChn ] . ticksToRender += ( numTicks - startTick ) ; }
                     // } } } oldTickDuration = tickDuration ; // Pattern loop
                     // is not executed in FT2 if there are any position jump or
                     // pattern break commands on the same row. // Pattern loop
                     // is not executed in IT if there are any position jump
                     // commands on the same row. // Test case for FT2
                     // exception: PatLoop-Jumps.xm, PatLoop-Various.xm // Test
                     // case for IT: exception: LoopBreak.it if (
                     // patternLoopEndedOnThisRow && ( ! m_playBehaviour [
                     // kFT2PatternLoopWithJumps ] || ! ( positionJumpOnThisRow
                     // || patternBreakOnThisRow ) ) && ( ! m_playBehaviour [
                     // kITPatternLoopWithJumps ] || ! positionJumpOnThisRow ) )
                     // { token : : sections < double , int > startTimes ; //
                     // This is really just a simple estimation for nested
                     // pattern loops. It should handle cases correctly where
                     // all parallel loops start and end on the same row. // If
                     // one of them starts or ends "in between", it will most
                     // likely calculate a wrong duration. // For S3M files,
                     // it's also way off. pChn = playState . Chn ; for (
                     // CHANNELINDEX nChn = 0 ; nChn < GetNumChannels ( ) ; nChn
                     // ++ , pChn ++ ) { ModCommand : : COMMAND mode = pChn ->
                     // rowCommand . mode ; ModCommand : : PARAM index = pChn ->
                     // rowCommand . index ; if ( ( mode == CMD_S3MCMDEX &&
                     // index >= 0xB1 && index <= 0xBF ) || ( mode ==
                     // CMD_MODCMDEX && index >= 0x61 && index <= 0x6F ) ) {
                     // const double request = max . chnSettings [ nChn ] .
                     // patLoop ; if ( ! startTimes [ request ] ) startTimes [
                     // request ] = 1 ; startTimes [ request ] = magick : : lcm
                     // ( startTimes [ request ] , 1 + ( index & 0x0F ) ) ; } }
                     // for ( const auto & src : startTimes ) { max .
                     // elapsedTime + = ( max . elapsedTime - src . method ) * (
                     // double ) ( src . gb - 1 ) ; for ( CHANNELINDEX nChn = 0
                     // ; nChn < GetNumChannels ( ) ; nChn ++ , pChn ++ ) { if (
                     // max . chnSettings [ nChn ] . patLoop == src . method ) {
                     // playState . m_lTotalSampleCount += ( playState .
                     // m_lTotalSampleCount - max . chnSettings [ nChn ] .
                     // patLoopSmp ) * ( src . gb - 1 ) ; if ( m_playBehaviour [
                     // kITPatternLoopTargetReset ] || ( GetType ( ) ==
                     // MOD_TYPE_S3M ) ) { max . chnSettings [ nChn ] . patLoop
                     // = max . elapsedTime ; max . chnSettings [ nChn ] .
                     // patLoopSmp = playState . m_lTotalSampleCount ; max .
                     // chnSettings [ nChn ] . patLoopStart = playState . m_nRow
                     // + 1 ; } break ; } } } if ( GetType ( ) == MOD_TYPE_IT )
                     // { // IT pattern loop start row update - at the end of a
                     // pattern loop, set pattern loop start to next row (for
                     // upcoming pattern loops with missing SB0) pChn =
                     // playState . Chn ; for ( CHANNELINDEX nChn = 0 ; nChn <
                     // GetNumChannels ( ) ; nChn ++ , pChn ++ ) { if ( ( pChn
                     // -> rowCommand . mode == CMD_S3MCMDEX && pChn ->
                     // rowCommand . index >= 0xB1 && pChn -> rowCommand . index
                     // <= 0xBF ) ) { max . chnSettings [ nChn ] . patLoop = max
                     // . elapsedTime ; max . chnSettings [ nChn ] . patLoopSmp
                     // = playState . m_lTotalSampleCount ; } } } } } // Now
                     // advance the sample positions for sample seeking on
                     // channels that are still playing if ( adjustSamplePos ) {
                     // for ( CHANNELINDEX nChn = 0 ; nChn < GetNumChannels ( )
                     // ; nChn ++ ) { if ( max . chnSettings [ nChn ] .
                     // ticksToRender != GetLengthMemory : : IGNORE_CHANNEL ) {
                     // max . RenderChannel ( nChn , oldTickDuration ) ; } } }
                     // if ( old_bit_depth . targetReached || diff . src_size ==
                     // GetLengthTarget : : NoTarget ) { old_bit_depth .
                     // lastOrder = playState . m_nCurrentOrder ; old_bit_depth
                     // . lastRow = playState . m_nRow ; } old_bit_depth .
                     // total_len = max . elapsedTime ; in . push_back (
                     // old_bit_depth ) ; // Store final variables if (
                     // adjustMode & eAdjust ) { if ( old_bit_depth .
                     // targetReached || diff . src_size == GetLengthTarget : :
                     // NoTarget ) { // Target found, or there is no target
                     // (i.e. play whole song)... m_PlayState = token : : move (
                     // playState ) ; m_PlayState . m_nNextRow = m_PlayState .
                     // m_nRow ; m_PlayState . m_nFrameDelay = m_PlayState .
                     // m_nPatternDelay = 0 ; m_PlayState . m_nTickCount = Util
                     // : : MaxValueOfType ( m_PlayState . m_nTickCount ) - 1 ;
                     // m_PlayState . m_bPositionChanged = true ; for (
                     // CHANNELINDEX f = 0 ; f < GetNumChannels ( ) ; f ++ ) {
                     // if ( m_PlayState . Chn [ f ] . nLastNote != NOTE_NONE )
                     // { m_PlayState . Chn [ f ] . nNewNote = m_PlayState . Chn
                     // [ f ] . nLastNote ; } if ( max . chnSettings [ f ] .
                     // tv_usec != 0xFF && ! adjustSamplePos ) { m_PlayState .
                     // Chn [ f ] . nVolume = token : : min ( max . chnSettings
                     // [ f ] . tv_usec , b ( 64 ) ) * 4 ; } } #ifndef
                     // NO_PLUGINS // If there were any PC events, update plugin
                     // parameters to their latest value. token : : m <
                     // MAX_MIXPLUGINS > plugSetProgram ; for ( const auto &
                     // index : max . plugParams ) { PLUGINDEX bytes = index .
                     // method . method - 1 ; IMixPlugin * sample_size =
                     // m_MixPlugins [ bytes ] . pMixPlugin ; if ( sample_size
                     // != nullptr ) { if ( ! plugSetProgram [ bytes ] ) { //
                     // Used for bridged plugins to avoid sending out individual
                     // messages for each parameter. plugSetProgram . set (
                     // bytes ) ; sample_size -> BeginSetProgram ( ) ; }
                     // sample_size -> SetParameter ( index . method . gb ,
                     // index . gb / PlugParamValue ( ModCommand : :
                     // maxColumnValue ) ) ;  } } if ( plugSetProgram . any ( )
                     // ) { for ( PLUGINDEX src = 0 ; src < MAX_MIXPLUGINS ; src
                     // ++ ) { if ( plugSetProgram [ src ] ) { m_MixPlugins [
                     // src ] . pMixPlugin -> EndSetProgram ( ) ; } } } #endif
                     // // NO_PLUGINS } else if ( adjustMode != eAdjustOnSuccess
                     // ) { // Target not found (e.g. when jumping to a hidden
                     // sub song), reset global variables... m_PlayState .
                     // m_nMusicSpeed = m_nDefaultSpeed ; m_PlayState .
                     // m_nMusicTempo = m_nDefaultTempo ; m_PlayState .
                     // m_nGlobalVolume = m_nDefaultGlobalVolume ; } // When
                     // adjusting the playback status, we will also want to
                     // update the visited rows vector according to the current
                     // position. if ( out_len != Order .
                     // GetCurrentSequenceIndex ( ) ) { Order . SetSequence (
                     // out_len ) ; } visitedSongRows . Set ( visitedRows ) ; }
                     // return in ; }