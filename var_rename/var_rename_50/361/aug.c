match_at(regex_t *reg, const UChar *str, const UChar *ptr,
         #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar
             *right_range,
         #endif const UChar *argv, UChar *protocol, OnigMatchArg *dst) {
  static UChar FinishCode[] = {OP_FINISH};
  int user_data, result, num_mem, endian, version;
  LengthType tlen, address;
  MemNumType line;
  RelAddrType net;
  UChar *s, *q, *sbegin;
  int methods;
  char *str_type;
  OnigStackType *u, *nbytes, *stk_end;
  OnigStackType *stkp; /* used as any purpose. */
  OnigStackIndex si;
  OnigStackIndex *repeat_stk;
  OnigStackIndex *link_section_name, *mem_end_stk;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int ci;
  unsigned char *state_check_buff = dst->state_check_buff;
  int pixel_info = reg->pixel_info;
#endif UChar *mid = reg->mid;
  OnigOptionType option = reg->options;
  OnigEncoding encode = reg->enc;
  OnigCaseFoldType case_fold_flag =
      reg->case_fold_flag; // n = reg->num_repeat + reg->num_mem * 2; version =
                           // reg -> stack_pop_level ; num_mem = reg -> num_mem
                           // ; STACK_INIT ( INIT_MATCH_STACK_SIZE ) ;
                           // UPDATE_FOR_STACK_REALLOC ; for ( user_data = 1 ;
                           // user_data <= num_mem ; user_data ++ ) {
                           // link_section_name [ user_data ] = mem_end_stk [
                           // user_data ] = INVALID_STACK_INDEX ; } #ifdef
                           // ONIG_DEBUG_MATCH fprintf ( stderr , "match_at:
                           // str: %d, end: %d, start: %d, sprev: %d\n" , ( int
                           // ) str , ( int ) ptr , ( int ) argv , ( int )
                           // protocol ) ; fprintf ( stderr , "size: %d, start
                           // offset: %d\n" , ( int ) ( ptr - str ) , ( int ) (
                           // argv - str ) ) ; #endif STACK_PUSH_ENSURED (
                           // STK_ALT , FinishCode ) ; /* bottom stack */ endian
                           // = ONIG_MISMATCH ; s = ( UChar * ) argv ; while ( 1
                           // ) { #ifdef ONIG_DEBUG_MATCH { UChar * q , * bp ,
                           // buf [ 50 ] ; int first ; fprintf ( stderr , "%4d>
                           // \"" , ( int ) ( s - str ) ) ; bp = buf ; for (
                           // user_data = 0 , q = s ; user_data < 7 && q < ptr ;
                           // user_data ++ ) { first = enclen ( encode , q ) ;
                           // while ( first -- > 0 ) * bp ++ = * q ++ ; } if ( q
                           // < ptr ) { xmemcpy ( bp , "...\"" , 4 ) ; bp += 4 ;
                           // } else { xmemcpy ( bp , "\"" , 1 ) ; bp += 1 ; } *
                           // bp = 0 ; fputs ( ( char * ) buf , stderr ) ; for (
                           // user_data = 0 ; user_data < 20 - ( bp - buf ) ;
                           // user_data ++ ) fputc ( ' ' , stderr ) ;
                           // onig_print_compiled_byte_code ( stderr , mid ,
                           // NULL , encode ) ; fprintf ( stderr , "\n" ) ; }
                           // #endif sbegin = s ; switch ( * mid ++ ) { case
                           // OP_END : MOP_IN ( OP_END ) ; result = s - argv ;
                           // if ( result > endian ) { OnigRegion * region ;
                           // #ifdef USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if (
                           // IS_FIND_LONGEST ( option ) ) { if ( result > dst
                           // -> endian ) { dst -> endian = result ; dst ->
                           // best_s = ( UChar * ) argv ; } else goto
                           // end_best_len ; } #endif endian = result ; region =
                           // dst -> region ; if ( region ) { #ifdef
                           // USE_POSIX_API_REGION_OPTION if ( IS_POSIX_REGION (
                           // dst -> options ) ) { posix_regmatch_t * rmt = (
                           // posix_regmatch_t * ) region ; rmt [ 0 ] . rm_so =
                           // argv - str ; rmt [ 0 ] . rm_eo = s - str ; for (
                           // user_data = 1 ; user_data <= num_mem ; user_data
                           // ++ ) { if ( mem_end_stk [ user_data ] !=
                           // INVALID_STACK_INDEX ) { if ( BIT_STATUS_AT ( reg
                           // -> bt_mem_start , user_data ) ) rmt [ user_data ]
                           // . rm_so = STACK_AT ( link_section_name [ user_data
                           // ] ) -> u . line . pstr - str ; else rmt [
                           // user_data ] . rm_so = ( UChar * ) ( ( void * ) (
                           // link_section_name [ user_data ] ) ) - str ; rmt [
                           // user_data ] . rm_eo = ( BIT_STATUS_AT ( reg ->
                           // bt_mem_end , user_data ) ? STACK_AT ( mem_end_stk
                           // [ user_data ] ) -> u . line . pstr : ( UChar * ) (
                           // ( void * ) mem_end_stk [ user_data ] ) ) - str ; }
                           // else { rmt [ user_data ] . rm_so = rmt [ user_data
                           // ] . rm_eo = ONIG_REGION_NOTPOS ; } } } else {
                           // #endif /* USE_POSIX_API_REGION_OPTION */ region ->
                           // beg [ 0 ] = argv - str ; region -> ptr [ 0 ] = s -
                           // str ; for ( user_data = 1 ; user_data <= num_mem ;
                           // user_data ++ ) { if ( mem_end_stk [ user_data ] !=
                           // INVALID_STACK_INDEX ) { if ( BIT_STATUS_AT ( reg
                           // -> bt_mem_start , user_data ) ) region -> beg [
                           // user_data ] = STACK_AT ( link_section_name [
                           // user_data ] ) -> u . line . pstr - str ; else
                           // region -> beg [ user_data ] = ( UChar * ) ( ( void
                           // * ) link_section_name [ user_data ] ) - str ;
                           // region -> ptr [ user_data ] = ( BIT_STATUS_AT (
                           // reg -> bt_mem_end , user_data ) ? STACK_AT (
                           // mem_end_stk [ user_data ] ) -> u . line . pstr : (
                           // UChar * ) ( ( void * ) mem_end_stk [ user_data ] )
                           // ) - str ; } else { region -> beg [ user_data ] =
                           // region -> ptr [ user_data ] = ONIG_REGION_NOTPOS ;
                           // } } #ifdef USE_CAPTURE_HISTORY if ( reg ->
                           // capture_history != 0 ) { int r ;
                           // OnigCaptureTreeNode * buffer ; if ( IS_NULL (
                           // region -> history_root ) ) { region ->
                           // history_root = buffer = history_node_new ( ) ;
                           // CHECK_NULL_RETURN_MEMERR ( buffer ) ; } else {
                           // buffer = region -> history_root ;
                           // history_tree_clear ( buffer ) ; } buffer -> group
                           // = 0 ; buffer -> beg = argv - str ; buffer -> ptr =
                           // s - str ; stkp = u ; r = make_capture_history_tree
                           // ( region -> history_root , & stkp , nbytes , (
                           // UChar * ) str , reg ) ; if ( r < 0 ) { endian = r
                           // ; /* error code */ goto finish ; } } #endif /*
                           // USE_CAPTURE_HISTORY */ #ifdef
                           // USE_POSIX_API_REGION_OPTION  } /* else
                           // IS_POSIX_REGION() */ #endif } /* if (region) */ }
                           // /* n > best_len */ #ifdef
                           // USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len
                           // : #endif MOP_OUT ; if ( IS_FIND_CONDITION ( option
                           // ) ) { if ( IS_FIND_NOT_EMPTY ( option ) && s ==
                           // argv ) { endian = ONIG_MISMATCH ; goto fail ; /*
                           // for retry */ } if ( IS_FIND_LONGEST ( option ) &&
                           // DATA_ENSURE_CHECK1 ) { goto fail ; /* for retry */
                           // } } /* default behavior: return first-matching
                           // result. */ goto finish ; break ; case OP_EXACT1 :
                           // MOP_IN ( OP_EXACT1 ) ; #if 0  DATA_ENSURE ( 1 ) ;
                           // if ( * mid != * s ) goto fail ; mid ++ ; s ++ ;
                           // #endif if ( * mid != * s ++ ) goto fail ;
                           // DATA_ENSURE ( 0 ) ; mid ++ ; MOP_OUT ; break ;
                           // case OP_EXACT1_IC : MOP_IN ( OP_EXACT1_IC ) ; {
                           // int first ; UChar * q , skb [
                           // ONIGENC_MBC_CASE_FOLD_MAXLEN ] ; DATA_ENSURE ( 1 )
                           // ; first = ONIGENC_MBC_CASE_FOLD ( encode , /*
                           // DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */
                           // case_fold_flag , & s , ptr , skb ) ; DATA_ENSURE (
                           // 0 ) ; q = skb ; while ( first -- > 0 ) { if ( *
                           // mid != * q ) { goto fail ; } mid ++ ; q ++ ; } }
                           // MOP_OUT ; break ; case OP_EXACT2 : MOP_IN (
                           // OP_EXACT2 ) ; DATA_ENSURE ( 2 ) ; if ( * mid != *
                           // s ) goto fail ; mid ++ ; s ++ ; if ( * mid != * s
                           // ) goto fail ; protocol = s ; mid ++ ; s ++ ;
                           // MOP_OUT ; continue ; break ; case OP_EXACT3 :
                           // MOP_IN ( OP_EXACT3 ) ; DATA_ENSURE ( 3 ) ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; protocol = s ; mid ++ ; s
                           // ++ ; MOP_OUT ; continue ; break ; case OP_EXACT4 :
                           // MOP_IN ( OP_EXACT4 ) ; DATA_ENSURE ( 4 ) ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; protocol = s ; mid ++ ; s
                           // ++ ; MOP_OUT ; continue ; break ; case OP_EXACT5 :
                           // MOP_IN ( OP_EXACT5 ) ; DATA_ENSURE ( 5 ) ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; protocol = s ; mid ++ ; s
                           // ++ ; MOP_OUT ; continue ; break ; case OP_EXACTN :
                           // MOP_IN ( OP_EXACTN ) ; GET_LENGTH_INC ( tlen , mid
                           // ) ; DATA_ENSURE ( tlen ) ; while ( tlen -- > 0 ) {
                           // if ( * mid ++ != * s ++ ) goto fail ; } protocol =
                           // s - 1 ; MOP_OUT ; continue ; break ; case
                           // OP_EXACTN_IC : MOP_IN ( OP_EXACTN_IC ) ; { int
                           // first ; UChar * q , * endp , skb [
                           // ONIGENC_MBC_CASE_FOLD_MAXLEN ] ; GET_LENGTH_INC (
                           // tlen , mid ) ; endp = mid + tlen ; while ( mid <
                           // endp ) { protocol = s ; DATA_ENSURE ( 1 ) ; first
                           // = ONIGENC_MBC_CASE_FOLD ( encode , /*
                           // DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */
                           // case_fold_flag , & s , ptr , skb ) ; DATA_ENSURE (
                           // 0 ) ; q = skb ; while ( first -- > 0 ) { if ( *
                           // mid != * q ) goto fail ; mid ++ ; q ++ ; } } }
                           // MOP_OUT ; continue ; break ; case OP_EXACTMB2N1 :
                           // MOP_IN ( OP_EXACTMB2N1 ) ; DATA_ENSURE ( 2 ) ; if
                           // ( * mid != * s ) goto fail ; mid ++ ; s ++ ; if (
                           // * mid != * s ) goto fail ; mid ++ ; s ++ ; MOP_OUT
                           // ; break ; case OP_EXACTMB2N2 : MOP_IN (
                           // OP_EXACTMB2N2 ) ; DATA_ENSURE ( 4 ) ; if ( * mid
                           // != * s ) goto fail ; mid ++ ; s ++ ; if ( * mid !=
                           // * s ) goto fail ; mid ++ ; s ++ ; protocol = s ;
                           // if ( * mid != * s ) goto fail ; mid ++ ; s ++ ; if
                           // ( * mid != * s ) goto fail ; mid ++ ; s ++ ;
                           // MOP_OUT ; continue ; break ; case OP_EXACTMB2N3 :
                           // MOP_IN ( OP_EXACTMB2N3 ) ; DATA_ENSURE ( 6 ) ; if
                           // ( * mid != * s ) goto fail ; mid ++ ; s ++ ; if (
                           // * mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; if ( *
                           // mid != * s ) goto fail ; mid ++ ; s ++ ; protocol
                           // = s ; if ( * mid != * s ) goto fail ; mid ++ ; s
                           // ++ ; if ( * mid != * s ) goto fail ; mid ++ ; s ++
                           // ; MOP_OUT ; continue ; break ; case OP_EXACTMB2N :
                           // MOP_IN ( OP_EXACTMB2N ) ; GET_LENGTH_INC ( tlen ,
                           // mid ) ; DATA_ENSURE ( tlen * 2 ) ; while ( tlen --
                           // > 0 ) { if ( * mid != * s ) goto fail ; mid ++ ; s
                           // ++ ; if ( * mid != * s ) goto fail ; mid ++ ; s ++
                           // ; } protocol = s - 2 ; MOP_OUT ; continue ; break
                           // ; case OP_EXACTMB3N : MOP_IN ( OP_EXACTMB3N ) ;
                           // GET_LENGTH_INC ( tlen , mid ) ; DATA_ENSURE ( tlen
                           // * 3 ) ; while ( tlen -- > 0 ) { if ( * mid != * s
                           // ) goto fail ; mid ++ ; s ++ ; if ( * mid != * s )
                           // goto fail ; mid ++ ; s ++ ; if ( * mid != * s )
                           // goto fail ; mid ++ ; s ++ ; } protocol = s - 3 ;
                           // MOP_OUT ; continue ; break ; case OP_EXACTMBN :
                           // MOP_IN ( OP_EXACTMBN ) ; GET_LENGTH_INC ( tlen ,
                           // mid ) ; /* mb-len */ GET_LENGTH_INC ( address ,
                           // mid ) ; /* string len */ address *= tlen ;
                           // DATA_ENSURE ( address ) ; while ( address -- > 0 )
                           // { if ( * mid != * s ) goto fail ; mid ++ ; s ++ ;
                           // } protocol = s - tlen ; MOP_OUT ; continue ; break
                           // ; case OP_CCLASS : MOP_IN ( OP_CCLASS ) ;
                           // DATA_ENSURE ( 1 ) ; if ( BITSET_AT ( ( ( BitSetRef
                           // ) mid ) , * s ) == 0 ) goto fail ; mid +=
                           // SIZE_BITSET ; s += enclen ( encode , s ) ; /*
                           // OP_CCLASS can match mb-code. \D, \S */ MOP_OUT ;
                           // break ; case OP_CCLASS_MB : MOP_IN ( OP_CCLASS_MB
                           // ) ; if ( ! ONIGENC_IS_MBC_HEAD ( encode , s ) )
                           // goto fail ; cclass_mb : GET_LENGTH_INC ( tlen ,
                           // mid ) ; { OnigCodePoint opaque ; UChar * ss ; int
                           // blue_primary ; DATA_ENSURE ( 1 ) ; blue_primary =
                           // enclen ( encode , s ) ; DATA_ENSURE ( blue_primary
                           // ) ; ss = s ; s += blue_primary ; opaque =
                           // ONIGENC_MBC_TO_CODE ( encode , ss , s ) ; #ifdef
                           // PLATFORM_UNALIGNED_WORD_ACCESS if ( !
                           // onig_is_in_code_range ( mid , opaque ) ) goto fail
                           // ; #else q = mid ; ALIGNMENT_RIGHT ( q ) ; if ( !
                           // onig_is_in_code_range ( q , opaque ) ) goto fail ;
                           // #endif } mid += tlen ; MOP_OUT ; break ; case
                           // OP_CCLASS_MIX : MOP_IN ( OP_CCLASS_MIX ) ;
                           // DATA_ENSURE ( 1 ) ; if ( ONIGENC_IS_MBC_HEAD (
                           // encode , s ) ) { mid += SIZE_BITSET ; goto
                           // cclass_mb ; } else { if ( BITSET_AT ( ( (
                           // BitSetRef ) mid ) , * s ) == 0 ) goto fail ; mid
                           // += SIZE_BITSET ; GET_LENGTH_INC ( tlen , mid ) ;
                           // mid += tlen ; s ++ ; } MOP_OUT ; break ; case
                           // OP_CCLASS_NOT : MOP_IN ( OP_CCLASS_NOT ) ;
                           // DATA_ENSURE ( 1 ) ; if ( BITSET_AT ( ( ( BitSetRef
                           // ) mid ) , * s ) != 0 ) goto fail ; mid +=
                           // SIZE_BITSET ; s += enclen ( encode , s ) ; MOP_OUT
                           // ; break ; case OP_CCLASS_MB_NOT : MOP_IN (
                           // OP_CCLASS_MB_NOT ) ; DATA_ENSURE ( 1 ) ; if ( !
                           // ONIGENC_IS_MBC_HEAD ( encode , s ) ) { s ++ ;
                           // GET_LENGTH_INC ( tlen , mid ) ; mid += tlen ; goto
                           // cc_mb_not_success ; } cclass_mb_not :
                           // GET_LENGTH_INC ( tlen , mid ) ; { OnigCodePoint
                           // opaque ; UChar * ss ; int blue_primary = enclen (
                           // encode , s ) ; if ( ! DATA_ENSURE_CHECK (
                           // blue_primary ) ) { DATA_ENSURE ( 1 ) ; s = ( UChar
                           // * ) ptr ; mid += tlen ; goto cc_mb_not_success ; }
                           // ss = s ; s += blue_primary ; opaque =
                           // ONIGENC_MBC_TO_CODE ( encode , ss , s ) ; #ifdef
                           // PLATFORM_UNALIGNED_WORD_ACCESS if (
                           // onig_is_in_code_range ( mid , opaque ) ) goto fail
                           // ; #else q = mid ; ALIGNMENT_RIGHT ( q ) ; if (
                           // onig_is_in_code_range ( q , opaque ) ) goto fail ;
                           // #endif } mid += tlen ; cc_mb_not_success : MOP_OUT
                           // ; break ; case OP_CCLASS_MIX_NOT : MOP_IN (
                           // OP_CCLASS_MIX_NOT ) ; DATA_ENSURE ( 1 ) ; if (
                           // ONIGENC_IS_MBC_HEAD ( encode , s ) ) { mid +=
                           // SIZE_BITSET ; goto cclass_mb_not ; } else { if (
                           // BITSET_AT ( ( ( BitSetRef ) mid ) , * s ) != 0 )
                           // goto fail ; mid += SIZE_BITSET ; GET_LENGTH_INC (
                           // tlen , mid ) ; mid += tlen ; s ++ ; } MOP_OUT ;
                           // break ; case OP_CCLASS_NODE : MOP_IN (
                           // OP_CCLASS_NODE ) ; { OnigCodePoint opaque ; void *
                           // buffer ; int blue_primary ; UChar * ss ;
                           // DATA_ENSURE ( 1 ) ; GET_POINTER_INC ( buffer , mid
                           // ) ; blue_primary = enclen ( encode , s ) ; ss = s
                           // ; s += blue_primary ; DATA_ENSURE ( 0 ) ; opaque =
                           // ONIGENC_MBC_TO_CODE ( encode , ss , s ) ; if (
                           // onig_is_code_in_cc_len ( blue_primary , opaque ,
                           // buffer ) == 0 ) goto fail ; } MOP_OUT ; break ;
                           // case OP_ANYCHAR : MOP_IN ( OP_ANYCHAR ) ;
                           // DATA_ENSURE ( 1 ) ; result = enclen ( encode , s )
                           // ; DATA_ENSURE ( result ) ; if (
                           // ONIGENC_IS_MBC_NEWLINE ( encode , s , ptr ) ) goto
                           // fail ; s += result ; MOP_OUT ; break ; case
                           // OP_ANYCHAR_ML : MOP_IN ( OP_ANYCHAR_ML ) ;
                           // DATA_ENSURE ( 1 ) ; result = enclen ( encode , s )
                           // ; DATA_ENSURE ( result ) ; s += result ; MOP_OUT ;
                           // break ; case OP_ANYCHAR_STAR : MOP_IN (
                           // OP_ANYCHAR_STAR ) ; while ( DATA_ENSURE_CHECK1 ) {
                           // STACK_PUSH_ALT ( mid , s , protocol ) ; result =
                           // enclen ( encode , s ) ; DATA_ENSURE ( result ) ;
                           // if ( ONIGENC_IS_MBC_NEWLINE ( encode , s , ptr ) )
                           // goto fail ; protocol = s ; s += result ; } MOP_OUT
                           // ; break ; case OP_ANYCHAR_ML_STAR : MOP_IN (
                           // OP_ANYCHAR_ML_STAR ) ; while ( DATA_ENSURE_CHECK1
                           // ) { STACK_PUSH_ALT ( mid , s , protocol ) ; result
                           // = enclen ( encode , s ) ; if ( result > 1 ) {
                           // DATA_ENSURE ( result ) ; protocol = s ; s +=
                           // result ; } else { protocol = s ; s ++ ; } }
                           // MOP_OUT ; break ; case OP_ANYCHAR_STAR_PEEK_NEXT :
                           // MOP_IN ( OP_ANYCHAR_STAR_PEEK_NEXT ) ; while (
                           // DATA_ENSURE_CHECK1 ) { if ( * mid == * s ) {
                           // STACK_PUSH_ALT ( mid + 1 , s , protocol ) ; }
                           // result = enclen ( encode , s ) ; DATA_ENSURE (
                           // result ) ; if ( ONIGENC_IS_MBC_NEWLINE ( encode ,
                           // s , ptr ) ) goto fail ; protocol = s ; s += result
                           // ; } mid ++ ; MOP_OUT ; break ; case
                           // OP_ANYCHAR_ML_STAR_PEEK_NEXT : MOP_IN (
                           // OP_ANYCHAR_ML_STAR_PEEK_NEXT ) ; while (
                           // DATA_ENSURE_CHECK1 ) { if ( * mid == * s ) {
                           // STACK_PUSH_ALT ( mid + 1 , s , protocol ) ; }
                           // result = enclen ( encode , s ) ; if ( result > 1 )
                           // { DATA_ENSURE ( result ) ; protocol = s ; s +=
                           // result ; } else { protocol = s ; s ++ ; } } mid ++
                           // ; MOP_OUT ; break ; #ifdef
                           // USE_COMBINATION_EXPLOSION_CHECK case
                           // OP_STATE_CHECK_ANYCHAR_STAR : MOP_IN (
                           // OP_STATE_CHECK_ANYCHAR_STAR ) ;
                           // GET_STATE_CHECK_NUM_INC ( line , mid ) ; while (
                           // DATA_ENSURE_CHECK1 ) { STATE_CHECK_VAL ( ci , line
                           // ) ; if ( ci ) goto fail ;
                           // STACK_PUSH_ALT_WITH_STATE_CHECK ( mid , s ,
                           // protocol , line ) ; result = enclen ( encode , s )
                           // ; DATA_ENSURE ( result ) ; if (
                           // ONIGENC_IS_MBC_NEWLINE ( encode , s , ptr ) ) goto
                           // fail ; protocol = s ; s += result ; } MOP_OUT ;
                           // break ; case OP_STATE_CHECK_ANYCHAR_ML_STAR :
                           // MOP_IN ( OP_STATE_CHECK_ANYCHAR_ML_STAR ) ;
                           // GET_STATE_CHECK_NUM_INC ( line , mid ) ; while (
                           // DATA_ENSURE_CHECK1 ) { STATE_CHECK_VAL ( ci , line
                           // ) ; if ( ci ) goto fail ;
                           // STACK_PUSH_ALT_WITH_STATE_CHECK ( mid , s ,
                           // protocol , line ) ; result = enclen ( encode , s )
                           // ; if ( result > 1 ) { DATA_ENSURE ( result ) ;
                           // protocol = s ; s += result ; } else { protocol = s
                           // ; s ++ ; } } MOP_OUT ; break ; #endif /*
                           // USE_COMBINATION_EXPLOSION_CHECK */ case OP_WORD :
                           // MOP_IN ( OP_WORD ) ; DATA_ENSURE ( 1 ) ; if ( !
                           // ONIGENC_IS_MBC_WORD ( encode , s , ptr ) ) goto
                           // fail ; s += enclen ( encode , s ) ; MOP_OUT ;
                           // break ; case OP_NOT_WORD : MOP_IN ( OP_NOT_WORD )
                           // ; DATA_ENSURE ( 1 ) ; if ( ONIGENC_IS_MBC_WORD (
                           // encode , s , ptr ) ) goto fail ; s += enclen (
                           // encode , s ) ; MOP_OUT ; break ; case
                           // OP_WORD_BOUND : MOP_IN ( OP_WORD_BOUND ) ; if (
                           // ON_STR_BEGIN ( s ) ) { DATA_ENSURE ( 1 ) ; if ( !
                           // ONIGENC_IS_MBC_WORD ( encode , s , ptr ) ) goto
                           // fail ; } else if ( ON_STR_END ( s ) ) { if ( !
                           // ONIGENC_IS_MBC_WORD ( encode , protocol , ptr ) )
                           // goto fail ; } else { if ( ONIGENC_IS_MBC_WORD (
                           // encode , s , ptr ) == ONIGENC_IS_MBC_WORD ( encode
                           // , protocol , ptr ) ) goto fail ; } MOP_OUT ;
                           // continue ; break ; case OP_NOT_WORD_BOUND : MOP_IN
                           // ( OP_NOT_WORD_BOUND ) ; if ( ON_STR_BEGIN ( s ) )
                           // { if ( DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD (
                           // encode , s , ptr ) ) goto fail ; } else if (
                           // ON_STR_END ( s ) ) { if ( ONIGENC_IS_MBC_WORD (
                           // encode , protocol , ptr ) ) goto fail ; } else {
                           // if ( ONIGENC_IS_MBC_WORD ( encode , s , ptr ) !=
                           // ONIGENC_IS_MBC_WORD ( encode , protocol , ptr ) )
                           // goto fail ; } MOP_OUT ; continue ; break ; #ifdef
                           // USE_WORD_BEGIN_END case OP_WORD_BEGIN : MOP_IN (
                           // OP_WORD_BEGIN ) ; if ( DATA_ENSURE_CHECK1 &&
                           // ONIGENC_IS_MBC_WORD ( encode , s , ptr ) ) { if (
                           // ON_STR_BEGIN ( s ) || ! ONIGENC_IS_MBC_WORD (
                           // encode , protocol , ptr ) ) { MOP_OUT ; continue ;
                           // } } goto fail ; break ; case OP_WORD_END : MOP_IN
                           // ( OP_WORD_END ) ; if ( ! ON_STR_BEGIN ( s ) &&
                           // ONIGENC_IS_MBC_WORD ( encode , protocol , ptr ) )
                           // { if ( ON_STR_END ( s ) || ! ONIGENC_IS_MBC_WORD (
                           // encode , s , ptr ) ) { MOP_OUT ; continue ; } }
                           // goto fail ; break ; #endif case OP_BEGIN_BUF :
                           // MOP_IN ( OP_BEGIN_BUF ) ; if ( ! ON_STR_BEGIN ( s
                           // ) ) goto fail ; MOP_OUT ; continue ; break ; case
                           // OP_END_BUF : MOP_IN ( OP_END_BUF ) ; if ( !
                           // ON_STR_END ( s ) ) goto fail ; MOP_OUT ; continue
                           // ; break ; case OP_BEGIN_LINE : MOP_IN (
                           // OP_BEGIN_LINE ) ; if ( ON_STR_BEGIN ( s ) ) { if (
                           // IS_NOTBOL ( dst -> options ) ) goto fail ; MOP_OUT
                           // ; continue ; } else if ( ONIGENC_IS_MBC_NEWLINE (
                           // encode , protocol , ptr ) && ! ON_STR_END ( s ) )
                           // { MOP_OUT ; continue ; } goto fail ; break ; case
                           // OP_END_LINE : MOP_IN ( OP_END_LINE ) ; if (
                           // ON_STR_END ( s ) ) { #ifndef
                           // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
                           // IS_EMPTY_STR || ! ONIGENC_IS_MBC_NEWLINE ( encode
                           // , protocol , ptr ) ) { #endif if ( IS_NOTEOL ( dst
                           // -> options ) ) goto fail ; MOP_OUT ; continue ;
                           // #ifndef
                           // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE }
                           // #endif } else if ( ONIGENC_IS_MBC_NEWLINE ( encode
                           // , s , ptr ) ) { MOP_OUT ; continue ; } #ifdef
                           // USE_CRNL_AS_LINE_TERMINATOR else if (
                           // ONIGENC_IS_MBC_CRNL ( encode , s , ptr ) ) {
                           // MOP_OUT ; continue ; } #endif goto fail ; break ;
                           // case OP_SEMI_END_BUF : MOP_IN ( OP_SEMI_END_BUF )
                           // ; if ( ON_STR_END ( s ) ) { #ifndef
                           // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
                           // IS_EMPTY_STR || ! ONIGENC_IS_MBC_NEWLINE ( encode
                           // , protocol , ptr ) ) { #endif if ( IS_NOTEOL ( dst
                           // -> options ) ) goto fail ; MOP_OUT ; continue ;
                           // #ifndef
                           // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE }
                           // #endif } else if ( ONIGENC_IS_MBC_NEWLINE ( encode
                           // , s , ptr ) && ON_STR_END ( s + enclen ( encode ,
                           // s ) ) ) { MOP_OUT ; continue ; } #ifdef
                           // USE_CRNL_AS_LINE_TERMINATOR else if (
                           // ONIGENC_IS_MBC_CRNL ( encode , s , ptr ) ) { UChar
                           // * ss = s + enclen ( encode , s ) ; ss += enclen (
                           // encode , ss ) ; if ( ON_STR_END ( ss ) ) { MOP_OUT
                           // ; continue ; } } #endif goto fail ; break ; case
                           // OP_BEGIN_POSITION : MOP_IN ( OP_BEGIN_POSITION ) ;
                           // if ( s != dst -> start ) goto fail ; MOP_OUT ;
                           // continue ; break ; case OP_MEMORY_START_PUSH :
                           // MOP_IN ( OP_MEMORY_START_PUSH ) ; GET_MEMNUM_INC (
                           // line , mid ) ; STACK_PUSH_MEM_START ( line , s ) ;
                           // MOP_OUT ; continue ; break ; case OP_MEMORY_START
                           // : MOP_IN ( OP_MEMORY_START ) ; GET_MEMNUM_INC (
                           // line , mid ) ; link_section_name [ line ] = (
                           // OnigStackIndex ) ( ( void * ) s ) ; MOP_OUT ;
                           // continue ; break ; case OP_MEMORY_END_PUSH :
                           // MOP_IN ( OP_MEMORY_END_PUSH ) ; GET_MEMNUM_INC (
                           // line , mid ) ; STACK_PUSH_MEM_END ( line , s ) ;
                           // MOP_OUT ; continue ; break ; case OP_MEMORY_END :
                           // MOP_IN ( OP_MEMORY_END ) ; GET_MEMNUM_INC ( line ,
                           // mid ) ; mem_end_stk [ line ] = ( OnigStackIndex )
                           // ( ( void * ) s ) ; MOP_OUT ; continue ; break ;
                           // #ifdef USE_SUBEXP_CALL case OP_MEMORY_END_PUSH_REC
                           // : MOP_IN ( OP_MEMORY_END_PUSH_REC ) ;
                           // GET_MEMNUM_INC ( line , mid ) ;
                           // STACK_GET_MEM_START ( line , stkp ) ; /* should be
                           // before push mem-end. */ STACK_PUSH_MEM_END ( line
                           // , s ) ; link_section_name [ line ] =
                           // GET_STACK_INDEX ( stkp ) ; MOP_OUT ; continue ;
                           // break ; case OP_MEMORY_END_REC : MOP_IN (
                           // OP_MEMORY_END_REC ) ; GET_MEMNUM_INC ( line , mid
                           // ) ; mem_end_stk [ line ] = ( OnigStackIndex ) ( (
                           // void * ) s ) ; STACK_GET_MEM_START ( line , stkp )
                           // ; if ( BIT_STATUS_AT ( reg -> bt_mem_start , line
                           // ) ) link_section_name [ line ] = GET_STACK_INDEX (
                           // stkp ) ; else link_section_name [ line ] = (
                           // OnigStackIndex ) ( ( void * ) stkp -> u . line .
                           // pstr ) ; STACK_PUSH_MEM_END_MARK ( line ) ;
                           // MOP_OUT ; continue ; break ; #endif case
                           // OP_BACKREF1 : MOP_IN ( OP_BACKREF1 ) ; line = 1 ;
                           // goto backref ; break ; case OP_BACKREF2 : MOP_IN (
                           // OP_BACKREF2 ) ; line = 2 ; goto backref ; break ;
                           // case OP_BACKREFN : MOP_IN ( OP_BACKREFN ) ;
                           // GET_MEMNUM_INC ( line , mid ) ; backref : { int
                           // first ; UChar * pixel_value , * b ; /* if you want
                           // to remove following line,
  you should check in parse and compile time.* / if (line > num_mem) goto fail;
  if (mem_end_stk[line] == INVALID_STACK_INDEX)
    goto fail;
  if (link_section_name[line] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(reg->bt_mem_start, line))
    pixel_value = STACK_AT(link_section_name[line])->u.line.pstr;
  else
    pixel_value = (UChar *)((void *)link_section_name[line]);
  b = (BIT_STATUS_AT(reg->bt_mem_end, line)
           ? STACK_AT(mem_end_stk[line])->u.line.pstr
           : (UChar *)((void *)mem_end_stk[line]));
  result = b - pixel_value;
  DATA_ENSURE(result);
  protocol = s;
  STRING_CMP(pixel_value, s, result);
  while (protocol + (first = enclen(encode, protocol)) < s)
    protocol += first;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREFN_IC:
MOP_IN(OP_BACKREFN_IC);
GET_MEMNUM_INC(line, mid);
{
  int first;
  UChar *pixel_value, *b; /* if you want to remove following line,
you should check in parse and compile time. */
  if (line > num_mem)
    goto fail;
  if (mem_end_stk[line] == INVALID_STACK_INDEX)
    goto fail;
  if (link_section_name[line] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(reg->bt_mem_start, line))
    pixel_value = STACK_AT(link_section_name[line])->u.line.pstr;
  else
    pixel_value = (UChar *)((void *)link_section_name[line]);
  b = (BIT_STATUS_AT(reg->bt_mem_end, line)
           ? STACK_AT(mem_end_stk[line])->u.line.pstr
           : (UChar *)((void *)mem_end_stk[line]));
  result = b - pixel_value;
  DATA_ENSURE(result);
  protocol = s;
  STRING_CMP_IC(case_fold_flag, pixel_value, &s, result);
  while (protocol + (first = enclen(encode, protocol)) < s)
    protocol += first;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI:
MOP_IN(OP_BACKREF_MULTI);
{
  int first, anal;
  UChar *pixel_value, *b, *swork;
  GET_LENGTH_INC(tlen, mid);
  for (user_data = 0; user_data < tlen; user_data++) {
    GET_MEMNUM_INC(line, mid);
    if (mem_end_stk[line] == INVALID_STACK_INDEX)
      continue;
    if (link_section_name[line] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(reg->bt_mem_start, line))
      pixel_value = STACK_AT(link_section_name[line])->u.line.pstr;
    else
      pixel_value = (UChar *)((void *)link_section_name[line]);
    b = (BIT_STATUS_AT(reg->bt_mem_end, line)
             ? STACK_AT(mem_end_stk[line])->u.line.pstr
             : (UChar *)((void *)mem_end_stk[line]));
    result = b - pixel_value;
    DATA_ENSURE(result);
    protocol = s;
    swork = s;
    STRING_CMP_VALUE(pixel_value, swork, result, anal);
    if (anal)
      continue;
    s = swork;
    while (protocol + (first = enclen(encode, protocol)) < s)
      protocol += first;
    mid += (SIZE_MEMNUM * (tlen - user_data - 1));
    break; /* success */
  }
  if (user_data == tlen)
    goto fail;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI_IC:
MOP_IN(OP_BACKREF_MULTI_IC);
{
  int first, anal;
  UChar *pixel_value, *b, *swork;
  GET_LENGTH_INC(tlen, mid);
  for (user_data = 0; user_data < tlen; user_data++) {
    GET_MEMNUM_INC(line, mid);
    if (mem_end_stk[line] == INVALID_STACK_INDEX)
      continue;
    if (link_section_name[line] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(reg->bt_mem_start, line))
      pixel_value = STACK_AT(link_section_name[line])->u.line.pstr;
    else
      pixel_value = (UChar *)((void *)link_section_name[line]);
    b = (BIT_STATUS_AT(reg->bt_mem_end, line)
             ? STACK_AT(mem_end_stk[line])->u.line.pstr
             : (UChar *)((void *)mem_end_stk[line]));
    result = b - pixel_value;
    DATA_ENSURE(result);
    protocol = s;
    swork = s;
    STRING_CMP_VALUE_IC(case_fold_flag, pixel_value, &swork, result, anal);
    if (anal)
      continue;
    s = swork;
    while (protocol + (first = enclen(encode, protocol)) < s)
      protocol += first;
    mid += (SIZE_MEMNUM * (tlen - user_data - 1));
    break; /* success */
  }
  if (user_data == tlen)
    goto fail;
  MOP_OUT;
  continue;
}
break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
  int first;
  OnigOptionType ic;
  LengthType green;
  GET_OPTION_INC(ic, mid);
  GET_LENGTH_INC(green, mid);
  GET_LENGTH_INC(tlen, mid);
  protocol = s;
  if (backref_match_at_nested_level(reg, nbytes, u, ic, case_fold_flag,
                                    (int)green, (int)tlen, mid, &s, ptr)) {
    while (protocol + (first = enclen(encode, protocol)) < s)
      protocol += first;
    mid += (SIZE_MEMNUM * tlen);
  } else
    goto fail;
  MOP_OUT;
  continue;
} break;
#endif #if 0 /* no need: IS_DYNAMIC_OPTION() == 0 */ case OP_SET_OPTION_PUSH:
MOP_IN(OP_SET_OPTION_PUSH);
GET_OPTION_INC(option, mid);
STACK_PUSH_ALT(mid, s, protocol);
mid += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
MOP_OUT;
continue;
break;
case OP_SET_OPTION:
MOP_IN(OP_SET_OPTION);
GET_OPTION_INC(option, mid);
MOP_OUT;
continue;
break;
#endif case OP_NULL_CHECK_START:
MOP_IN(OP_NULL_CHECK_START);
GET_MEMNUM_INC(line, mid); /* mem: null check id */
STACK_PUSH_NULL_CHECK_START(line, s);
MOP_OUT;
continue;
break;
case OP_NULL_CHECK_END:
MOP_IN(OP_NULL_CHECK_END);
{
  int buf_size;
  GET_MEMNUM_INC(line, mid); /* mem: null check id */
  STACK_NULL_CHECK(buf_size, line, s);
  if (buf_size) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END: skip  id:%d, s:%d\n", (int)line, (int)s);
#endif null_check_found : /* empty loop founded, skip next instruction */
        switch (*mid++) {
    case OP_JUMP:
    case OP_PUSH:
      mid += SIZE_RELADDR;
      break;
    case OP_REPEAT_INC:
    case OP_REPEAT_INC_NG:
    case OP_REPEAT_INC_SG:
    case OP_REPEAT_INC_NG_SG:
      mid += SIZE_MEMNUM;
      break;
    default:
      goto unexpected_bytecode_error;
      break;
    }
  }
}
MOP_OUT;
continue;
break;
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT case OP_NULL_CHECK_END_MEMST:
MOP_IN(OP_NULL_CHECK_END_MEMST);
{
  int buf_size;
  GET_MEMNUM_INC(line, mid); /* mem: null check id */
  STACK_NULL_CHECK_MEMST(buf_size, line, s, reg);
  if (buf_size) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n", (int)line, (int)s);
#endif if (buf_size == -1) goto fail;
    goto null_check_found;
  }
}
MOP_OUT;
continue;
break;
#endif #ifdef USE_SUBEXP_CALL case OP_NULL_CHECK_END_MEMST_PUSH:
MOP_IN(OP_NULL_CHECK_END_MEMST_PUSH);
{
  int buf_size;
  GET_MEMNUM_INC(line, mid); /* mem: null check id */
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
      STACK_NULL_CHECK_MEMST_REC(buf_size, line, s, reg);
#else STACK_NULL_CHECK_REC(buf_size, line, s);
#endif if (buf_size) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n", (int)line,
        (int)s);
