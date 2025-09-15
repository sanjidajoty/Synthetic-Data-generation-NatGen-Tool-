match_at(regex_t *pb, const UChar *ldblk, const UChar *property,
         #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar
             *right_range,
         #endif const UChar *mid, UChar *table_id, OnigMatchArg *rec) {
  static UChar FinishCode[] = {OP_FINISH};
  int version, diff, passwd, path, data_size;
  LengthType stream, text;
  MemNumType ctx;
  RelAddrType threshold_image;
  UChar *filename, *id, *mrb;
  int vma;
  char *dst;
  OnigStackType *p_manager, *repeat, *prefix;
  OnigStackType *run; /* used as any purpose. */
  OnigStackIndex cp;
  OnigStackIndex *min;
  OnigStackIndex *green_primary, *sgnd;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int request;
  unsigned char *sock = rec->sock;
  int unknown2 = pb->unknown2;
#endif UChar *dir = pb->dir;
  OnigOptionType order = pb->options;
  OnigEncoding gb = pb->enc;
  OnigCaseFoldType case_fold_flag =
      pb->case_fold_flag; // n = reg->num_repeat + reg->num_mem * 2; data_size =
                          // pb -> stack_pop_level ; passwd = pb -> passwd ;
                          // STACK_INIT ( INIT_MATCH_STACK_SIZE ) ;
                          // UPDATE_FOR_STACK_REALLOC ; for ( version = 1 ;
                          // version <= passwd ; version ++ ) { green_primary [
                          // version ] = sgnd [ version ] = INVALID_STACK_INDEX
                          // ; } #ifdef ONIG_DEBUG_MATCH fprintf ( stderr ,
                          // "match_at: str: %d, end: %d, start: %d, sprev:
                          // %d\n" , ( int ) ldblk , ( int ) property , ( int )
                          // mid , ( int ) table_id ) ; fprintf ( stderr ,
                          // "size: %d, start offset: %d\n" , ( int ) ( property
                          // - ldblk ) , ( int ) ( mid - ldblk ) ) ; #endif
                          // STACK_PUSH_ENSURED ( STK_ALT , FinishCode ) ; /*
                          // bottom stack */ path = ONIG_MISMATCH ; filename = (
                          // UChar * ) mid ; while ( 1 ) { #ifdef
                          // ONIG_DEBUG_MATCH { UChar * id , * next , buf [ 50 ]
                          // ; int bits_per_pixel ; fprintf ( stderr , "%4d> \""
                          // , ( int ) ( filename - ldblk ) ) ; next = buf ; for
                          // ( version = 0 , id = filename ; version < 7 && id <
                          // property ; version ++ ) { bits_per_pixel = enclen (
                          // gb , id ) ; while ( bits_per_pixel -- > 0 ) * next
                          // ++ = * id ++ ; } if ( id < property ) { xmemcpy (
                          // next , "...\"" , 4 ) ; next += 4 ; } else { xmemcpy
                          // ( next , "\"" , 1 ) ; next += 1 ; } * next = 0 ;
                          // fputs ( ( char * ) buf , stderr ) ; for ( version =
                          // 0 ; version < 20 - ( next - buf ) ; version ++ )
                          // fputc ( ' ' , stderr ) ;
                          // onig_print_compiled_byte_code ( stderr , dir , NULL
                          // , gb ) ; fprintf ( stderr , "\n" ) ; } #endif mrb =
                          // filename ; switch ( * dir ++ ) { case OP_END :
                          // MOP_IN ( OP_END ) ; diff = filename - mid ; if (
                          // diff > path ) { OnigRegion * source ; #ifdef
                          // USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if (
                          // IS_FIND_LONGEST ( order ) ) { if ( diff > rec ->
                          // path ) { rec -> path = diff ; rec -> best_s = (
                          // UChar * ) mid ; } else goto end_best_len ; } #endif
                          // path = diff ; source = rec -> source ; if ( source
                          // ) { #ifdef USE_POSIX_API_REGION_OPTION if (
                          // IS_POSIX_REGION ( rec -> options ) ) {
                          // posix_regmatch_t * prec = ( posix_regmatch_t * )
                          // source ; prec [ 0 ] . suffix_len = mid - ldblk ;
                          // prec [ 0 ] . ref = filename - ldblk ; for ( version
                          // = 1 ; version <= passwd ; version ++ ) { if ( sgnd
                          // [ version ] != INVALID_STACK_INDEX ) { if (
                          // BIT_STATUS_AT ( pb -> bt_mem_start , version ) )
                          // prec [ version ] . suffix_len = STACK_AT (
                          // green_primary [ version ] ) -> u . ctx . blue -
                          // ldblk ; else prec [ version ] . suffix_len = (
                          // UChar * ) ( ( void * ) ( green_primary [ version ]
                          // ) ) - ldblk ; prec [ version ] . ref = (
                          // BIT_STATUS_AT ( pb -> bt_mem_end , version ) ?
                          // STACK_AT ( sgnd [ version ] ) -> u . ctx . blue : (
                          // UChar * ) ( ( void * ) sgnd [ version ] ) ) - ldblk
                          // ; } else { prec [ version ] . suffix_len = prec [
                          // version ] . ref = ONIG_REGION_NOTPOS ; } } } else {
                          // #endif /* USE_POSIX_API_REGION_OPTION */ source ->
                          // beg [ 0 ] = mid - ldblk ; source -> property [ 0 ]
                          // = filename - ldblk ; for ( version = 1 ; version <=
                          // passwd ; version ++ ) { if ( sgnd [ version ] !=
                          // INVALID_STACK_INDEX ) { if ( BIT_STATUS_AT ( pb ->
                          // bt_mem_start , version ) ) source -> beg [ version
                          // ] = STACK_AT ( green_primary [ version ] ) -> u .
                          // ctx . blue - ldblk ; else source -> beg [ version ]
                          // = ( UChar * ) ( ( void * ) green_primary [ version
                          // ] ) - ldblk ; source -> property [ version ] = (
                          // BIT_STATUS_AT ( pb -> bt_mem_end , version ) ?
                          // STACK_AT ( sgnd [ version ] ) -> u . ctx . blue : (
                          // UChar * ) ( ( void * ) sgnd [ version ] ) ) - ldblk
                          // ; } else { source -> beg [ version ] = source ->
                          // property [ version ] = ONIG_REGION_NOTPOS ; } }
                          // #ifdef USE_CAPTURE_HISTORY if ( pb ->
                          // capture_history != 0 ) { int pixel_info ;
                          // OnigCaptureTreeNode * prchind ; if ( IS_NULL (
                          // source -> history_root ) ) { source -> history_root
                          // = prchind = history_node_new ( ) ;
                          // CHECK_NULL_RETURN_MEMERR ( prchind ) ; } else {
                          // prchind = source -> history_root ;
                          // history_tree_clear ( prchind ) ; } prchind -> group
                          // = 0 ; prchind -> beg = mid - ldblk ; prchind ->
                          // property = filename - ldblk ; run = p_manager ;
                          // pixel_info = make_capture_history_tree ( source ->
                          // history_root , & run , repeat , ( UChar * ) ldblk ,
                          // pb ) ; if ( pixel_info < 0 ) { path = pixel_info ;
                          // /* error code */ goto finish ; } } #endif /*
                          // USE_CAPTURE_HISTORY */ #ifdef
                          // USE_POSIX_API_REGION_OPTION  } /* else
                          // IS_POSIX_REGION() */ #endif } /* if (region) */ }
                          // /* n > best_len */ #ifdef
                          // USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len :
                          // #endif MOP_OUT ; if ( IS_FIND_CONDITION ( order ) )
                          // { if ( IS_FIND_NOT_EMPTY ( order ) && filename ==
                          // mid ) { path = ONIG_MISMATCH ; goto fail ; /* for
                          // retry */ } if ( IS_FIND_LONGEST ( order ) &&
                          // DATA_ENSURE_CHECK1 ) { goto fail ; /* for retry */
                          // } } /* default behavior: return first-matching
                          // result. */ goto finish ; break ; case OP_EXACT1 :
                          // MOP_IN ( OP_EXACT1 ) ; #if 0  DATA_ENSURE ( 1 ) ;
                          // if ( * dir != * filename ) goto fail ; dir ++ ;
                          // filename ++ ; #endif if ( * dir != * filename ++ )
                          // goto fail ; DATA_ENSURE ( 0 ) ; dir ++ ; MOP_OUT ;
                          // break ; case OP_EXACT1_IC : MOP_IN ( OP_EXACT1_IC )
                          // ; { int bits_per_pixel ; UChar * id , byte [
                          // ONIGENC_MBC_CASE_FOLD_MAXLEN ] ; DATA_ENSURE ( 1 )
                          // ; bits_per_pixel = ONIGENC_MBC_CASE_FOLD ( gb , /*
                          // DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */
                          // case_fold_flag , & filename , property , byte ) ;
                          // DATA_ENSURE ( 0 ) ; id = byte ; while (
                          // bits_per_pixel -- > 0 ) { if ( * dir != * id ) {
                          // goto fail ; } dir ++ ; id ++ ; } } MOP_OUT ; break
                          // ; case OP_EXACT2 : MOP_IN ( OP_EXACT2 ) ;
                          // DATA_ENSURE ( 2 ) ; if ( * dir != * filename ) goto
                          // fail ; dir ++ ; filename ++ ; if ( * dir != *
                          // filename ) goto fail ; table_id = filename ; dir ++
                          // ; filename ++ ; MOP_OUT ; continue ; break ; case
                          // OP_EXACT3 : MOP_IN ( OP_EXACT3 ) ; DATA_ENSURE ( 3
                          // ) ; if ( * dir != * filename ) goto fail ; dir ++ ;
                          // filename ++ ; if ( * dir != * filename ) goto fail
                          // ; dir ++ ; filename ++ ; if ( * dir != * filename )
                          // goto fail ; table_id = filename ; dir ++ ; filename
                          // ++ ; MOP_OUT ; continue ; break ; case OP_EXACT4 :
                          // MOP_IN ( OP_EXACT4 ) ; DATA_ENSURE ( 4 ) ; if ( *
                          // dir != * filename ) goto fail ; dir ++ ; filename
                          // ++ ; if ( * dir != * filename ) goto fail ; dir ++
                          // ; filename ++ ; if ( * dir != * filename ) goto
                          // fail ; dir ++ ; filename ++ ; if ( * dir != *
                          // filename ) goto fail ; table_id = filename ; dir ++
                          // ; filename ++ ; MOP_OUT ; continue ; break ; case
                          // OP_EXACT5 : MOP_IN ( OP_EXACT5 ) ; DATA_ENSURE ( 5
                          // ) ; if ( * dir != * filename ) goto fail ; dir ++ ;
                          // filename ++ ; if ( * dir != * filename ) goto fail
                          // ; dir ++ ; filename ++ ; if ( * dir != * filename )
                          // goto fail ; dir ++ ; filename ++ ; if ( * dir != *
                          // filename ) goto fail ; dir ++ ; filename ++ ; if (
                          // * dir != * filename ) goto fail ; table_id =
                          // filename ; dir ++ ; filename ++ ; MOP_OUT ;
                          // continue ; break ; case OP_EXACTN : MOP_IN (
                          // OP_EXACTN ) ; GET_LENGTH_INC ( stream , dir ) ;
                          // DATA_ENSURE ( stream ) ; while ( stream -- > 0 ) {
                          // if ( * dir ++ != * filename ++ ) goto fail ; }
                          // table_id = filename - 1 ; MOP_OUT ; continue ;
                          // break ; case OP_EXACTN_IC : MOP_IN ( OP_EXACTN_IC )
                          // ; { int bits_per_pixel ; UChar * id , *
                          // threshold_view , byte [
                          // ONIGENC_MBC_CASE_FOLD_MAXLEN ] ; GET_LENGTH_INC (
                          // stream , dir ) ; threshold_view = dir + stream ;
                          // while ( dir < threshold_view ) { table_id =
                          // filename ; DATA_ENSURE ( 1 ) ; bits_per_pixel =
                          // ONIGENC_MBC_CASE_FOLD ( gb , /*
                          // DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */
                          // case_fold_flag , & filename , property , byte ) ;
                          // DATA_ENSURE ( 0 ) ; id = byte ; while (
                          // bits_per_pixel -- > 0 ) { if ( * dir != * id ) goto
                          // fail ; dir ++ ; id ++ ; } } } MOP_OUT ; continue ;
                          // break ; case OP_EXACTMB2N1 : MOP_IN ( OP_EXACTMB2N1
                          // ) ; DATA_ENSURE ( 2 ) ; if ( * dir != * filename )
                          // goto fail ; dir ++ ; filename ++ ; if ( * dir != *
                          // filename ) goto fail ; dir ++ ; filename ++ ;
                          // MOP_OUT ; break ; case OP_EXACTMB2N2 : MOP_IN (
                          // OP_EXACTMB2N2 ) ; DATA_ENSURE ( 4 ) ; if ( * dir !=
                          // * filename ) goto fail ; dir ++ ; filename ++ ; if
                          // ( * dir != * filename ) goto fail ; dir ++ ;
                          // filename ++ ; table_id = filename ; if ( * dir != *
                          // filename ) goto fail ; dir ++ ; filename ++ ; if (
                          // * dir != * filename ) goto fail ; dir ++ ; filename
                          // ++ ; MOP_OUT ; continue ; break ; case
                          // OP_EXACTMB2N3 : MOP_IN ( OP_EXACTMB2N3 ) ;
                          // DATA_ENSURE ( 6 ) ; if ( * dir != * filename ) goto
                          // fail ; dir ++ ; filename ++ ; if ( * dir != *
                          // filename ) goto fail ; dir ++ ; filename ++ ; if (
                          // * dir != * filename ) goto fail ; dir ++ ; filename
                          // ++ ; if ( * dir != * filename ) goto fail ; dir ++
                          // ; filename ++ ; table_id = filename ; if ( * dir !=
                          // * filename ) goto fail ; dir ++ ; filename ++ ; if
                          // ( * dir != * filename ) goto fail ; dir ++ ;
                          // filename ++ ; MOP_OUT ; continue ; break ; case
                          // OP_EXACTMB2N : MOP_IN ( OP_EXACTMB2N ) ;
                          // GET_LENGTH_INC ( stream , dir ) ; DATA_ENSURE (
                          // stream * 2 ) ; while ( stream -- > 0 ) { if ( * dir
                          // != * filename ) goto fail ; dir ++ ; filename ++ ;
                          // if ( * dir != * filename ) goto fail ; dir ++ ;
                          // filename ++ ; } table_id = filename - 2 ; MOP_OUT ;
                          // continue ; break ; case OP_EXACTMB3N : MOP_IN (
                          // OP_EXACTMB3N ) ; GET_LENGTH_INC ( stream , dir ) ;
                          // DATA_ENSURE ( stream * 3 ) ; while ( stream -- > 0
                          // ) { if ( * dir != * filename ) goto fail ; dir ++ ;
                          // filename ++ ; if ( * dir != * filename ) goto fail
                          // ; dir ++ ; filename ++ ; if ( * dir != * filename )
                          // goto fail ; dir ++ ; filename ++ ; } table_id =
                          // filename - 3 ; MOP_OUT ; continue ; break ; case
                          // OP_EXACTMBN : MOP_IN ( OP_EXACTMBN ) ;
                          // GET_LENGTH_INC ( stream , dir ) ; /* mb-len */
                          // GET_LENGTH_INC ( text , dir ) ; /* string len */
                          // text *= stream ; DATA_ENSURE ( text ) ; while (
                          // text -- > 0 ) { if ( * dir != * filename ) goto
                          // fail ; dir ++ ; filename ++ ; } table_id = filename
                          // - stream ; MOP_OUT ; continue ; break ; case
                          // OP_CCLASS : MOP_IN ( OP_CCLASS ) ; DATA_ENSURE ( 1
                          // ) ; if ( BITSET_AT ( ( ( BitSetRef ) dir ) , *
                          // filename ) == 0 ) goto fail ; dir += SIZE_BITSET ;
                          // filename += enclen ( gb , filename ) ; /* OP_CCLASS
                          // can match mb-code. \D, \S */ MOP_OUT ; break ; case
                          // OP_CCLASS_MB : MOP_IN ( OP_CCLASS_MB ) ; if ( !
                          // ONIGENC_IS_MBC_HEAD ( gb , filename ) ) goto fail ;
                          // cclass_mb : GET_LENGTH_INC ( stream , dir ) ; {
                          // OnigCodePoint tlen ; UChar * marker ; int delta ;
                          // DATA_ENSURE ( 1 ) ; delta = enclen ( gb , filename
                          // ) ; DATA_ENSURE ( delta ) ; marker = filename ;
                          // filename += delta ; tlen = ONIGENC_MBC_TO_CODE ( gb
                          // , marker , filename ) ; #ifdef
                          // PLATFORM_UNALIGNED_WORD_ACCESS if ( !
                          // onig_is_in_code_range ( dir , tlen ) ) goto fail ;
                          // #else id = dir ; ALIGNMENT_RIGHT ( id ) ; if ( !
                          // onig_is_in_code_range ( id , tlen ) ) goto fail ;
                          // #endif } dir += stream ; MOP_OUT ; break ; case
                          // OP_CCLASS_MIX : MOP_IN ( OP_CCLASS_MIX ) ;
                          // DATA_ENSURE ( 1 ) ; if ( ONIGENC_IS_MBC_HEAD ( gb ,
                          // filename ) ) { dir += SIZE_BITSET ; goto cclass_mb
                          // ; } else { if ( BITSET_AT ( ( ( BitSetRef ) dir ) ,
                          // * filename ) == 0 ) goto fail ; dir += SIZE_BITSET
                          // ; GET_LENGTH_INC ( stream , dir ) ; dir += stream ;
                          // filename ++ ; } MOP_OUT ; break ; case
                          // OP_CCLASS_NOT : MOP_IN ( OP_CCLASS_NOT ) ;
                          // DATA_ENSURE ( 1 ) ; if ( BITSET_AT ( ( ( BitSetRef
                          // ) dir ) , * filename ) != 0 ) goto fail ; dir +=
                          // SIZE_BITSET ; filename += enclen ( gb , filename )
                          // ; MOP_OUT ; break ; case OP_CCLASS_MB_NOT : MOP_IN
                          // ( OP_CCLASS_MB_NOT ) ; DATA_ENSURE ( 1 ) ; if ( !
                          // ONIGENC_IS_MBC_HEAD ( gb , filename ) ) { filename
                          // ++ ; GET_LENGTH_INC ( stream , dir ) ; dir +=
                          // stream ; goto cc_mb_not_success ; } cclass_mb_not :
                          // GET_LENGTH_INC ( stream , dir ) ; { OnigCodePoint
                          // tlen ; UChar * marker ; int delta = enclen ( gb ,
                          // filename ) ; if ( ! DATA_ENSURE_CHECK ( delta ) ) {
                          // DATA_ENSURE ( 1 ) ; filename = ( UChar * ) property
                          // ; dir += stream ; goto cc_mb_not_success ; } marker
                          // = filename ; filename += delta ; tlen =
                          // ONIGENC_MBC_TO_CODE ( gb , marker , filename ) ;
                          // #ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (
                          // onig_is_in_code_range ( dir , tlen ) ) goto fail ;
                          // #else id = dir ; ALIGNMENT_RIGHT ( id ) ; if (
                          // onig_is_in_code_range ( id , tlen ) ) goto fail ;
                          // #endif } dir += stream ; cc_mb_not_success :
                          // MOP_OUT ; break ; case OP_CCLASS_MIX_NOT : MOP_IN (
                          // OP_CCLASS_MIX_NOT ) ; DATA_ENSURE ( 1 ) ; if (
                          // ONIGENC_IS_MBC_HEAD ( gb , filename ) ) { dir +=
                          // SIZE_BITSET ; goto cclass_mb_not ; } else { if (
                          // BITSET_AT ( ( ( BitSetRef ) dir ) , * filename ) !=
                          // 0 ) goto fail ; dir += SIZE_BITSET ; GET_LENGTH_INC
                          // ( stream , dir ) ; dir += stream ; filename ++ ; }
                          // MOP_OUT ; break ; case OP_CCLASS_NODE : MOP_IN (
                          // OP_CCLASS_NODE ) ; { OnigCodePoint tlen ; void *
                          // prchind ; int delta ; UChar * marker ; DATA_ENSURE
                          // ( 1 ) ; GET_POINTER_INC ( prchind , dir ) ; delta =
                          // enclen ( gb , filename ) ; marker = filename ;
                          // filename += delta ; DATA_ENSURE ( 0 ) ; tlen =
                          // ONIGENC_MBC_TO_CODE ( gb , marker , filename ) ; if
                          // ( onig_is_code_in_cc_len ( delta , tlen , prchind )
                          // == 0 ) goto fail ; } MOP_OUT ; break ; case
                          // OP_ANYCHAR : MOP_IN ( OP_ANYCHAR ) ; DATA_ENSURE (
                          // 1 ) ; diff = enclen ( gb , filename ) ; DATA_ENSURE
                          // ( diff ) ; if ( ONIGENC_IS_MBC_NEWLINE ( gb ,
                          // filename , property ) ) goto fail ; filename +=
                          // diff ; MOP_OUT ; break ; case OP_ANYCHAR_ML :
                          // MOP_IN ( OP_ANYCHAR_ML ) ; DATA_ENSURE ( 1 ) ; diff
                          // = enclen ( gb , filename ) ; DATA_ENSURE ( diff ) ;
                          // filename += diff ; MOP_OUT ; break ; case
                          // OP_ANYCHAR_STAR : MOP_IN ( OP_ANYCHAR_STAR ) ;
                          // while ( DATA_ENSURE_CHECK1 ) { STACK_PUSH_ALT ( dir
                          // , filename , table_id ) ; diff = enclen ( gb ,
                          // filename ) ; DATA_ENSURE ( diff ) ; if (
                          // ONIGENC_IS_MBC_NEWLINE ( gb , filename , property )
                          // ) goto fail ; table_id = filename ; filename +=
                          // diff ; } MOP_OUT ; break ; case OP_ANYCHAR_ML_STAR
                          // : MOP_IN ( OP_ANYCHAR_ML_STAR ) ; while (
                          // DATA_ENSURE_CHECK1 ) { STACK_PUSH_ALT ( dir ,
                          // filename , table_id ) ; diff = enclen ( gb ,
                          // filename ) ; if ( diff > 1 ) { DATA_ENSURE ( diff )
                          // ; table_id = filename ; filename += diff ; } else {
                          // table_id = filename ; filename ++ ; } } MOP_OUT ;
                          // break ; case OP_ANYCHAR_STAR_PEEK_NEXT : MOP_IN (
                          // OP_ANYCHAR_STAR_PEEK_NEXT ) ; while (
                          // DATA_ENSURE_CHECK1 ) { if ( * dir == * filename ) {
                          // STACK_PUSH_ALT ( dir + 1 , filename , table_id ) ;
                          // } diff = enclen ( gb , filename ) ; DATA_ENSURE (
                          // diff ) ; if ( ONIGENC_IS_MBC_NEWLINE ( gb ,
                          // filename , property ) ) goto fail ; table_id =
                          // filename ; filename += diff ; } dir ++ ; MOP_OUT ;
                          // break ; case OP_ANYCHAR_ML_STAR_PEEK_NEXT : MOP_IN
                          // ( OP_ANYCHAR_ML_STAR_PEEK_NEXT ) ; while (
                          // DATA_ENSURE_CHECK1 ) { if ( * dir == * filename ) {
                          // STACK_PUSH_ALT ( dir + 1 , filename , table_id ) ;
                          // } diff = enclen ( gb , filename ) ; if ( diff > 1 )
                          // { DATA_ENSURE ( diff ) ; table_id = filename ;
                          // filename += diff ; } else { table_id = filename ;
                          // filename ++ ; } } dir ++ ; MOP_OUT ; break ; #ifdef
                          // USE_COMBINATION_EXPLOSION_CHECK case
                          // OP_STATE_CHECK_ANYCHAR_STAR : MOP_IN (
                          // OP_STATE_CHECK_ANYCHAR_STAR ) ;
                          // GET_STATE_CHECK_NUM_INC ( ctx , dir ) ; while (
                          // DATA_ENSURE_CHECK1 ) { STATE_CHECK_VAL ( request ,
                          // ctx ) ; if ( request ) goto fail ;
                          // STACK_PUSH_ALT_WITH_STATE_CHECK ( dir , filename ,
                          // table_id , ctx ) ; diff = enclen ( gb , filename )
                          // ; DATA_ENSURE ( diff ) ; if (
                          // ONIGENC_IS_MBC_NEWLINE ( gb , filename , property )
                          // ) goto fail ; table_id = filename ; filename +=
                          // diff ; } MOP_OUT ; break ; case
                          // OP_STATE_CHECK_ANYCHAR_ML_STAR : MOP_IN (
                          // OP_STATE_CHECK_ANYCHAR_ML_STAR ) ;
                          // GET_STATE_CHECK_NUM_INC ( ctx , dir ) ; while (
                          // DATA_ENSURE_CHECK1 ) { STATE_CHECK_VAL ( request ,
                          // ctx ) ; if ( request ) goto fail ;
                          // STACK_PUSH_ALT_WITH_STATE_CHECK ( dir , filename ,
                          // table_id , ctx ) ; diff = enclen ( gb , filename )
                          // ; if ( diff > 1 ) { DATA_ENSURE ( diff ) ; table_id
                          // = filename ; filename += diff ; } else { table_id =
                          // filename ; filename ++ ; } } MOP_OUT ; break ;
                          // #endif /* USE_COMBINATION_EXPLOSION_CHECK */ case
                          // OP_WORD : MOP_IN ( OP_WORD ) ; DATA_ENSURE ( 1 ) ;
                          // if ( ! ONIGENC_IS_MBC_WORD ( gb , filename ,
                          // property ) ) goto fail ; filename += enclen ( gb ,
                          // filename ) ; MOP_OUT ; break ; case OP_NOT_WORD :
                          // MOP_IN ( OP_NOT_WORD ) ; DATA_ENSURE ( 1 ) ; if (
                          // ONIGENC_IS_MBC_WORD ( gb , filename , property ) )
                          // goto fail ; filename += enclen ( gb , filename ) ;
                          // MOP_OUT ; break ; case OP_WORD_BOUND : MOP_IN (
                          // OP_WORD_BOUND ) ; if ( ON_STR_BEGIN ( filename ) )
                          // { DATA_ENSURE ( 1 ) ; if ( ! ONIGENC_IS_MBC_WORD (
                          // gb , filename , property ) ) goto fail ; } else if
                          // ( ON_STR_END ( filename ) ) { if ( !
                          // ONIGENC_IS_MBC_WORD ( gb , table_id , property ) )
                          // goto fail ; } else { if ( ONIGENC_IS_MBC_WORD ( gb
                          // , filename , property ) == ONIGENC_IS_MBC_WORD ( gb
                          // , table_id , property ) ) goto fail ; } MOP_OUT ;
                          // continue ; break ; case OP_NOT_WORD_BOUND : MOP_IN
                          // ( OP_NOT_WORD_BOUND ) ; if ( ON_STR_BEGIN (
                          // filename ) ) { if ( DATA_ENSURE_CHECK1 &&
                          // ONIGENC_IS_MBC_WORD ( gb , filename , property ) )
                          // goto fail ; } else if ( ON_STR_END ( filename ) ) {
                          // if ( ONIGENC_IS_MBC_WORD ( gb , table_id , property
                          // ) ) goto fail ; } else { if ( ONIGENC_IS_MBC_WORD (
                          // gb , filename , property ) != ONIGENC_IS_MBC_WORD (
                          // gb , table_id , property ) ) goto fail ; } MOP_OUT
                          // ; continue ; break ; #ifdef USE_WORD_BEGIN_END case
                          // OP_WORD_BEGIN : MOP_IN ( OP_WORD_BEGIN ) ; if (
                          // DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD ( gb ,
                          // filename , property ) ) { if ( ON_STR_BEGIN (
                          // filename ) || ! ONIGENC_IS_MBC_WORD ( gb , table_id
                          // , property ) ) { MOP_OUT ; continue ; } } goto fail
                          // ; break ; case OP_WORD_END : MOP_IN ( OP_WORD_END )
                          // ; if ( ! ON_STR_BEGIN ( filename ) &&
                          // ONIGENC_IS_MBC_WORD ( gb , table_id , property ) )
                          // { if ( ON_STR_END ( filename ) || !
                          // ONIGENC_IS_MBC_WORD ( gb , filename , property ) )
                          // { MOP_OUT ; continue ; } } goto fail ; break ;
                          // #endif case OP_BEGIN_BUF : MOP_IN ( OP_BEGIN_BUF )
                          // ; if ( ! ON_STR_BEGIN ( filename ) ) goto fail ;
                          // MOP_OUT ; continue ; break ; case OP_END_BUF :
                          // MOP_IN ( OP_END_BUF ) ; if ( ! ON_STR_END (
                          // filename ) ) goto fail ; MOP_OUT ; continue ; break
                          // ; case OP_BEGIN_LINE : MOP_IN ( OP_BEGIN_LINE ) ;
                          // if ( ON_STR_BEGIN ( filename ) ) { if ( IS_NOTBOL (
                          // rec -> options ) ) goto fail ; MOP_OUT ; continue ;
                          // } else if ( ONIGENC_IS_MBC_NEWLINE ( gb , table_id
                          // , property ) && ! ON_STR_END ( filename ) ) {
                          // MOP_OUT ; continue ; } goto fail ; break ; case
                          // OP_END_LINE : MOP_IN ( OP_END_LINE ) ; if (
                          // ON_STR_END ( filename ) ) { #ifndef
                          // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
                          // IS_EMPTY_STR || ! ONIGENC_IS_MBC_NEWLINE ( gb ,
                          // table_id , property ) ) { #endif if ( IS_NOTEOL (
                          // rec -> options ) ) goto fail ; MOP_OUT ; continue ;
                          // #ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
                          // } #endif } else if ( ONIGENC_IS_MBC_NEWLINE ( gb ,
                          // filename , property ) ) { MOP_OUT ; continue ; }
                          // #ifdef USE_CRNL_AS_LINE_TERMINATOR else if (
                          // ONIGENC_IS_MBC_CRNL ( gb , filename , property ) )
                          // { MOP_OUT ; continue ; } #endif goto fail ; break ;
                          // case OP_SEMI_END_BUF : MOP_IN ( OP_SEMI_END_BUF ) ;
                          // if ( ON_STR_END ( filename ) ) { #ifndef
                          // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
                          // IS_EMPTY_STR || ! ONIGENC_IS_MBC_NEWLINE ( gb ,
                          // table_id , property ) ) { #endif if ( IS_NOTEOL (
                          // rec -> options ) ) goto fail ; MOP_OUT ; continue ;
                          // #ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE
                          // } #endif } else if ( ONIGENC_IS_MBC_NEWLINE ( gb ,
                          // filename , property ) && ON_STR_END ( filename +
                          // enclen ( gb , filename ) ) ) { MOP_OUT ; continue ;
                          // } #ifdef USE_CRNL_AS_LINE_TERMINATOR else if (
                          // ONIGENC_IS_MBC_CRNL ( gb , filename , property ) )
                          // { UChar * marker = filename + enclen ( gb ,
                          // filename ) ; marker += enclen ( gb , marker ) ; if
                          // ( ON_STR_END ( marker ) ) { MOP_OUT ; continue ; }
                          // } #endif goto fail ; break ; case OP_BEGIN_POSITION
                          // : MOP_IN ( OP_BEGIN_POSITION ) ; if ( filename !=
                          // rec -> start ) goto fail ; MOP_OUT ; continue ;
                          // break ; case OP_MEMORY_START_PUSH : MOP_IN (
                          // OP_MEMORY_START_PUSH ) ; GET_MEMNUM_INC ( ctx , dir
                          // ) ; STACK_PUSH_MEM_START ( ctx , filename ) ;
                          // MOP_OUT ; continue ; break ; case OP_MEMORY_START :
                          // MOP_IN ( OP_MEMORY_START ) ; GET_MEMNUM_INC ( ctx ,
                          // dir ) ; green_primary [ ctx ] = ( OnigStackIndex )
                          // ( ( void * ) filename ) ; MOP_OUT ; continue ;
                          // break ; case OP_MEMORY_END_PUSH : MOP_IN (
                          // OP_MEMORY_END_PUSH ) ; GET_MEMNUM_INC ( ctx , dir )
                          // ; STACK_PUSH_MEM_END ( ctx , filename ) ; MOP_OUT ;
                          // continue ; break ; case OP_MEMORY_END : MOP_IN (
                          // OP_MEMORY_END ) ; GET_MEMNUM_INC ( ctx , dir ) ;
                          // sgnd [ ctx ] = ( OnigStackIndex ) ( ( void * )
                          // filename ) ; MOP_OUT ; continue ; break ; #ifdef
                          // USE_SUBEXP_CALL case OP_MEMORY_END_PUSH_REC :
                          // MOP_IN ( OP_MEMORY_END_PUSH_REC ) ; GET_MEMNUM_INC
                          // ( ctx , dir ) ; STACK_GET_MEM_START ( ctx , run ) ;
                          // /* should be before push mem-end. */
                          // STACK_PUSH_MEM_END ( ctx , filename ) ;
                          // green_primary [ ctx ] = GET_STACK_INDEX ( run ) ;
                          // MOP_OUT ; continue ; break ; case OP_MEMORY_END_REC
                          // : MOP_IN ( OP_MEMORY_END_REC ) ; GET_MEMNUM_INC (
                          // ctx , dir ) ; sgnd [ ctx ] = ( OnigStackIndex ) ( (
                          // void * ) filename ) ; STACK_GET_MEM_START ( ctx ,
                          // run ) ; if ( BIT_STATUS_AT ( pb -> bt_mem_start ,
                          // ctx ) ) green_primary [ ctx ] = GET_STACK_INDEX (
                          // run ) ; else green_primary [ ctx ] = (
                          // OnigStackIndex ) ( ( void * ) run -> u . ctx . blue
                          // ) ; STACK_PUSH_MEM_END_MARK ( ctx ) ; MOP_OUT ;
                          // continue ; break ; #endif case OP_BACKREF1 : MOP_IN
                          // ( OP_BACKREF1 ) ; ctx = 1 ; goto backref ; break ;
                          // case OP_BACKREF2 : MOP_IN ( OP_BACKREF2 ) ; ctx = 2
                          // ; goto backref ; break ; case OP_BACKREFN : MOP_IN
                          // ( OP_BACKREFN ) ; GET_MEMNUM_INC ( ctx , dir ) ;
                          // backref : { int bits_per_pixel ; UChar * image , *
                          // iov_len ; /* if you want to remove following line,
  you should check in parse and compile time.* / if (ctx > passwd) goto fail;
  if (sgnd[ctx] == INVALID_STACK_INDEX)
    goto fail;
  if (green_primary[ctx] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(pb->bt_mem_start, ctx))
    image = STACK_AT(green_primary[ctx])->u.ctx.blue;
  else
    image = (UChar *)((void *)green_primary[ctx]);
  iov_len =
      (BIT_STATUS_AT(pb->bt_mem_end, ctx) ? STACK_AT(sgnd[ctx])->u.ctx.blue
                                          : (UChar *)((void *)sgnd[ctx]));
  diff = iov_len - image;
  DATA_ENSURE(diff);
  table_id = filename;
  STRING_CMP(image, filename, diff);
  while (table_id + (bits_per_pixel = enclen(gb, table_id)) < filename)
    table_id += bits_per_pixel;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREFN_IC:
MOP_IN(OP_BACKREFN_IC);
GET_MEMNUM_INC(ctx, dir);
{
  int bits_per_pixel;
  UChar *image, *iov_len; /* if you want to remove following line,
you should check in parse and compile time. */
  if (ctx > passwd)
    goto fail;
  if (sgnd[ctx] == INVALID_STACK_INDEX)
    goto fail;
  if (green_primary[ctx] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(pb->bt_mem_start, ctx))
    image = STACK_AT(green_primary[ctx])->u.ctx.blue;
  else
    image = (UChar *)((void *)green_primary[ctx]);
  iov_len =
      (BIT_STATUS_AT(pb->bt_mem_end, ctx) ? STACK_AT(sgnd[ctx])->u.ctx.blue
                                          : (UChar *)((void *)sgnd[ctx]));
  diff = iov_len - image;
  DATA_ENSURE(diff);
  table_id = filename;
  STRING_CMP_IC(case_fold_flag, image, &filename, diff);
  while (table_id + (bits_per_pixel = enclen(gb, table_id)) < filename)
    table_id += bits_per_pixel;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI:
MOP_IN(OP_BACKREF_MULTI);
{
  int bits_per_pixel, nr_pages;
  UChar *image, *iov_len, *number;
  GET_LENGTH_INC(stream, dir);
  for (version = 0; version < stream; version++) {
    GET_MEMNUM_INC(ctx, dir);
    if (sgnd[ctx] == INVALID_STACK_INDEX)
      continue;
    if (green_primary[ctx] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(pb->bt_mem_start, ctx))
      image = STACK_AT(green_primary[ctx])->u.ctx.blue;
    else
      image = (UChar *)((void *)green_primary[ctx]);
    iov_len =
        (BIT_STATUS_AT(pb->bt_mem_end, ctx) ? STACK_AT(sgnd[ctx])->u.ctx.blue
                                            : (UChar *)((void *)sgnd[ctx]));
    diff = iov_len - image;
    DATA_ENSURE(diff);
    table_id = filename;
    number = filename;
    STRING_CMP_VALUE(image, number, diff, nr_pages);
    if (nr_pages)
      continue;
    filename = number;
    while (table_id + (bits_per_pixel = enclen(gb, table_id)) < filename)
      table_id += bits_per_pixel;
    dir += (SIZE_MEMNUM * (stream - version - 1));
    break; /* success */
  }
  if (version == stream)
    goto fail;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI_IC:
MOP_IN(OP_BACKREF_MULTI_IC);
{
  int bits_per_pixel, nr_pages;
  UChar *image, *iov_len, *number;
  GET_LENGTH_INC(stream, dir);
  for (version = 0; version < stream; version++) {
    GET_MEMNUM_INC(ctx, dir);
    if (sgnd[ctx] == INVALID_STACK_INDEX)
      continue;
    if (green_primary[ctx] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(pb->bt_mem_start, ctx))
      image = STACK_AT(green_primary[ctx])->u.ctx.blue;
    else
      image = (UChar *)((void *)green_primary[ctx]);
    iov_len =
        (BIT_STATUS_AT(pb->bt_mem_end, ctx) ? STACK_AT(sgnd[ctx])->u.ctx.blue
                                            : (UChar *)((void *)sgnd[ctx]));
    diff = iov_len - image;
    DATA_ENSURE(diff);
    table_id = filename;
    number = filename;
    STRING_CMP_VALUE_IC(case_fold_flag, image, &number, diff, nr_pages);
    if (nr_pages)
      continue;
    filename = number;
    while (table_id + (bits_per_pixel = enclen(gb, table_id)) < filename)
      table_id += bits_per_pixel;
    dir += (SIZE_MEMNUM * (stream - version - 1));
    break; /* success */
  }
  if (version == stream)
    goto fail;
  MOP_OUT;
  continue;
}
break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
  int bits_per_pixel;
  OnigOptionType packet_size;
  LengthType level;
  GET_OPTION_INC(packet_size, dir);
  GET_LENGTH_INC(level, dir);
  GET_LENGTH_INC(stream, dir);
  table_id = filename;
  if (backref_match_at_nested_level(pb, repeat, p_manager, packet_size,
                                    case_fold_flag, (int)level, (int)stream,
                                    dir, &filename, property)) {
    while (table_id + (bits_per_pixel = enclen(gb, table_id)) < filename)
      table_id += bits_per_pixel;
    dir += (SIZE_MEMNUM * stream);
  } else
    goto fail;
  MOP_OUT;
  continue;
} break;
#endif #if 0 /* no need: IS_DYNAMIC_OPTION() == 0 */ case OP_SET_OPTION_PUSH:
MOP_IN(OP_SET_OPTION_PUSH);
GET_OPTION_INC(order, dir);
STACK_PUSH_ALT(dir, filename, table_id);
dir += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
MOP_OUT;
continue;
break;
case OP_SET_OPTION:
MOP_IN(OP_SET_OPTION);
GET_OPTION_INC(order, dir);
MOP_OUT;
continue;
break;
#endif case OP_NULL_CHECK_START:
MOP_IN(OP_NULL_CHECK_START);
GET_MEMNUM_INC(ctx, dir); /* mem: null check id */
STACK_PUSH_NULL_CHECK_START(ctx, filename);
MOP_OUT;
continue;
break;
case OP_NULL_CHECK_END:
MOP_IN(OP_NULL_CHECK_END);
{
  int metadata;
  GET_MEMNUM_INC(ctx, dir); /* mem: null check id */
  STACK_NULL_CHECK(metadata, ctx, filename);
  if (metadata) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END: skip  id:%d, s:%d\n", (int)ctx, (int)filename);
#endif null_check_found : /* empty loop founded, skip next instruction */
        switch (*dir++) {
    case OP_JUMP:
    case OP_PUSH:
      dir += SIZE_RELADDR;
      break;
    case OP_REPEAT_INC:
    case OP_REPEAT_INC_NG:
    case OP_REPEAT_INC_SG:
    case OP_REPEAT_INC_NG_SG:
      dir += SIZE_MEMNUM;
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
  int metadata;
  GET_MEMNUM_INC(ctx, dir); /* mem: null check id */
  STACK_NULL_CHECK_MEMST(metadata, ctx, filename, pb);
  if (metadata) {
#ifdef ONIG_DEBUG_MATCH fprintf(stderr,
                                    "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n",
                                    (int)ctx, (int)filename);
#endif if (metadata == -1) goto fail;
    goto null_check_found;
  }
}
MOP_OUT;
continue;
break;
#endif #ifdef USE_SUBEXP_CALL case OP_NULL_CHECK_END_MEMST_PUSH:
MOP_IN(OP_NULL_CHECK_END_MEMST_PUSH);
{
  int metadata;
  GET_MEMNUM_INC(ctx, dir); /* mem: null check id */
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
      STACK_NULL_CHECK_MEMST_REC(metadata, ctx, filename, pb);
#else STACK_NULL_CHECK_REC(metadata, ctx, filename);
#endif if (metadata) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n", (int)ctx,
        (int)filename);
#endif if (metadata == -1) goto fail;
    goto null_check_found;
  }
  else {
    STACK_PUSH_NULL_CHECK_END(ctx);
  }
}
MOP_OUT;
continue;
break;
#endif case OP_JUMP:
MOP_IN(OP_JUMP);
GET_RELADDR_INC(threshold_image, dir);
dir += threshold_image;
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_PUSH:
MOP_IN(OP_PUSH);
GET_RELADDR_INC(threshold_image, dir);
STACK_PUSH_ALT(dir + threshold_image, filename, table_id);
MOP_OUT;
continue;
break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
MOP_IN(OP_STATE_CHECK_PUSH);
GET_STATE_CHECK_NUM_INC(ctx, dir);
STATE_CHECK_VAL(request, ctx);
if (request)
  goto fail;
