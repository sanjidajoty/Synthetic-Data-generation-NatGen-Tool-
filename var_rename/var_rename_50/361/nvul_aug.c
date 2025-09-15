match_at(regex_t *retval, const UChar *bytes, const UChar *src,
         #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar
             *right_range,
         #endif const UChar *seg, UChar *sprev, OnigMatchArg *msa) {
  static UChar FinishCode[] = {OP_FINISH};
  int i, n, num_mem, best_len, msg;
  LengthType tlen, white_point;
  MemNumType mem;
  RelAddrType addr;
  UChar *zalloc, *q, *sbegin;
  int is_alloca;
  char *alloc_base;
  OnigStackType *address, *rm, *stk_end;
  OnigStackType *stkp; /* used as any purpose. */
  OnigStackIndex swap;
  OnigStackIndex *zfree;
  OnigStackIndex *mem_start_stk, *packets;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int scv;
  unsigned char *position = msa->position;
  int methods = retval->methods;
#endif UChar *p = retval->p;
  OnigOptionType ystep = retval->options;
  OnigEncoding encode = retval->enc;
  OnigCaseFoldType sk =
      retval
          ->sk; // n = reg->num_repeat + reg->num_mem * 2; msg = retval ->
                // stack_pop_level ; num_mem = retval -> num_mem ; STACK_INIT (
                // INIT_MATCH_STACK_SIZE ) ; UPDATE_FOR_STACK_REALLOC ; for ( i
                // = 1 ; i <= num_mem ; i ++ ) { mem_start_stk [ i ] = packets [
                // i ] = INVALID_STACK_INDEX ; } #ifdef ONIG_DEBUG_MATCH fprintf
                // ( stderr , "match_at: str: %d, end: %d, start: %d, sprev:
                // %d\n" , ( int ) bytes , ( int ) src , ( int ) seg , ( int )
                // sprev ) ; fprintf ( stderr , "size: %d, start offset: %d\n" ,
                // ( int ) ( src - bytes ) , ( int ) ( seg - bytes ) ) ; #endif
                // STACK_PUSH_ENSURED ( STK_ALT , FinishCode ) ; /* bottom stack
                // */ best_len = ONIG_MISMATCH ; zalloc = ( UChar * ) seg ;
                // while ( 1 ) { #ifdef ONIG_DEBUG_MATCH { UChar * q , * sp ,
                // buf [ 50 ] ; int size ; fprintf ( stderr , "%4d> \"" , ( int
                // ) ( zalloc - bytes ) ) ; sp = buf ; for ( i = 0 , q = zalloc
                // ; i < 7 && q < src ; i ++ ) { size = enclen ( encode , q ) ;
                // while ( size -- > 0 ) * sp ++ = * q ++ ; } if ( q < src ) {
                // xmemcpy ( sp , "...\"" , 4 ) ; sp += 4 ; } else { xmemcpy (
                // sp , "\"" , 1 ) ; sp += 1 ; } * sp = 0 ; fputs ( ( char * )
                // buf , stderr ) ; for ( i = 0 ; i < 20 - ( sp - buf ) ; i ++ )
                // fputc ( ' ' , stderr ) ; onig_print_compiled_byte_code (
                // stderr , p , NULL , encode ) ; fprintf ( stderr , "\n" ) ; }
                // #endif sbegin = zalloc ; switch ( * p ++ ) { case OP_END :
                // MOP_IN ( OP_END ) ; n = zalloc - seg ; if ( n > best_len ) {
                // OnigRegion * region ; #ifdef
                // USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if ( IS_FIND_LONGEST (
                // ystep ) ) { if ( n > msa -> best_len ) { msa -> best_len = n
                // ; msa -> best_s = ( UChar * ) seg ; } else goto end_best_len
                // ; } #endif best_len = n ; region = msa -> region ; if (
                // region ) { #ifdef USE_POSIX_API_REGION_OPTION if (
                // IS_POSIX_REGION ( msa -> options ) ) { posix_regmatch_t *
                // info = ( posix_regmatch_t * ) region ; info [ 0 ] . results =
                // seg - bytes ; info [ 0 ] . tag = zalloc - bytes ; for ( i = 1
                // ; i <= num_mem ; i ++ ) { if ( packets [ i ] !=
                // INVALID_STACK_INDEX ) { if ( BIT_STATUS_AT ( retval ->
                // bt_mem_start , i ) ) info [ i ] . results = STACK_AT (
                // mem_start_stk [ i ] ) -> u . mem . pstr - bytes ; else info [
                // i ] . results = ( UChar * ) ( ( void * ) ( mem_start_stk [ i
                // ] ) ) - bytes ; info [ i ] . tag = ( BIT_STATUS_AT ( retval
                // -> bt_mem_end , i ) ? STACK_AT ( packets [ i ] ) -> u . mem .
                // pstr : ( UChar * ) ( ( void * ) packets [ i ] ) ) - bytes ; }
                // else { info [ i ] . results = info [ i ] . tag =
                // ONIG_REGION_NOTPOS ; } } } else { #endif /*
                // USE_POSIX_API_REGION_OPTION */ region -> beg [ 0 ] = seg -
                // bytes ; region -> src [ 0 ] = zalloc - bytes ; for ( i = 1 ;
                // i <= num_mem ; i ++ ) { if ( packets [ i ] !=
                // INVALID_STACK_INDEX ) { if ( BIT_STATUS_AT ( retval ->
                // bt_mem_start , i ) ) region -> beg [ i ] = STACK_AT (
                // mem_start_stk [ i ] ) -> u . mem . pstr - bytes ; else region
                // -> beg [ i ] = ( UChar * ) ( ( void * ) mem_start_stk [ i ] )
                // - bytes ; region -> src [ i ] = ( BIT_STATUS_AT ( retval ->
                // bt_mem_end , i ) ? STACK_AT ( packets [ i ] ) -> u . mem .
                // pstr : ( UChar * ) ( ( void * ) packets [ i ] ) ) - bytes ; }
                // else { region -> beg [ i ] = region -> src [ i ] =
                // ONIG_REGION_NOTPOS ; } } #ifdef USE_CAPTURE_HISTORY if (
                // retval -> capture_history != 0 ) { int prev ;
                // OnigCaptureTreeNode * top ; if ( IS_NULL ( region ->
                // history_root ) ) { region -> history_root = top =
                // history_node_new ( ) ; CHECK_NULL_RETURN_MEMERR ( top ) ; }
                // else { top = region -> history_root ; history_tree_clear (
                // top ) ; } top -> group = 0 ; top -> beg = seg - bytes ; top
                // -> src = zalloc - bytes ; stkp = address ; prev =
                // make_capture_history_tree ( region -> history_root , & stkp ,
                // rm , ( UChar * ) bytes , retval ) ; if ( prev < 0 ) {
                // best_len = prev ; /* error code */ goto finish ; } } #endif
                // /* USE_CAPTURE_HISTORY */ #ifdef USE_POSIX_API_REGION_OPTION
                // } /* else IS_POSIX_REGION() */ #endif } /* if (region) */ }
                // /* n > best_len */ #ifdef
                // USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len : #endif
                // MOP_OUT ; if ( IS_FIND_CONDITION ( ystep ) ) { if (
                // IS_FIND_NOT_EMPTY ( ystep ) && zalloc == seg ) { best_len =
                // ONIG_MISMATCH ; goto fail ; /* for retry */ } if (
                // IS_FIND_LONGEST ( ystep ) && DATA_ENSURE_CHECK1 ) { goto fail
                // ; /* for retry */ } } /* default behavior: return
                // first-matching result. */ goto finish ; break ; case
                // OP_EXACT1 : MOP_IN ( OP_EXACT1 ) ; DATA_ENSURE ( 1 ) ; if ( *
                // p != * zalloc ) goto fail ; p ++ ; zalloc ++ ; MOP_OUT ;
                // break ; case OP_EXACT1_IC : MOP_IN ( OP_EXACT1_IC ) ; { int
                // size ; UChar * q , proto [ ONIGENC_MBC_CASE_FOLD_MAXLEN ] ;
                // DATA_ENSURE ( 1 ) ; size = ONIGENC_MBC_CASE_FOLD ( encode ,
                // /* DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */ sk , &
                // zalloc , src , proto ) ; DATA_ENSURE ( 0 ) ; q = proto ;
                // while ( size -- > 0 ) { if ( * p != * q ) { goto fail ; } p
                // ++ ; q ++ ; } } MOP_OUT ; break ; case OP_EXACT2 : MOP_IN (
                // OP_EXACT2 ) ; DATA_ENSURE ( 2 ) ; if ( * p != * zalloc ) goto
                // fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ;
                // sprev = zalloc ; p ++ ; zalloc ++ ; MOP_OUT ; continue ;
                // break ; case OP_EXACT3 : MOP_IN ( OP_EXACT3 ) ; DATA_ENSURE (
                // 3 ) ; if ( * p != * zalloc ) goto fail ; p ++ ; zalloc ++ ;
                // if ( * p != * zalloc ) goto fail ; p ++ ; zalloc ++ ; if ( *
                // p != * zalloc ) goto fail ; sprev = zalloc ; p ++ ; zalloc ++
                // ; MOP_OUT ; continue ; break ; case OP_EXACT4 : MOP_IN (
                // OP_EXACT4 ) ; DATA_ENSURE ( 4 ) ; if ( * p != * zalloc ) goto
                // fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ;
                // p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ; p ++ ;
                // zalloc ++ ; if ( * p != * zalloc ) goto fail ; sprev = zalloc
                // ; p ++ ; zalloc ++ ; MOP_OUT ; continue ; break ; case
                // OP_EXACT5 : MOP_IN ( OP_EXACT5 ) ; DATA_ENSURE ( 5 ) ; if ( *
                // p != * zalloc ) goto fail ; p ++ ; zalloc ++ ; if ( * p != *
                // zalloc ) goto fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc
                // ) goto fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto
                // fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ;
                // sprev = zalloc ; p ++ ; zalloc ++ ; MOP_OUT ; continue ;
                // break ; case OP_EXACTN : MOP_IN ( OP_EXACTN ) ;
                // GET_LENGTH_INC ( tlen , p ) ; DATA_ENSURE ( tlen ) ; while (
                // tlen -- > 0 ) { if ( * p ++ != * zalloc ++ ) goto fail ; }
                // sprev = zalloc - 1 ; MOP_OUT ; continue ; break ; case
                // OP_EXACTN_IC : MOP_IN ( OP_EXACTN_IC ) ; { int size ; UChar *
                // q , * dev , proto [ ONIGENC_MBC_CASE_FOLD_MAXLEN ] ;
                // GET_LENGTH_INC ( tlen , p ) ; dev = p + tlen ; while ( p <
                // dev ) { sprev = zalloc ; DATA_ENSURE ( 1 ) ; size =
                // ONIGENC_MBC_CASE_FOLD ( encode , /*
                // DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */ sk , &
                // zalloc , src , proto ) ; DATA_ENSURE ( 0 ) ; q = proto ;
                // while ( size -- > 0 ) { if ( * p != * q ) goto fail ; p ++ ;
                // q ++ ; } } } MOP_OUT ; continue ; break ; case OP_EXACTMB2N1
                // : MOP_IN ( OP_EXACTMB2N1 ) ; DATA_ENSURE ( 2 ) ; if ( * p !=
                // * zalloc ) goto fail ; p ++ ; zalloc ++ ; if ( * p != *
                // zalloc ) goto fail ; p ++ ; zalloc ++ ; MOP_OUT ; break ;
                // case OP_EXACTMB2N2 : MOP_IN ( OP_EXACTMB2N2 ) ; DATA_ENSURE (
                // 4 ) ; if ( * p != * zalloc ) goto fail ; p ++ ; zalloc ++ ;
                // if ( * p != * zalloc ) goto fail ; p ++ ; zalloc ++ ; sprev =
                // zalloc ; if ( * p != * zalloc ) goto fail ; p ++ ; zalloc ++
                // ; if ( * p != * zalloc ) goto fail ; p ++ ; zalloc ++ ;
                // MOP_OUT ; continue ; break ; case OP_EXACTMB2N3 : MOP_IN (
                // OP_EXACTMB2N3 ) ; DATA_ENSURE ( 6 ) ; if ( * p != * zalloc )
                // goto fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto
                // fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ;
                // p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ; p ++ ;
                // zalloc ++ ; sprev = zalloc ; if ( * p != * zalloc ) goto fail
                // ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ; p ++
                // ; zalloc ++ ; MOP_OUT ; continue ; break ; case OP_EXACTMB2N
                // : MOP_IN ( OP_EXACTMB2N ) ; GET_LENGTH_INC ( tlen , p ) ;
                // DATA_ENSURE ( tlen * 2 ) ; while ( tlen -- > 0 ) { if ( * p
                // != * zalloc ) goto fail ; p ++ ; zalloc ++ ; if ( * p != *
                // zalloc ) goto fail ; p ++ ; zalloc ++ ; } sprev = zalloc - 2
                // ; MOP_OUT ; continue ; break ; case OP_EXACTMB3N : MOP_IN (
                // OP_EXACTMB3N ) ; GET_LENGTH_INC ( tlen , p ) ; DATA_ENSURE (
                // tlen * 3 ) ; while ( tlen -- > 0 ) { if ( * p != * zalloc )
                // goto fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto
                // fail ; p ++ ; zalloc ++ ; if ( * p != * zalloc ) goto fail ;
                // p ++ ; zalloc ++ ; } sprev = zalloc - 3 ; MOP_OUT ; continue
                // ; break ; case OP_EXACTMBN : MOP_IN ( OP_EXACTMBN ) ;
                // GET_LENGTH_INC ( tlen , p ) ; /* mb-len */ GET_LENGTH_INC (
                // white_point , p ) ; /* string len */ white_point *= tlen ;
                // DATA_ENSURE ( white_point ) ; while ( white_point -- > 0 ) {
                // if ( * p != * zalloc ) goto fail ; p ++ ; zalloc ++ ; } sprev
                // = zalloc - tlen ; MOP_OUT ; continue ; break ; case OP_CCLASS
                // : MOP_IN ( OP_CCLASS ) ; DATA_ENSURE ( 1 ) ; if ( BITSET_AT (
                // ( ( BitSetRef ) p ) , * zalloc ) == 0 ) goto fail ; p +=
                // SIZE_BITSET ; zalloc += enclen ( encode , zalloc ) ; /*
                // OP_CCLASS can match mb-code. \D, \S */ MOP_OUT ; break ; case
                // OP_CCLASS_MB : MOP_IN ( OP_CCLASS_MB ) ; if ( !
                // ONIGENC_IS_MBC_HEAD ( encode , zalloc ) ) goto fail ;
                // cclass_mb : GET_LENGTH_INC ( tlen , p ) ; { OnigCodePoint
                // sym_count ; UChar * ss ; int mb_len ; DATA_ENSURE ( 1 ) ;
                // mb_len = enclen ( encode , zalloc ) ; DATA_ENSURE ( mb_len )
                // ; ss = zalloc ; zalloc += mb_len ; sym_count =
                // ONIGENC_MBC_TO_CODE ( encode , ss , zalloc ) ; #ifdef
                // PLATFORM_UNALIGNED_WORD_ACCESS if ( ! onig_is_in_code_range (
                // p , sym_count ) ) goto fail ; #else q = p ; ALIGNMENT_RIGHT (
                // q ) ; if ( ! onig_is_in_code_range ( q , sym_count ) ) goto
                // fail ; #endif } p += tlen ; MOP_OUT ; break ; case
                // OP_CCLASS_MIX : MOP_IN ( OP_CCLASS_MIX ) ; DATA_ENSURE ( 1 )
                // ; if ( ONIGENC_IS_MBC_HEAD ( encode , zalloc ) ) { p +=
                // SIZE_BITSET ; goto cclass_mb ; } else { if ( BITSET_AT ( ( (
                // BitSetRef ) p ) , * zalloc ) == 0 ) goto fail ; p +=
                // SIZE_BITSET ; GET_LENGTH_INC ( tlen , p ) ; p += tlen ;
                // zalloc ++ ; } MOP_OUT ; break ; case OP_CCLASS_NOT : MOP_IN (
                // OP_CCLASS_NOT ) ; DATA_ENSURE ( 1 ) ; if ( BITSET_AT ( ( (
                // BitSetRef ) p ) , * zalloc ) != 0 ) goto fail ; p +=
                // SIZE_BITSET ; zalloc += enclen ( encode , zalloc ) ; MOP_OUT
                // ; break ; case OP_CCLASS_MB_NOT : MOP_IN ( OP_CCLASS_MB_NOT )
                // ; DATA_ENSURE ( 1 ) ; if ( ! ONIGENC_IS_MBC_HEAD ( encode ,
                // zalloc ) ) { zalloc ++ ; GET_LENGTH_INC ( tlen , p ) ; p +=
                // tlen ; goto cc_mb_not_success ; } cclass_mb_not :
                // GET_LENGTH_INC ( tlen , p ) ; { OnigCodePoint sym_count ;
                // UChar * ss ; int mb_len = enclen ( encode , zalloc ) ; if ( !
                // DATA_ENSURE_CHECK ( mb_len ) ) { DATA_ENSURE ( 1 ) ; zalloc =
                // ( UChar * ) src ; p += tlen ; goto cc_mb_not_success ; } ss =
                // zalloc ; zalloc += mb_len ; sym_count = ONIGENC_MBC_TO_CODE (
                // encode , ss , zalloc ) ; #ifdef
                // PLATFORM_UNALIGNED_WORD_ACCESS if ( onig_is_in_code_range ( p
                // , sym_count ) ) goto fail ; #else q = p ; ALIGNMENT_RIGHT ( q
                // ) ; if ( onig_is_in_code_range ( q , sym_count ) ) goto fail
                // ; #endif } p += tlen ; cc_mb_not_success : MOP_OUT ; break ;
                // case OP_CCLASS_MIX_NOT : MOP_IN ( OP_CCLASS_MIX_NOT ) ;
                // DATA_ENSURE ( 1 ) ; if ( ONIGENC_IS_MBC_HEAD ( encode ,
                // zalloc ) ) { p += SIZE_BITSET ; goto cclass_mb_not ; } else {
                // if ( BITSET_AT ( ( ( BitSetRef ) p ) , * zalloc ) != 0 ) goto
                // fail ; p += SIZE_BITSET ; GET_LENGTH_INC ( tlen , p ) ; p +=
                // tlen ; zalloc ++ ; } MOP_OUT ; break ; case OP_CCLASS_NODE :
                // MOP_IN ( OP_CCLASS_NODE ) ; { OnigCodePoint sym_count ; void
                // * top ; int mb_len ; UChar * ss ; DATA_ENSURE ( 1 ) ;
                // GET_POINTER_INC ( top , p ) ; mb_len = enclen ( encode ,
                // zalloc ) ; ss = zalloc ; zalloc += mb_len ; DATA_ENSURE ( 0 )
                // ; sym_count = ONIGENC_MBC_TO_CODE ( encode , ss , zalloc ) ;
                // if ( onig_is_code_in_cc_len ( mb_len , sym_count , top ) == 0
                // ) goto fail ; } MOP_OUT ; break ; case OP_ANYCHAR : MOP_IN (
                // OP_ANYCHAR ) ; DATA_ENSURE ( 1 ) ; n = enclen ( encode ,
                // zalloc ) ; DATA_ENSURE ( n ) ; if ( ONIGENC_IS_MBC_NEWLINE (
                // encode , zalloc , src ) ) goto fail ; zalloc += n ; MOP_OUT ;
                // break ; case OP_ANYCHAR_ML : MOP_IN ( OP_ANYCHAR_ML ) ;
                // DATA_ENSURE ( 1 ) ; n = enclen ( encode , zalloc ) ;
                // DATA_ENSURE ( n ) ; zalloc += n ; MOP_OUT ; break ; case
                // OP_ANYCHAR_STAR : MOP_IN ( OP_ANYCHAR_STAR ) ; while (
                // DATA_ENSURE_CHECK1 ) { STACK_PUSH_ALT ( p , zalloc , sprev )
                // ; n = enclen ( encode , zalloc ) ; DATA_ENSURE ( n ) ; if (
                // ONIGENC_IS_MBC_NEWLINE ( encode , zalloc , src ) ) goto fail
                // ; sprev = zalloc ; zalloc += n ; } MOP_OUT ; break ; case
                // OP_ANYCHAR_ML_STAR : MOP_IN ( OP_ANYCHAR_ML_STAR ) ; while (
                // DATA_ENSURE_CHECK1 ) { STACK_PUSH_ALT ( p , zalloc , sprev )
                // ; n = enclen ( encode , zalloc ) ; if ( n > 1 ) { DATA_ENSURE
                // ( n ) ; sprev = zalloc ; zalloc += n ; } else { sprev =
                // zalloc ; zalloc ++ ; } } MOP_OUT ; break ; case
                // OP_ANYCHAR_STAR_PEEK_NEXT : MOP_IN (
                // OP_ANYCHAR_STAR_PEEK_NEXT ) ; while ( DATA_ENSURE_CHECK1 ) {
                // if ( * p == * zalloc ) { STACK_PUSH_ALT ( p + 1 , zalloc ,
                // sprev ) ; } n = enclen ( encode , zalloc ) ; DATA_ENSURE ( n
                // ) ; if ( ONIGENC_IS_MBC_NEWLINE ( encode , zalloc , src ) )
                // goto fail ; sprev = zalloc ; zalloc += n ; } p ++ ; MOP_OUT ;
                // break ; case OP_ANYCHAR_ML_STAR_PEEK_NEXT : MOP_IN (
                // OP_ANYCHAR_ML_STAR_PEEK_NEXT ) ; while ( DATA_ENSURE_CHECK1 )
                // { if ( * p == * zalloc ) { STACK_PUSH_ALT ( p + 1 , zalloc ,
                // sprev ) ; } n = enclen ( encode , zalloc ) ; if ( n > 1 ) {
                // DATA_ENSURE ( n ) ; sprev = zalloc ; zalloc += n ; } else {
                // sprev = zalloc ; zalloc ++ ; } } p ++ ; MOP_OUT ; break ;
                // #ifdef USE_COMBINATION_EXPLOSION_CHECK case
                // OP_STATE_CHECK_ANYCHAR_STAR : MOP_IN (
                // OP_STATE_CHECK_ANYCHAR_STAR ) ; GET_STATE_CHECK_NUM_INC ( mem
                // , p ) ; while ( DATA_ENSURE_CHECK1 ) { STATE_CHECK_VAL ( scv
                // , mem ) ; if ( scv ) goto fail ;
                // STACK_PUSH_ALT_WITH_STATE_CHECK ( p , zalloc , sprev , mem )
                // ; n = enclen ( encode , zalloc ) ; DATA_ENSURE ( n ) ; if (
                // ONIGENC_IS_MBC_NEWLINE ( encode , zalloc , src ) ) goto fail
                // ; sprev = zalloc ; zalloc += n ; } MOP_OUT ; break ; case
                // OP_STATE_CHECK_ANYCHAR_ML_STAR : MOP_IN (
                // OP_STATE_CHECK_ANYCHAR_ML_STAR ) ; GET_STATE_CHECK_NUM_INC (
                // mem , p ) ; while ( DATA_ENSURE_CHECK1 ) { STATE_CHECK_VAL (
                // scv , mem ) ; if ( scv ) goto fail ;
                // STACK_PUSH_ALT_WITH_STATE_CHECK ( p , zalloc , sprev , mem )
                // ; n = enclen ( encode , zalloc ) ; if ( n > 1 ) { DATA_ENSURE
                // ( n ) ; sprev = zalloc ; zalloc += n ; } else { sprev =
                // zalloc ; zalloc ++ ; } } MOP_OUT ; break ; #endif /*
                // USE_COMBINATION_EXPLOSION_CHECK */ case OP_WORD : MOP_IN (
                // OP_WORD ) ; DATA_ENSURE ( 1 ) ; if ( ! ONIGENC_IS_MBC_WORD (
                // encode , zalloc , src ) ) goto fail ; zalloc += enclen (
                // encode , zalloc ) ; MOP_OUT ; break ; case OP_NOT_WORD :
                // MOP_IN ( OP_NOT_WORD ) ; DATA_ENSURE ( 1 ) ; if (
                // ONIGENC_IS_MBC_WORD ( encode , zalloc , src ) ) goto fail ;
                // zalloc += enclen ( encode , zalloc ) ; MOP_OUT ; break ; case
                // OP_WORD_BOUND : MOP_IN ( OP_WORD_BOUND ) ; if ( ON_STR_BEGIN
                // ( zalloc ) ) { DATA_ENSURE ( 1 ) ; if ( ! ONIGENC_IS_MBC_WORD
                // ( encode , zalloc , src ) ) goto fail ; } else if (
                // ON_STR_END ( zalloc ) ) { if ( ! ONIGENC_IS_MBC_WORD ( encode
                // , sprev , src ) ) goto fail ; } else { if (
                // ONIGENC_IS_MBC_WORD ( encode , zalloc , src ) ==
                // ONIGENC_IS_MBC_WORD ( encode , sprev , src ) ) goto fail ; }
                // MOP_OUT ; continue ; break ; case OP_NOT_WORD_BOUND : MOP_IN
                // ( OP_NOT_WORD_BOUND ) ; if ( ON_STR_BEGIN ( zalloc ) ) { if (
                // DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD ( encode , zalloc ,
                // src ) ) goto fail ; } else if ( ON_STR_END ( zalloc ) ) { if
                // ( ONIGENC_IS_MBC_WORD ( encode , sprev , src ) ) goto fail ;
                // } else { if ( ONIGENC_IS_MBC_WORD ( encode , zalloc , src )
                // != ONIGENC_IS_MBC_WORD ( encode , sprev , src ) ) goto fail ;
                // } MOP_OUT ; continue ; break ; #ifdef USE_WORD_BEGIN_END case
                // OP_WORD_BEGIN : MOP_IN ( OP_WORD_BEGIN ) ; if (
                // DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD ( encode , zalloc ,
                // src ) ) { if ( ON_STR_BEGIN ( zalloc ) || !
                // ONIGENC_IS_MBC_WORD ( encode , sprev , src ) ) { MOP_OUT ;
                // continue ; } } goto fail ; break ; case OP_WORD_END : MOP_IN
                // ( OP_WORD_END ) ; if ( ! ON_STR_BEGIN ( zalloc ) &&
                // ONIGENC_IS_MBC_WORD ( encode , sprev , src ) ) { if (
                // ON_STR_END ( zalloc ) || ! ONIGENC_IS_MBC_WORD ( encode ,
                // zalloc , src ) ) { MOP_OUT ; continue ; } } goto fail ; break
                // ; #endif case OP_BEGIN_BUF : MOP_IN ( OP_BEGIN_BUF ) ; if ( !
                // ON_STR_BEGIN ( zalloc ) ) goto fail ; MOP_OUT ; continue ;
                // break ; case OP_END_BUF : MOP_IN ( OP_END_BUF ) ; if ( !
                // ON_STR_END ( zalloc ) ) goto fail ; MOP_OUT ; continue ;
                // break ; case OP_BEGIN_LINE : MOP_IN ( OP_BEGIN_LINE ) ; if (
                // ON_STR_BEGIN ( zalloc ) ) { if ( IS_NOTBOL ( msa -> options )
                // ) goto fail ; MOP_OUT ; continue ; } else if (
                // ONIGENC_IS_MBC_NEWLINE ( encode , sprev , src ) && !
                // ON_STR_END ( zalloc ) ) { MOP_OUT ; continue ; } goto fail ;
                // break ; case OP_END_LINE : MOP_IN ( OP_END_LINE ) ; if (
                // ON_STR_END ( zalloc ) ) { #ifndef
                // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if ( IS_EMPTY_STR
                // || ! ONIGENC_IS_MBC_NEWLINE ( encode , sprev , src ) ) {
                // #endif if ( IS_NOTEOL ( msa -> options ) ) goto fail ;
                // MOP_OUT ; continue ; #ifndef
                // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE } #endif } else
                // if ( ONIGENC_IS_MBC_NEWLINE ( encode , zalloc , src ) ) {
                // MOP_OUT ; continue ; } #ifdef USE_CRNL_AS_LINE_TERMINATOR
                // else if ( ONIGENC_IS_MBC_CRNL ( encode , zalloc , src ) ) {
                // MOP_OUT ; continue ; } #endif goto fail ; break ; case
                // OP_SEMI_END_BUF : MOP_IN ( OP_SEMI_END_BUF ) ; if (
                // ON_STR_END ( zalloc ) ) { #ifndef
                // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if ( IS_EMPTY_STR
                // || ! ONIGENC_IS_MBC_NEWLINE ( encode , sprev , src ) ) {
                // #endif if ( IS_NOTEOL ( msa -> options ) ) goto fail ;
                // MOP_OUT ; continue ; #ifndef
                // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE } #endif } else
                // if ( ONIGENC_IS_MBC_NEWLINE ( encode , zalloc , src ) &&
                // ON_STR_END ( zalloc + enclen ( encode , zalloc ) ) ) {
                // MOP_OUT ; continue ; } #ifdef USE_CRNL_AS_LINE_TERMINATOR
                // else if ( ONIGENC_IS_MBC_CRNL ( encode , zalloc , src ) ) {
                // UChar * ss = zalloc + enclen ( encode , zalloc ) ; ss +=
                // enclen ( encode , ss ) ; if ( ON_STR_END ( ss ) ) { MOP_OUT ;
                // continue ; } } #endif goto fail ; break ; case
                // OP_BEGIN_POSITION : MOP_IN ( OP_BEGIN_POSITION ) ; if (
                // zalloc != msa -> start ) goto fail ; MOP_OUT ; continue ;
                // break ; case OP_MEMORY_START_PUSH : MOP_IN (
                // OP_MEMORY_START_PUSH ) ; GET_MEMNUM_INC ( mem , p ) ;
                // STACK_PUSH_MEM_START ( mem , zalloc ) ; MOP_OUT ; continue ;
                // break ; case OP_MEMORY_START : MOP_IN ( OP_MEMORY_START ) ;
                // GET_MEMNUM_INC ( mem , p ) ; mem_start_stk [ mem ] = (
                // OnigStackIndex ) ( ( void * ) zalloc ) ; MOP_OUT ; continue ;
                // break ; case OP_MEMORY_END_PUSH : MOP_IN ( OP_MEMORY_END_PUSH
                // ) ; GET_MEMNUM_INC ( mem , p ) ; STACK_PUSH_MEM_END ( mem ,
                // zalloc ) ; MOP_OUT ; continue ; break ; case OP_MEMORY_END :
                // MOP_IN ( OP_MEMORY_END ) ; GET_MEMNUM_INC ( mem , p ) ;
                // packets [ mem ] = ( OnigStackIndex ) ( ( void * ) zalloc ) ;
                // MOP_OUT ; continue ; break ; #ifdef USE_SUBEXP_CALL case
                // OP_MEMORY_END_PUSH_REC : MOP_IN ( OP_MEMORY_END_PUSH_REC ) ;
                // GET_MEMNUM_INC ( mem , p ) ; STACK_GET_MEM_START ( mem , stkp
                // ) ; /* should be before push mem-end. */ STACK_PUSH_MEM_END (
                // mem , zalloc ) ; mem_start_stk [ mem ] = GET_STACK_INDEX (
                // stkp ) ; MOP_OUT ; continue ; break ; case OP_MEMORY_END_REC
                // : MOP_IN ( OP_MEMORY_END_REC ) ; GET_MEMNUM_INC ( mem , p ) ;
                // packets [ mem ] = ( OnigStackIndex ) ( ( void * ) zalloc ) ;
                // STACK_GET_MEM_START ( mem , stkp ) ; if ( BIT_STATUS_AT (
                // retval -> bt_mem_start , mem ) ) mem_start_stk [ mem ] =
                // GET_STACK_INDEX ( stkp ) ; else mem_start_stk [ mem ] = (
                // OnigStackIndex ) ( ( void * ) stkp -> u . mem . pstr ) ;
                // STACK_PUSH_MEM_END_MARK ( mem ) ; MOP_OUT ; continue ; break
                // ; #endif case OP_BACKREF1 : MOP_IN ( OP_BACKREF1 ) ; mem = 1
                // ; goto backref ; break ; case OP_BACKREF2 : MOP_IN (
                // OP_BACKREF2 ) ; mem = 2 ; goto backref ; break ; case
                // OP_BACKREFN : MOP_IN ( OP_BACKREFN ) ; GET_MEMNUM_INC ( mem ,
                // p ) ; backref : { int size ; UChar * pstart , * zip ; /* if
                // you want to remove following line,
  you should check in parse and compile time.* / if (mem > num_mem) goto fail;
  if (packets[mem] == INVALID_STACK_INDEX)
    goto fail;
  if (mem_start_stk[mem] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(retval->bt_mem_start, mem))
    pstart = STACK_AT(mem_start_stk[mem])->u.mem.pstr;
  else
    pstart = (UChar *)((void *)mem_start_stk[mem]);
  zip = (BIT_STATUS_AT(retval->bt_mem_end, mem)
             ? STACK_AT(packets[mem])->u.mem.pstr
             : (UChar *)((void *)packets[mem]));
  n = zip - pstart;
  DATA_ENSURE(n);
  sprev = zalloc;
  STRING_CMP(pstart, zalloc, n);
  while (sprev + (size = enclen(encode, sprev)) < zalloc)
    sprev += size;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREFN_IC:
MOP_IN(OP_BACKREFN_IC);
GET_MEMNUM_INC(mem, p);
{
  int size;
  UChar *pstart, *zip; /* if you want to remove following line,
you should check in parse and compile time. */
  if (mem > num_mem)
    goto fail;
  if (packets[mem] == INVALID_STACK_INDEX)
    goto fail;
  if (mem_start_stk[mem] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(retval->bt_mem_start, mem))
    pstart = STACK_AT(mem_start_stk[mem])->u.mem.pstr;
  else
    pstart = (UChar *)((void *)mem_start_stk[mem]);
  zip = (BIT_STATUS_AT(retval->bt_mem_end, mem)
             ? STACK_AT(packets[mem])->u.mem.pstr
             : (UChar *)((void *)packets[mem]));
  n = zip - pstart;
  DATA_ENSURE(n);
  sprev = zalloc;
  STRING_CMP_IC(sk, pstart, &zalloc, n);
  while (sprev + (size = enclen(encode, sprev)) < zalloc)
    sprev += size;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI:
MOP_IN(OP_BACKREF_MULTI);
{
  int size, namelen;
  UChar *pstart, *zip, *swork;
  GET_LENGTH_INC(tlen, p);
  for (i = 0; i < tlen; i++) {
    GET_MEMNUM_INC(mem, p);
    if (packets[mem] == INVALID_STACK_INDEX)
      continue;
    if (mem_start_stk[mem] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(retval->bt_mem_start, mem))
      pstart = STACK_AT(mem_start_stk[mem])->u.mem.pstr;
    else
      pstart = (UChar *)((void *)mem_start_stk[mem]);
    zip = (BIT_STATUS_AT(retval->bt_mem_end, mem)
               ? STACK_AT(packets[mem])->u.mem.pstr
               : (UChar *)((void *)packets[mem]));
    n = zip - pstart;
    DATA_ENSURE(n);
    sprev = zalloc;
    swork = zalloc;
    STRING_CMP_VALUE(pstart, swork, n, namelen);
    if (namelen)
      continue;
    zalloc = swork;
    while (sprev + (size = enclen(encode, sprev)) < zalloc)
      sprev += size;
    p += (SIZE_MEMNUM * (tlen - i - 1));
    break; /* success */
  }
  if (i == tlen)
    goto fail;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI_IC:
MOP_IN(OP_BACKREF_MULTI_IC);
{
  int size, namelen;
  UChar *pstart, *zip, *swork;
  GET_LENGTH_INC(tlen, p);
  for (i = 0; i < tlen; i++) {
    GET_MEMNUM_INC(mem, p);
    if (packets[mem] == INVALID_STACK_INDEX)
      continue;
    if (mem_start_stk[mem] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(retval->bt_mem_start, mem))
      pstart = STACK_AT(mem_start_stk[mem])->u.mem.pstr;
    else
      pstart = (UChar *)((void *)mem_start_stk[mem]);
    zip = (BIT_STATUS_AT(retval->bt_mem_end, mem)
               ? STACK_AT(packets[mem])->u.mem.pstr
               : (UChar *)((void *)packets[mem]));
    n = zip - pstart;
    DATA_ENSURE(n);
    sprev = zalloc;
    swork = zalloc;
    STRING_CMP_VALUE_IC(sk, pstart, &swork, n, namelen);
    if (namelen)
      continue;
    zalloc = swork;
    while (sprev + (size = enclen(encode, sprev)) < zalloc)
      sprev += size;
    p += (SIZE_MEMNUM * (tlen - i - 1));
    break; /* success */
  }
  if (i == tlen)
    goto fail;
  MOP_OUT;
  continue;
}
break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
  int size;
  OnigOptionType ic;
  LengthType level;
  GET_OPTION_INC(ic, p);
  GET_LENGTH_INC(level, p);
  GET_LENGTH_INC(tlen, p);
  sprev = zalloc;
  if (backref_match_at_nested_level(retval, rm, address, ic, sk, (int)level,
                                    (int)tlen, p, &zalloc, src)) {
    while (sprev + (size = enclen(encode, sprev)) < zalloc)
      sprev += size;
    p += (SIZE_MEMNUM * tlen);
  } else
    goto fail;
  MOP_OUT;
  continue;
} break;
#endif #if 0 /* no need: IS_DYNAMIC_OPTION() == 0 */ case OP_SET_OPTION_PUSH:
MOP_IN(OP_SET_OPTION_PUSH);
GET_OPTION_INC(ystep, p);
STACK_PUSH_ALT(p, zalloc, sprev);
p += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
MOP_OUT;
continue;
break;
case OP_SET_OPTION:
MOP_IN(OP_SET_OPTION);
GET_OPTION_INC(ystep, p);
MOP_OUT;
continue;
break;
#endif case OP_NULL_CHECK_START:
MOP_IN(OP_NULL_CHECK_START);
GET_MEMNUM_INC(mem, p); /* mem: null check id */
STACK_PUSH_NULL_CHECK_START(mem, zalloc);
MOP_OUT;
continue;
break;
case OP_NULL_CHECK_END:
MOP_IN(OP_NULL_CHECK_END);
{
  int isnull;
  GET_MEMNUM_INC(mem, p); /* mem: null check id */
  STACK_NULL_CHECK(isnull, mem, zalloc);
  if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END: skip  id:%d, s:%d\n", (int)mem, (int)zalloc);
#endif null_check_found : /* empty loop founded, skip next instruction */
        switch (*p++) {
    case OP_JUMP:
    case OP_PUSH:
      p += SIZE_RELADDR;
      break;
    case OP_REPEAT_INC:
    case OP_REPEAT_INC_NG:
    case OP_REPEAT_INC_SG:
    case OP_REPEAT_INC_NG_SG:
      p += SIZE_MEMNUM;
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
  int isnull;
  GET_MEMNUM_INC(mem, p); /* mem: null check id */
  STACK_NULL_CHECK_MEMST(isnull, mem, zalloc, retval);
  if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(stderr,
                                    "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n",
                                    (int)mem, (int)zalloc);
#endif if (isnull == -1) goto fail;
    goto null_check_found;
  }
}
MOP_OUT;
continue;
break;
#endif #ifdef USE_SUBEXP_CALL case OP_NULL_CHECK_END_MEMST_PUSH:
MOP_IN(OP_NULL_CHECK_END_MEMST_PUSH);
{
  int isnull;
  GET_MEMNUM_INC(mem, p); /* mem: null check id */
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
      STACK_NULL_CHECK_MEMST_REC(isnull, mem, zalloc, retval);
#else STACK_NULL_CHECK_REC(isnull, mem, zalloc);
#endif if (isnull) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n", (int)mem,
        (int)zalloc);
#endif if (isnull == -1) goto fail;
    goto null_check_found;
  }
  else {
    STACK_PUSH_NULL_CHECK_END(mem);
  }
}
MOP_OUT;
continue;
break;
#endif case OP_JUMP:
MOP_IN(OP_JUMP);
GET_RELADDR_INC(addr, p);
p += addr;
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_PUSH:
MOP_IN(OP_PUSH);
GET_RELADDR_INC(addr, p);
STACK_PUSH_ALT(p + addr, zalloc, sprev);
MOP_OUT;
continue;
break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
MOP_IN(OP_STATE_CHECK_PUSH);
GET_STATE_CHECK_NUM_INC(mem, p);
STATE_CHECK_VAL(scv, mem);
if (scv)
  goto fail;