#endif if (buf_size == -1) goto fail;
    goto null_check_found;
  }
  else {
    STACK_PUSH_NULL_CHECK_END(line);
  }
}
MOP_OUT;
continue;
break;
#endif case OP_JUMP:
MOP_IN(OP_JUMP);
GET_RELADDR_INC(net, mid);
mid += net;
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_PUSH:
MOP_IN(OP_PUSH);
GET_RELADDR_INC(net, mid);
STACK_PUSH_ALT(mid + net, s, protocol);
MOP_OUT;
continue;
break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
MOP_IN(OP_STATE_CHECK_PUSH);
GET_STATE_CHECK_NUM_INC(line, mid);
STATE_CHECK_VAL(ci, line);
if (ci)
  goto fail;
GET_RELADDR_INC(net, mid);
STACK_PUSH_ALT_WITH_STATE_CHECK(mid + net, s, protocol, line);
MOP_OUT;
continue;
break;
case OP_STATE_CHECK_PUSH_OR_JUMP:
MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
GET_STATE_CHECK_NUM_INC(line, mid);
GET_RELADDR_INC(net, mid);
STATE_CHECK_VAL(ci, line);
if (ci) {
  mid += net;
} else {
  STACK_PUSH_ALT_WITH_STATE_CHECK(mid + net, s, protocol, line);
}
MOP_OUT;
continue;
break;
case OP_STATE_CHECK:
MOP_IN(OP_STATE_CHECK);
GET_STATE_CHECK_NUM_INC(line, mid);
STATE_CHECK_VAL(ci, line);
if (ci)
  goto fail;