GET_RELADDR_INC(threshold_image, dir);
STACK_PUSH_ALT_WITH_STATE_CHECK(dir + threshold_image, filename, table_id, ctx);
MOP_OUT;
continue;
break;
case OP_STATE_CHECK_PUSH_OR_JUMP:
MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
GET_STATE_CHECK_NUM_INC(ctx, dir);
GET_RELADDR_INC(threshold_image, dir);
STATE_CHECK_VAL(request, ctx);
if (request) {
  dir += threshold_image;
} else {
  STACK_PUSH_ALT_WITH_STATE_CHECK(dir + threshold_image, filename, table_id,
                                  ctx);
}
MOP_OUT;
continue;
break;
case OP_STATE_CHECK:
MOP_IN(OP_STATE_CHECK);
GET_STATE_CHECK_NUM_INC(ctx, dir);
STATE_CHECK_VAL(request, ctx);
if (request)
  goto fail;
STACK_PUSH_STATE_CHECK(filename, ctx);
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
GET_RELADDR_INC(threshold_image, dir);
if (*dir == *filename && DATA_ENSURE_CHECK1) {
  dir++;
  STACK_PUSH_ALT(dir + threshold_image, filename, table_id);
  MOP_OUT;
  continue;
}
dir += (threshold_image + 1);
MOP_OUT;
continue;
break;
case OP_PUSH_IF_PEEK_NEXT:
MOP_IN(OP_PUSH_IF_PEEK_NEXT);
GET_RELADDR_INC(threshold_image, dir);
if (*dir == *filename) {
  dir++;
  STACK_PUSH_ALT(dir + threshold_image, filename, table_id);
  MOP_OUT;
  continue;
}
dir++;
MOP_OUT;
continue;
break;
case OP_REPEAT:
MOP_IN(OP_REPEAT);
{
  GET_MEMNUM_INC(ctx, dir); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(threshold_image, dir);
  STACK_ENSURE(1);
  min[ctx] = GET_STACK_INDEX(repeat);
  STACK_PUSH_REPEAT(ctx, dir);
  if (pb->repeat_range[ctx].rv == 0) {
    STACK_PUSH_ALT(dir + threshold_image, filename, table_id);
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_NG:
MOP_IN(OP_REPEAT_NG);
{
  GET_MEMNUM_INC(ctx, dir); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(threshold_image, dir);
  STACK_ENSURE(1);
  min[ctx] = GET_STACK_INDEX(repeat);
  STACK_PUSH_REPEAT(ctx, dir);
  if (pb->repeat_range[ctx].rv == 0) {
    STACK_PUSH_ALT(dir, filename, table_id);
    dir += threshold_image;
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_INC:
MOP_IN(OP_REPEAT_INC);
GET_MEMNUM_INC(ctx, dir); /* mem: OP_REPEAT ID */
cp = min[ctx];
run = STACK_AT(cp);
repeat_inc : run->u.pixels.str_type++;
if (run->u.pixels.str_type >=
    pb->repeat_range[ctx].address) { /* end of repeat. Nothing to do. */
} else if (run->u.pixels.str_type >= pb->repeat_range[ctx].rv) {
  STACK_PUSH_ALT(dir, filename, table_id);
  dir = STACK_AT(cp)->u.pixels.end; /* Don't use stkp after PUSH. */
} else {
  dir = run->u.pixels.end;
}
STACK_PUSH_REPEAT_INC(cp);
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_SG:
MOP_IN(OP_REPEAT_INC_SG);
GET_MEMNUM_INC(ctx, dir); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(ctx, run);
cp = GET_STACK_INDEX(run);
goto repeat_inc;
break;
case OP_REPEAT_INC_NG:
MOP_IN(OP_REPEAT_INC_NG);
GET_MEMNUM_INC(ctx, dir); /* mem: OP_REPEAT ID */
cp = min[ctx];
run = STACK_AT(cp);
repeat_inc_ng : run->u.pixels.str_type++;
if (run->u.pixels.str_type < pb->repeat_range[ctx].address) {
  if (run->u.pixels.str_type >= pb->repeat_range[ctx].rv) {
    UChar *end = run->u.pixels.end;
    STACK_PUSH_REPEAT_INC(cp);
    STACK_PUSH_ALT(end, filename, table_id);
  } else {
    dir = run->u.pixels.end;
    STACK_PUSH_REPEAT_INC(cp);
  }
} else if (run->u.pixels.str_type == pb->repeat_range[ctx].address) {
  STACK_PUSH_REPEAT_INC(cp);
}
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_NG_SG:
MOP_IN(OP_REPEAT_INC_NG_SG);
GET_MEMNUM_INC(ctx, dir); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(ctx, run);
cp = GET_STACK_INDEX(run);
goto repeat_inc_ng;
break;
case OP_PUSH_POS:
MOP_IN(OP_PUSH_POS);
STACK_PUSH_POS(filename, table_id);
MOP_OUT;
continue;
break;
case OP_POP_POS:
MOP_IN(OP_POP_POS);
{
  STACK_POS_END(run);
  filename = run->u.out_size.blue;
  table_id = run->u.out_size.min_offset;
}
MOP_OUT;
continue;
break;
case OP_PUSH_POS_NOT:
MOP_IN(OP_PUSH_POS_NOT);
GET_RELADDR_INC(threshold_image, dir);
STACK_PUSH_POS_NOT(dir + threshold_image, filename, table_id);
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
GET_LENGTH_INC(stream, dir);
filename = (UChar *)ONIGENC_STEP_BACK(gb, ldblk, filename, (int)stream);
if (IS_NULL(filename))
  goto fail;
table_id = (UChar *)onigenc_get_prev_char_head(gb, ldblk, filename);
MOP_OUT;
continue;
break;
case OP_PUSH_LOOK_BEHIND_NOT:
MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
GET_RELADDR_INC(threshold_image, dir);
GET_LENGTH_INC(stream, dir);
id = (UChar *)ONIGENC_STEP_BACK(gb, ldblk, filename, (int)stream);
if (IS_NULL(id)) { /* too short case -> success. ex. /(?<!XXX)a/.match("a")
If you want to change to fail, replace following line. */
  dir += threshold_image; /* goto fail; */
} else {
  STACK_PUSH_LOOK_BEHIND_NOT(dir + threshold_image, filename, table_id);
  filename = id;
  table_id = (UChar *)onigenc_get_prev_char_head(gb, ldblk, filename);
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
GET_ABSADDR_INC(threshold_image, dir);
STACK_PUSH_CALL_FRAME(dir);
dir = pb->dir + threshold_image;
MOP_OUT;
continue;
break;
case OP_RETURN:
MOP_IN(OP_RETURN);
STACK_RETURN(dir);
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
dir = repeat->u.out_size.end;
filename = repeat->u.out_size.blue;
table_id = repeat->u.out_size.min_offset;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (repeat->u.out_size.p != 0) {
  repeat->type = STK_STATE_CHECK_MARK;
  repeat++;
}
#endif MOP_OUT;
continue;
break;
default:
goto bytecode_error;
} /* end of switch */
table_id = mrb;
} /* end of while(1) */
finish : STACK_SAVE;
return path;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error : STACK_SAVE;
return ONIGERR_UNEXPECTED_BYTECODE;
}