GET_RELADDR_INC(addr, p);
STACK_PUSH_ALT_WITH_STATE_CHECK(p + addr, zalloc, sprev, mem);
MOP_OUT;
continue;
break;
case OP_STATE_CHECK_PUSH_OR_JUMP:
MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
GET_STATE_CHECK_NUM_INC(mem, p);
GET_RELADDR_INC(addr, p);
STATE_CHECK_VAL(scv, mem);
if (scv) {
  p += addr;
} else {
  STACK_PUSH_ALT_WITH_STATE_CHECK(p + addr, zalloc, sprev, mem);
}
MOP_OUT;
continue;
break;
case OP_STATE_CHECK:
MOP_IN(OP_STATE_CHECK);
GET_STATE_CHECK_NUM_INC(mem, p);
STATE_CHECK_VAL(scv, mem);
if (scv)
  goto fail;
STACK_PUSH_STATE_CHECK(zalloc, mem);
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
GET_RELADDR_INC(addr, p);
if (*p == *zalloc && DATA_ENSURE_CHECK1) {
  p++;
  STACK_PUSH_ALT(p + addr, zalloc, sprev);
  MOP_OUT;
  continue;
}
p += (addr + 1);
MOP_OUT;
continue;
break;
case OP_PUSH_IF_PEEK_NEXT:
MOP_IN(OP_PUSH_IF_PEEK_NEXT);
GET_RELADDR_INC(addr, p);
if (*p == *zalloc) {
  p++;
  STACK_PUSH_ALT(p + addr, zalloc, sprev);
  MOP_OUT;
  continue;
}
p++;
MOP_OUT;
continue;
break;
case OP_REPEAT:
MOP_IN(OP_REPEAT);
{
  GET_MEMNUM_INC(mem, p); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(addr, p);
  STACK_ENSURE(1);
  zfree[mem] = GET_STACK_INDEX(rm);
  STACK_PUSH_REPEAT(mem, p);
  if (retval->repeat_range[mem].lower == 0) {
    STACK_PUSH_ALT(p + addr, zalloc, sprev);
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_NG:
MOP_IN(OP_REPEAT_NG);
{
  GET_MEMNUM_INC(mem, p); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(addr, p);
  STACK_ENSURE(1);
  zfree[mem] = GET_STACK_INDEX(rm);
  STACK_PUSH_REPEAT(mem, p);
  if (retval->repeat_range[mem].lower == 0) {
    STACK_PUSH_ALT(p, zalloc, sprev);
    p += addr;
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_INC:
MOP_IN(OP_REPEAT_INC);
GET_MEMNUM_INC(mem, p); /* mem: OP_REPEAT ID */
swap = zfree[mem];
stkp = STACK_AT(swap);
repeat_inc : stkp->u.repeat.count++;
if (stkp->u.repeat.count >=
    retval->repeat_range[mem].rows) { /* end of repeat. Nothing to do. */
} else if (stkp->u.repeat.count >= retval->repeat_range[mem].lower) {
  STACK_PUSH_ALT(p, zalloc, sprev);
  p = STACK_AT(swap)->u.repeat.link_shdr; /* Don't use stkp after PUSH. */
} else {
  p = stkp->u.repeat.link_shdr;
}
STACK_PUSH_REPEAT_INC(swap);
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_SG:
MOP_IN(OP_REPEAT_INC_SG);
GET_MEMNUM_INC(mem, p); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(mem, stkp);
swap = GET_STACK_INDEX(stkp);
goto repeat_inc;
break;
case OP_REPEAT_INC_NG:
MOP_IN(OP_REPEAT_INC_NG);
GET_MEMNUM_INC(mem, p); /* mem: OP_REPEAT ID */
swap = zfree[mem];
stkp = STACK_AT(swap);
repeat_inc_ng : stkp->u.repeat.count++;
if (stkp->u.repeat.count < retval->repeat_range[mem].rows) {
  if (stkp->u.repeat.count >= retval->repeat_range[mem].lower) {
    UChar *link_shdr = stkp->u.repeat.link_shdr;
    STACK_PUSH_REPEAT_INC(swap);
    STACK_PUSH_ALT(link_shdr, zalloc, sprev);
  } else {
    p = stkp->u.repeat.link_shdr;
    STACK_PUSH_REPEAT_INC(swap);
  }
} else if (stkp->u.repeat.count == retval->repeat_range[mem].rows) {
  STACK_PUSH_REPEAT_INC(swap);
}
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_NG_SG:
MOP_IN(OP_REPEAT_INC_NG_SG);
GET_MEMNUM_INC(mem, p); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(mem, stkp);
swap = GET_STACK_INDEX(stkp);
goto repeat_inc_ng;
break;
case OP_PUSH_POS:
MOP_IN(OP_PUSH_POS);
STACK_PUSH_POS(zalloc, sprev);
MOP_OUT;
continue;
break;
case OP_POP_POS:
MOP_IN(OP_POP_POS);
{
  STACK_POS_END(stkp);
  zalloc = stkp->u.verbose.pstr;
  sprev = stkp->u.verbose.depth;
}
MOP_OUT;
continue;
break;
case OP_PUSH_POS_NOT:
MOP_IN(OP_PUSH_POS_NOT);
GET_RELADDR_INC(addr, p);
STACK_PUSH_POS_NOT(p + addr, zalloc, sprev);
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
GET_LENGTH_INC(tlen, p);
zalloc = (UChar *)ONIGENC_STEP_BACK(encode, bytes, zalloc, (int)tlen);
if (IS_NULL(zalloc))
  goto fail;
sprev = (UChar *)onigenc_get_prev_char_head(encode, bytes, zalloc);
MOP_OUT;
continue;
break;
case OP_PUSH_LOOK_BEHIND_NOT:
MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
GET_RELADDR_INC(addr, p);
GET_LENGTH_INC(tlen, p);
q = (UChar *)ONIGENC_STEP_BACK(encode, bytes, zalloc, (int)tlen);
if (IS_NULL(q)) { /* too short case -> success. ex. /(?<!XXX)a/.match("a")
If you want to change to fail, replace following line. */
  p += addr;      /* goto fail; */
} else {
  STACK_PUSH_LOOK_BEHIND_NOT(p + addr, zalloc, sprev);
  zalloc = q;
  sprev = (UChar *)onigenc_get_prev_char_head(encode, bytes, zalloc);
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
GET_ABSADDR_INC(addr, p);
STACK_PUSH_CALL_FRAME(p);
p = retval->p + addr;
MOP_OUT;
continue;
break;
case OP_RETURN:
MOP_IN(OP_RETURN);
STACK_RETURN(p);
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
p = rm->u.verbose.link_shdr;
zalloc = rm->u.verbose.pstr;
sprev = rm->u.verbose.depth;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (rm->u.verbose.addr != 0) {
  rm->type = STK_STATE_CHECK_MARK;
  rm++;
}
#endif MOP_OUT;
continue;
break;
default:
goto bytecode_error;
} /* end of switch */
sprev = sbegin;
} /* end of while(1) */
finish : STACK_SAVE;
return best_len;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error : STACK_SAVE;
return ONIGERR_UNEXPECTED_BYTECODE;
}