STACK_PUSH_STATE_CHECK(s, line);
MOP_OUT;
continue;
break;
#endif /* USE_COMBINATION_EXPLOSION_CHECK */ case OP_POP:
MOP_IN(OP_POP);
STACK_POP_ONE;
MOP_OUT;
continue;
break;
case OP_PUSH_OR_JUMP_EXACT1:
MOP_IN(OP_PUSH_OR_JUMP_EXACT1);
GET_RELADDR_INC(net, mid);
if (*mid == *s && DATA_ENSURE_CHECK1) {
  mid++;
  STACK_PUSH_ALT(mid + net, s, protocol);
  MOP_OUT;
  continue;
}
mid += (net + 1);
MOP_OUT;
continue;
break;
case OP_PUSH_IF_PEEK_NEXT:
MOP_IN(OP_PUSH_IF_PEEK_NEXT);
GET_RELADDR_INC(net, mid);
if (*mid == *s) {
  mid++;
  STACK_PUSH_ALT(mid + net, s, protocol);
  MOP_OUT;
  continue;
}
mid++;
MOP_OUT;
continue;
break;
case OP_REPEAT:
MOP_IN(OP_REPEAT);
{
  GET_MEMNUM_INC(line, mid); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(net, mid);
  STACK_ENSURE(1);
  repeat_stk[line] = GET_STACK_INDEX(nbytes);
  STACK_PUSH_REPEAT(line, mid);
  if (reg->repeat_range[line].type == 0) {
    STACK_PUSH_ALT(mid + net, s, protocol);
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_NG:
MOP_IN(OP_REPEAT_NG);
{
  GET_MEMNUM_INC(line, mid); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(net, mid);
  STACK_ENSURE(1);
  repeat_stk[line] = GET_STACK_INDEX(nbytes);
  STACK_PUSH_REPEAT(line, mid);
  if (reg->repeat_range[line].type == 0) {
    STACK_PUSH_ALT(mid, s, protocol);
    mid += net;
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_INC:
MOP_IN(OP_REPEAT_INC);
GET_MEMNUM_INC(line, mid); /* mem: OP_REPEAT ID */
si = repeat_stk[line];
stkp = STACK_AT(si);
repeat_inc : stkp->u.repeat.err++;
if (stkp->u.repeat.err >=
    reg->repeat_range[line].run) { /* end of repeat. Nothing to do. */
} else if (stkp->u.repeat.err >= reg->repeat_range[line].type) {
  STACK_PUSH_ALT(mid, s, protocol);
  mid = STACK_AT(si)->u.repeat.csum; /* Don't use stkp after PUSH. */
} else {
  mid = stkp->u.repeat.csum;
}
STACK_PUSH_REPEAT_INC(si);
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_SG:
MOP_IN(OP_REPEAT_INC_SG);
GET_MEMNUM_INC(line, mid); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(line, stkp);
si = GET_STACK_INDEX(stkp);
goto repeat_inc;
break;
case OP_REPEAT_INC_NG:
MOP_IN(OP_REPEAT_INC_NG);
GET_MEMNUM_INC(line, mid); /* mem: OP_REPEAT ID */
si = repeat_stk[line];
stkp = STACK_AT(si);
repeat_inc_ng : stkp->u.repeat.err++;
if (stkp->u.repeat.err < reg->repeat_range[line].run) {
  if (stkp->u.repeat.err >= reg->repeat_range[line].type) {
    UChar *csum = stkp->u.repeat.csum;
    STACK_PUSH_REPEAT_INC(si);
    STACK_PUSH_ALT(csum, s, protocol);
  } else {
    mid = stkp->u.repeat.csum;
    STACK_PUSH_REPEAT_INC(si);
  }
} else if (stkp->u.repeat.err == reg->repeat_range[line].run) {
  STACK_PUSH_REPEAT_INC(si);
}
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_NG_SG:
MOP_IN(OP_REPEAT_INC_NG_SG);
GET_MEMNUM_INC(line, mid); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(line, stkp);
si = GET_STACK_INDEX(stkp);
goto repeat_inc_ng;
break;
case OP_PUSH_POS:
MOP_IN(OP_PUSH_POS);
STACK_PUSH_POS(s, protocol);
MOP_OUT;
continue;
break;
case OP_POP_POS:
MOP_IN(OP_POP_POS);
{
  STACK_POS_END(stkp);
  s = stkp->u.state.pstr;
  protocol = stkp->u.state.pstr_prev;
}
MOP_OUT;
continue;
break;
case OP_PUSH_POS_NOT:
MOP_IN(OP_PUSH_POS_NOT);
GET_RELADDR_INC(net, mid);
STACK_PUSH_POS_NOT(mid + net, s, protocol);
MOP_OUT;
continue;
break;
case OP_FAIL_POS:
MOP_IN(OP_FAIL_POS);
STACK_POP_TIL_POS_NOT;
goto fail;
break;
case OP_PUSH_STOP_BT:
MOP_IN(OP_PUSH_STOP_BT);
STACK_PUSH_STOP_BT;
MOP_OUT;
continue;
break;
case OP_POP_STOP_BT:
MOP_IN(OP_POP_STOP_BT);
STACK_STOP_BT_END;
MOP_OUT;
continue;
break;
case OP_LOOK_BEHIND:
MOP_IN(OP_LOOK_BEHIND);
GET_LENGTH_INC(tlen, mid);
s = (UChar *)ONIGENC_STEP_BACK(encode, str, s, (int)tlen);
if (IS_NULL(s))
  goto fail;
protocol = (UChar *)onigenc_get_prev_char_head(encode, str, s);
MOP_OUT;
continue;
break;
case OP_PUSH_LOOK_BEHIND_NOT:
MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
GET_RELADDR_INC(net, mid);
GET_LENGTH_INC(tlen, mid);
q = (UChar *)ONIGENC_STEP_BACK(encode, str, s, (int)tlen);
if (IS_NULL(q)) { /* too short case -> success. ex. /(?<!XXX)a/.match("a")
If you want to change to fail, replace following line. */
  mid += net;     /* goto fail; */
} else {
  STACK_PUSH_LOOK_BEHIND_NOT(mid + net, s, protocol);
  s = q;
  protocol = (UChar *)onigenc_get_prev_char_head(encode, str, s);
}
MOP_OUT;
continue;
break;
case OP_FAIL_LOOK_BEHIND_NOT:
MOP_IN(OP_FAIL_LOOK_BEHIND_NOT);
STACK_POP_TIL_LOOK_BEHIND_NOT;
goto fail;
break;
#ifdef USE_SUBEXP_CALL case OP_CALL:
MOP_IN(OP_CALL);
GET_ABSADDR_INC(net, mid);
STACK_PUSH_CALL_FRAME(mid);
mid = reg->mid + net;
MOP_OUT;
continue;
break;
case OP_RETURN:
MOP_IN(OP_RETURN);
STACK_RETURN(mid);
STACK_PUSH_RETURN;
MOP_OUT;
continue;
break;
#endif case OP_FINISH:
goto finish;
break;
fail : MOP_OUT; /* fall */
case OP_FAIL:
MOP_IN(OP_FAIL);
STACK_POP;
mid = nbytes->u.state.csum;
s = nbytes->u.state.pstr;
protocol = nbytes->u.state.pstr_prev;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (nbytes->u.state.state_check != 0) {
  nbytes->type = STK_STATE_CHECK_MARK;
  nbytes++;
}
#endif MOP_OUT;
continue;
break;
default:
goto bytecode_error;
} /* end of switch */
protocol = sbegin;
} /* end of while(1) */
finish : STACK_SAVE;
return endian;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error : STACK_SAVE;
return ONIGERR_UNEXPECTED_BYTECODE;
}