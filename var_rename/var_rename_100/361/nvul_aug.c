match_at(regex_t *scale, const UChar *sin_family, const UChar *prcvind,
         #ifdef USE_MATCH_RANGE_MUST_BE_INSIDE_OF_SPECIFIED_RANGE const UChar
             *right_range,
         #endif const UChar *types_size, UChar *properties, OnigMatchArg *ops) {
  static UChar FinishCode[] = {OP_FINISH};
  int green_primary, attr, try0, image_view, row;
  LengthType q, mod;
  MemNumType nibble;
  RelAddrType k;
  UChar *compact_pixels, *sample_size, *rows;
  int is_alloca;
  char *resp_buftype;
  OnigStackType *token, *vector, *infile;
  OnigStackType *param; /* used as any purpose. */
  OnigStackIndex channels;
  OnigStackIndex *pid;
  OnigStackIndex *unknown5, *avail_in;
#ifdef USE_COMBINATION_EXPLOSION_CHECK int scan;
  unsigned char *count = ops->count;
  int csum = scale->csum;
#endif UChar *request = scale->request;
  OnigOptionType option = scale->options;
  OnigEncoding encode = scale->enc;
  OnigCaseFoldType order =
      scale
          ->order; // n = reg->num_repeat + reg->num_mem * 2; row = scale ->
                   // stack_pop_level ; try0 = scale -> try0 ; STACK_INIT (
                   // INIT_MATCH_STACK_SIZE ) ; UPDATE_FOR_STACK_REALLOC ; for (
                   // green_primary = 1 ; green_primary <= try0 ; green_primary
                   // ++ ) { unknown5 [ green_primary ] = avail_in [
                   // green_primary ] = INVALID_STACK_INDEX ; } #ifdef
                   // ONIG_DEBUG_MATCH fprintf ( stderr , "match_at: str: %d,
                   // end: %d, start: %d, sprev: %d\n" , ( int ) sin_family , (
                   // int ) prcvind , ( int ) types_size , ( int ) properties )
                   // ; fprintf ( stderr , "size: %d, start offset: %d\n" , (
                   // int ) ( prcvind - sin_family ) , ( int ) ( types_size -
                   // sin_family ) ) ; #endif STACK_PUSH_ENSURED ( STK_ALT ,
                   // FinishCode ) ; /* bottom stack */ image_view =
                   // ONIG_MISMATCH ; compact_pixels = ( UChar * ) types_size ;
                   // while ( 1 ) { #ifdef ONIG_DEBUG_MATCH { UChar *
                   // sample_size , * expr , val [ 50 ] ; int mem ; fprintf (
                   // stderr , "%4d> \"" , ( int ) ( compact_pixels - sin_family
                   // ) ) ; expr = val ; for ( green_primary = 0 , sample_size =
                   // compact_pixels ; green_primary < 7 && sample_size <
                   // prcvind ; green_primary ++ ) { mem = enclen ( encode ,
                   // sample_size ) ; while ( mem -- > 0 ) * expr ++ = *
                   // sample_size ++ ; } if ( sample_size < prcvind ) { xmemcpy
                   // ( expr , "...\"" , 4 ) ; expr += 4 ; } else { xmemcpy (
                   // expr , "\"" , 1 ) ; expr += 1 ; } * expr = 0 ; fputs ( (
                   // char * ) val , stderr ) ; for ( green_primary = 0 ;
                   // green_primary < 20 - ( expr - val ) ; green_primary ++ )
                   // fputc ( ' ' , stderr ) ; onig_print_compiled_byte_code (
                   // stderr , request , NULL , encode ) ; fprintf ( stderr ,
                   // "\n" ) ; } #endif rows = compact_pixels ; switch ( *
                   // request ++ ) { case OP_END : MOP_IN ( OP_END ) ; attr =
                   // compact_pixels - types_size ; if ( attr > image_view ) {
                   // OnigRegion * runes ; #ifdef
                   // USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE if ( IS_FIND_LONGEST
                   // ( option ) ) { if ( attr > ops -> image_view ) { ops ->
                   // image_view = attr ; ops -> best_s = ( UChar * ) types_size
                   // ; } else goto end_best_len ; } #endif image_view = attr ;
                   // runes = ops -> runes ; if ( runes ) { #ifdef
                   // USE_POSIX_API_REGION_OPTION if ( IS_POSIX_REGION ( ops ->
                   // options ) ) { posix_regmatch_t * opacity = (
                   // posix_regmatch_t * ) runes ; opacity [ 0 ] . len =
                   // types_size - sin_family ; opacity [ 0 ] . rm_eo =
                   // compact_pixels - sin_family ; for ( green_primary = 1 ;
                   // green_primary <= try0 ; green_primary ++ ) { if ( avail_in
                   // [ green_primary ] != INVALID_STACK_INDEX ) { if (
                   // BIT_STATUS_AT ( scale -> bt_mem_start , green_primary ) )
                   // opacity [ green_primary ] . len = STACK_AT ( unknown5 [
                   // green_primary ] ) -> u . nibble . next_out - sin_family ;
                   // else opacity [ green_primary ] . len = ( UChar * ) ( (
                   // void * ) ( unknown5 [ green_primary ] ) ) - sin_family ;
                   // opacity [ green_primary ] . rm_eo = ( BIT_STATUS_AT (
                   // scale -> bt_mem_end , green_primary ) ? STACK_AT (
                   // avail_in [ green_primary ] ) -> u . nibble . next_out : (
                   // UChar * ) ( ( void * ) avail_in [ green_primary ] ) ) -
                   // sin_family ; } else { opacity [ green_primary ] . len =
                   // opacity [ green_primary ] . rm_eo = ONIG_REGION_NOTPOS ; }
                   // } } else { #endif /* USE_POSIX_API_REGION_OPTION */ runes
                   // -> beg [ 0 ] = types_size - sin_family ; runes -> prcvind
                   // [ 0 ] = compact_pixels - sin_family ; for ( green_primary
                   // = 1 ; green_primary <= try0 ; green_primary ++ ) { if (
                   // avail_in [ green_primary ] != INVALID_STACK_INDEX ) { if (
                   // BIT_STATUS_AT ( scale -> bt_mem_start , green_primary ) )
                   // runes -> beg [ green_primary ] = STACK_AT ( unknown5 [
                   // green_primary ] ) -> u . nibble . next_out - sin_family ;
                   // else runes -> beg [ green_primary ] = ( UChar * ) ( ( void
                   // * ) unknown5 [ green_primary ] ) - sin_family ; runes ->
                   // prcvind [ green_primary ] = ( BIT_STATUS_AT ( scale ->
                   // bt_mem_end , green_primary ) ? STACK_AT ( avail_in [
                   // green_primary ] ) -> u . nibble . next_out : ( UChar * ) (
                   // ( void * ) avail_in [ green_primary ] ) ) - sin_family ; }
                   // else { runes -> beg [ green_primary ] = runes -> prcvind [
                   // green_primary ] = ONIG_REGION_NOTPOS ; } } #ifdef
                   // USE_CAPTURE_HISTORY if ( scale -> capture_history != 0 ) {
                   // int reg ; OnigCaptureTreeNode * pixels ; if ( IS_NULL (
                   // runes -> history_root ) ) { runes -> history_root = pixels
                   // = history_node_new ( ) ; CHECK_NULL_RETURN_MEMERR ( pixels
                   // ) ; } else { pixels = runes -> history_root ;
                   // history_tree_clear ( pixels ) ; } pixels -> group = 0 ;
                   // pixels -> beg = types_size - sin_family ; pixels ->
                   // prcvind = compact_pixels - sin_family ; param = token ;
                   // reg = make_capture_history_tree ( runes -> history_root ,
                   // & param , vector , ( UChar * ) sin_family , scale ) ; if (
                   // reg < 0 ) { image_view = reg ; /* error code */ goto
                   // finish ; } } #endif /* USE_CAPTURE_HISTORY */ #ifdef
                   // USE_POSIX_API_REGION_OPTION  } /* else IS_POSIX_REGION()
                   // */ #endif } /* if (region) */ } /* n > best_len */ #ifdef
                   // USE_FIND_LONGEST_SEARCH_ALL_OF_RANGE end_best_len : #endif
                   // MOP_OUT ; if ( IS_FIND_CONDITION ( option ) ) { if (
                   // IS_FIND_NOT_EMPTY ( option ) && compact_pixels ==
                   // types_size ) { image_view = ONIG_MISMATCH ; goto fail ; /*
                   // for retry */ } if ( IS_FIND_LONGEST ( option ) &&
                   // DATA_ENSURE_CHECK1 ) { goto fail ; /* for retry */ } } /*
                   // default behavior: return first-matching result. */ goto
                   // finish ; break ; case OP_EXACT1 : MOP_IN ( OP_EXACT1 ) ;
                   // DATA_ENSURE ( 1 ) ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; MOP_OUT ;
                   // break ; case OP_EXACT1_IC : MOP_IN ( OP_EXACT1_IC ) ; {
                   // int mem ; UChar * sample_size , mr [
                   // ONIGENC_MBC_CASE_FOLD_MAXLEN ] ; DATA_ENSURE ( 1 ) ; mem =
                   // ONIGENC_MBC_CASE_FOLD ( encode , /*
                   // DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */ order , &
                   // compact_pixels , prcvind , mr ) ; DATA_ENSURE ( 0 ) ;
                   // sample_size = mr ; while ( mem -- > 0 ) { if ( * request
                   // != * sample_size ) { goto fail ; } request ++ ;
                   // sample_size ++ ; } } MOP_OUT ; break ; case OP_EXACT2 :
                   // MOP_IN ( OP_EXACT2 ) ; DATA_ENSURE ( 2 ) ; if ( * request
                   // != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; properties = compact_pixels ; request ++ ;
                   // compact_pixels ++ ; MOP_OUT ; continue ; break ; case
                   // OP_EXACT3 : MOP_IN ( OP_EXACT3 ) ; DATA_ENSURE ( 3 ) ; if
                   // ( * request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; if ( *
                   // request != * compact_pixels ) goto fail ; properties =
                   // compact_pixels ; request ++ ; compact_pixels ++ ; MOP_OUT
                   // ; continue ; break ; case OP_EXACT4 : MOP_IN ( OP_EXACT4 )
                   // ; DATA_ENSURE ( 4 ) ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; if ( *
                   // request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; if ( *
                   // request != * compact_pixels ) goto fail ; properties =
                   // compact_pixels ; request ++ ; compact_pixels ++ ; MOP_OUT
                   // ; continue ; break ; case OP_EXACT5 : MOP_IN ( OP_EXACT5 )
                   // ; DATA_ENSURE ( 5 ) ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; if ( *
                   // request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; if ( *
                   // request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; properties = compact_pixels ; request ++ ;
                   // compact_pixels ++ ; MOP_OUT ; continue ; break ; case
                   // OP_EXACTN : MOP_IN ( OP_EXACTN ) ; GET_LENGTH_INC ( q ,
                   // request ) ; DATA_ENSURE ( q ) ; while ( q -- > 0 ) { if (
                   // * request ++ != * compact_pixels ++ ) goto fail ; }
                   // properties = compact_pixels - 1 ; MOP_OUT ; continue ;
                   // break ; case OP_EXACTN_IC : MOP_IN ( OP_EXACTN_IC ) ; {
                   // int mem ; UChar * sample_size , * sbuf , mr [
                   // ONIGENC_MBC_CASE_FOLD_MAXLEN ] ; GET_LENGTH_INC ( q ,
                   // request ) ; sbuf = request + q ; while ( request < sbuf )
                   // { properties = compact_pixels ; DATA_ENSURE ( 1 ) ; mem =
                   // ONIGENC_MBC_CASE_FOLD ( encode , /*
                   // DISABLE_CASE_FOLD_MULTI_CHAR(case_fold_flag), */ order , &
                   // compact_pixels , prcvind , mr ) ; DATA_ENSURE ( 0 ) ;
                   // sample_size = mr ; while ( mem -- > 0 ) { if ( * request
                   // != * sample_size ) goto fail ; request ++ ; sample_size ++
                   // ; } } } MOP_OUT ; continue ; break ; case OP_EXACTMB2N1 :
                   // MOP_IN ( OP_EXACTMB2N1 ) ; DATA_ENSURE ( 2 ) ; if ( *
                   // request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; MOP_OUT ;
                   // break ; case OP_EXACTMB2N2 : MOP_IN ( OP_EXACTMB2N2 ) ;
                   // DATA_ENSURE ( 4 ) ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; if ( *
                   // request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; properties = compact_pixels ; if ( *
                   // request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; MOP_OUT ;
                   // continue ; break ; case OP_EXACTMB2N3 : MOP_IN (
                   // OP_EXACTMB2N3 ) ; DATA_ENSURE ( 6 ) ; if ( * request != *
                   // compact_pixels ) goto fail ; request ++ ; compact_pixels
                   // ++ ; if ( * request != * compact_pixels ) goto fail ;
                   // request ++ ; compact_pixels ++ ; if ( * request != *
                   // compact_pixels ) goto fail ; request ++ ; compact_pixels
                   // ++ ; if ( * request != * compact_pixels ) goto fail ;
                   // request ++ ; compact_pixels ++ ; properties =
                   // compact_pixels ; if ( * request != * compact_pixels ) goto
                   // fail ; request ++ ; compact_pixels ++ ; if ( * request !=
                   // * compact_pixels ) goto fail ; request ++ ; compact_pixels
                   // ++ ; MOP_OUT ; continue ; break ; case OP_EXACTMB2N :
                   // MOP_IN ( OP_EXACTMB2N ) ; GET_LENGTH_INC ( q , request ) ;
                   // DATA_ENSURE ( q * 2 ) ; while ( q -- > 0 ) { if ( *
                   // request != * compact_pixels ) goto fail ; request ++ ;
                   // compact_pixels ++ ; if ( * request != * compact_pixels )
                   // goto fail ; request ++ ; compact_pixels ++ ; } properties
                   // = compact_pixels - 2 ; MOP_OUT ; continue ; break ; case
                   // OP_EXACTMB3N : MOP_IN ( OP_EXACTMB3N ) ; GET_LENGTH_INC (
                   // q , request ) ; DATA_ENSURE ( q * 3 ) ; while ( q -- > 0 )
                   // { if ( * request != * compact_pixels ) goto fail ; request
                   // ++ ; compact_pixels ++ ; if ( * request != *
                   // compact_pixels ) goto fail ; request ++ ; compact_pixels
                   // ++ ; if ( * request != * compact_pixels ) goto fail ;
                   // request ++ ; compact_pixels ++ ; } properties =
                   // compact_pixels - 3 ; MOP_OUT ; continue ; break ; case
                   // OP_EXACTMBN : MOP_IN ( OP_EXACTMBN ) ; GET_LENGTH_INC ( q
                   // , request ) ; /* mb-len */ GET_LENGTH_INC ( mod , request
                   // ) ; /* string len */ mod *= q ; DATA_ENSURE ( mod ) ;
                   // while ( mod -- > 0 ) { if ( * request != * compact_pixels
                   // ) goto fail ; request ++ ; compact_pixels ++ ; }
                   // properties = compact_pixels - q ; MOP_OUT ; continue ;
                   // break ; case OP_CCLASS : MOP_IN ( OP_CCLASS ) ;
                   // DATA_ENSURE ( 1 ) ; if ( BITSET_AT ( ( ( BitSetRef )
                   // request ) , * compact_pixels ) == 0 ) goto fail ; request
                   // += SIZE_BITSET ; compact_pixels += enclen ( encode ,
                   // compact_pixels ) ; /* OP_CCLASS can match mb-code. \D, \S
                   // */ MOP_OUT ; break ; case OP_CCLASS_MB : MOP_IN (
                   // OP_CCLASS_MB ) ; if ( ! ONIGENC_IS_MBC_HEAD ( encode ,
                   // compact_pixels ) ) goto fail ; cclass_mb : GET_LENGTH_INC
                   // ( q , request ) ; { OnigCodePoint shift ; UChar * opcode ;
                   // int owner ; DATA_ENSURE ( 1 ) ; owner = enclen ( encode ,
                   // compact_pixels ) ; DATA_ENSURE ( owner ) ; opcode =
                   // compact_pixels ; compact_pixels += owner ; shift =
                   // ONIGENC_MBC_TO_CODE ( encode , opcode , compact_pixels ) ;
                   // #ifdef PLATFORM_UNALIGNED_WORD_ACCESS if ( !
                   // onig_is_in_code_range ( request , shift ) ) goto fail ;
                   // #else sample_size = request ; ALIGNMENT_RIGHT (
                   // sample_size ) ; if ( ! onig_is_in_code_range ( sample_size
                   // , shift ) ) goto fail ; #endif } request += q ; MOP_OUT ;
                   // break ; case OP_CCLASS_MIX : MOP_IN ( OP_CCLASS_MIX ) ;
                   // DATA_ENSURE ( 1 ) ; if ( ONIGENC_IS_MBC_HEAD ( encode ,
                   // compact_pixels ) ) { request += SIZE_BITSET ; goto
                   // cclass_mb ; } else { if ( BITSET_AT ( ( ( BitSetRef )
                   // request ) , * compact_pixels ) == 0 ) goto fail ; request
                   // += SIZE_BITSET ; GET_LENGTH_INC ( q , request ) ; request
                   // += q ; compact_pixels ++ ; } MOP_OUT ; break ; case
                   // OP_CCLASS_NOT : MOP_IN ( OP_CCLASS_NOT ) ; DATA_ENSURE ( 1
                   // ) ; if ( BITSET_AT ( ( ( BitSetRef ) request ) , *
                   // compact_pixels ) != 0 ) goto fail ; request += SIZE_BITSET
                   // ; compact_pixels += enclen ( encode , compact_pixels ) ;
                   // MOP_OUT ; break ; case OP_CCLASS_MB_NOT : MOP_IN (
                   // OP_CCLASS_MB_NOT ) ; DATA_ENSURE ( 1 ) ; if ( !
                   // ONIGENC_IS_MBC_HEAD ( encode , compact_pixels ) ) {
                   // compact_pixels ++ ; GET_LENGTH_INC ( q , request ) ;
                   // request += q ; goto cc_mb_not_success ; } cclass_mb_not :
                   // GET_LENGTH_INC ( q , request ) ; { OnigCodePoint shift ;
                   // UChar * opcode ; int owner = enclen ( encode ,
                   // compact_pixels ) ; if ( ! DATA_ENSURE_CHECK ( owner ) ) {
                   // DATA_ENSURE ( 1 ) ; compact_pixels = ( UChar * ) prcvind ;
                   // request += q ; goto cc_mb_not_success ; } opcode =
                   // compact_pixels ; compact_pixels += owner ; shift =
                   // ONIGENC_MBC_TO_CODE ( encode , opcode , compact_pixels ) ;
                   // #ifdef PLATFORM_UNALIGNED_WORD_ACCESS if (
                   // onig_is_in_code_range ( request , shift ) ) goto fail ;
                   // #else sample_size = request ; ALIGNMENT_RIGHT (
                   // sample_size ) ; if ( onig_is_in_code_range ( sample_size ,
                   // shift ) ) goto fail ; #endif } request += q ;
                   // cc_mb_not_success : MOP_OUT ; break ; case
                   // OP_CCLASS_MIX_NOT : MOP_IN ( OP_CCLASS_MIX_NOT ) ;
                   // DATA_ENSURE ( 1 ) ; if ( ONIGENC_IS_MBC_HEAD ( encode ,
                   // compact_pixels ) ) { request += SIZE_BITSET ; goto
                   // cclass_mb_not ; } else { if ( BITSET_AT ( ( ( BitSetRef )
                   // request ) , * compact_pixels ) != 0 ) goto fail ; request
                   // += SIZE_BITSET ; GET_LENGTH_INC ( q , request ) ; request
                   // += q ; compact_pixels ++ ; } MOP_OUT ; break ; case
                   // OP_CCLASS_NODE : MOP_IN ( OP_CCLASS_NODE ) ; {
                   // OnigCodePoint shift ; void * pixels ; int owner ; UChar *
                   // opcode ; DATA_ENSURE ( 1 ) ; GET_POINTER_INC ( pixels ,
                   // request ) ; owner = enclen ( encode , compact_pixels ) ;
                   // opcode = compact_pixels ; compact_pixels += owner ;
                   // DATA_ENSURE ( 0 ) ; shift = ONIGENC_MBC_TO_CODE ( encode ,
                   // opcode , compact_pixels ) ; if ( onig_is_code_in_cc_len (
                   // owner , shift , pixels ) == 0 ) goto fail ; } MOP_OUT ;
                   // break ; case OP_ANYCHAR : MOP_IN ( OP_ANYCHAR ) ;
                   // DATA_ENSURE ( 1 ) ; attr = enclen ( encode ,
                   // compact_pixels ) ; DATA_ENSURE ( attr ) ; if (
                   // ONIGENC_IS_MBC_NEWLINE ( encode , compact_pixels , prcvind
                   // ) ) goto fail ; compact_pixels += attr ; MOP_OUT ; break ;
                   // case OP_ANYCHAR_ML : MOP_IN ( OP_ANYCHAR_ML ) ;
                   // DATA_ENSURE ( 1 ) ; attr = enclen ( encode ,
                   // compact_pixels ) ; DATA_ENSURE ( attr ) ; compact_pixels
                   // += attr ; MOP_OUT ; break ; case OP_ANYCHAR_STAR : MOP_IN
                   // ( OP_ANYCHAR_STAR ) ; while ( DATA_ENSURE_CHECK1 ) {
                   // STACK_PUSH_ALT ( request , compact_pixels , properties ) ;
                   // attr = enclen ( encode , compact_pixels ) ; DATA_ENSURE (
                   // attr ) ; if ( ONIGENC_IS_MBC_NEWLINE ( encode ,
                   // compact_pixels , prcvind ) ) goto fail ; properties =
                   // compact_pixels ; compact_pixels += attr ; } MOP_OUT ;
                   // break ; case OP_ANYCHAR_ML_STAR : MOP_IN (
                   // OP_ANYCHAR_ML_STAR ) ; while ( DATA_ENSURE_CHECK1 ) {
                   // STACK_PUSH_ALT ( request , compact_pixels , properties ) ;
                   // attr = enclen ( encode , compact_pixels ) ; if ( attr > 1
                   // ) { DATA_ENSURE ( attr ) ; properties = compact_pixels ;
                   // compact_pixels += attr ; } else { properties =
                   // compact_pixels ; compact_pixels ++ ; } } MOP_OUT ; break ;
                   // case OP_ANYCHAR_STAR_PEEK_NEXT : MOP_IN (
                   // OP_ANYCHAR_STAR_PEEK_NEXT ) ; while ( DATA_ENSURE_CHECK1 )
                   // { if ( * request == * compact_pixels ) { STACK_PUSH_ALT (
                   // request + 1 , compact_pixels , properties ) ; } attr =
                   // enclen ( encode , compact_pixels ) ; DATA_ENSURE ( attr )
                   // ; if ( ONIGENC_IS_MBC_NEWLINE ( encode , compact_pixels ,
                   // prcvind ) ) goto fail ; properties = compact_pixels ;
                   // compact_pixels += attr ; } request ++ ; MOP_OUT ; break ;
                   // case OP_ANYCHAR_ML_STAR_PEEK_NEXT : MOP_IN (
                   // OP_ANYCHAR_ML_STAR_PEEK_NEXT ) ; while (
                   // DATA_ENSURE_CHECK1 ) { if ( * request == * compact_pixels
                   // ) { STACK_PUSH_ALT ( request + 1 , compact_pixels ,
                   // properties ) ; } attr = enclen ( encode , compact_pixels )
                   // ; if ( attr > 1 ) { DATA_ENSURE ( attr ) ; properties =
                   // compact_pixels ; compact_pixels += attr ; } else {
                   // properties = compact_pixels ; compact_pixels ++ ; } }
                   // request ++ ; MOP_OUT ; break ; #ifdef
                   // USE_COMBINATION_EXPLOSION_CHECK case
                   // OP_STATE_CHECK_ANYCHAR_STAR : MOP_IN (
                   // OP_STATE_CHECK_ANYCHAR_STAR ) ; GET_STATE_CHECK_NUM_INC (
                   // nibble , request ) ; while ( DATA_ENSURE_CHECK1 ) {
                   // STATE_CHECK_VAL ( scan , nibble ) ; if ( scan ) goto fail
                   // ; STACK_PUSH_ALT_WITH_STATE_CHECK ( request ,
                   // compact_pixels , properties , nibble ) ; attr = enclen (
                   // encode , compact_pixels ) ; DATA_ENSURE ( attr ) ; if (
                   // ONIGENC_IS_MBC_NEWLINE ( encode , compact_pixels , prcvind
                   // ) ) goto fail ; properties = compact_pixels ;
                   // compact_pixels += attr ; } MOP_OUT ; break ; case
                   // OP_STATE_CHECK_ANYCHAR_ML_STAR : MOP_IN (
                   // OP_STATE_CHECK_ANYCHAR_ML_STAR ) ; GET_STATE_CHECK_NUM_INC
                   // ( nibble , request ) ; while ( DATA_ENSURE_CHECK1 ) {
                   // STATE_CHECK_VAL ( scan , nibble ) ; if ( scan ) goto fail
                   // ; STACK_PUSH_ALT_WITH_STATE_CHECK ( request ,
                   // compact_pixels , properties , nibble ) ; attr = enclen (
                   // encode , compact_pixels ) ; if ( attr > 1 ) { DATA_ENSURE
                   // ( attr ) ; properties = compact_pixels ; compact_pixels +=
                   // attr ; } else { properties = compact_pixels ;
                   // compact_pixels ++ ; } } MOP_OUT ; break ; #endif /*
                   // USE_COMBINATION_EXPLOSION_CHECK */ case OP_WORD : MOP_IN (
                   // OP_WORD ) ; DATA_ENSURE ( 1 ) ; if ( ! ONIGENC_IS_MBC_WORD
                   // ( encode , compact_pixels , prcvind ) ) goto fail ;
                   // compact_pixels += enclen ( encode , compact_pixels ) ;
                   // MOP_OUT ; break ; case OP_NOT_WORD : MOP_IN ( OP_NOT_WORD
                   // ) ; DATA_ENSURE ( 1 ) ; if ( ONIGENC_IS_MBC_WORD ( encode
                   // , compact_pixels , prcvind ) ) goto fail ; compact_pixels
                   // += enclen ( encode , compact_pixels ) ; MOP_OUT ; break ;
                   // case OP_WORD_BOUND : MOP_IN ( OP_WORD_BOUND ) ; if (
                   // ON_STR_BEGIN ( compact_pixels ) ) { DATA_ENSURE ( 1 ) ; if
                   // ( ! ONIGENC_IS_MBC_WORD ( encode , compact_pixels ,
                   // prcvind ) ) goto fail ; } else if ( ON_STR_END (
                   // compact_pixels ) ) { if ( ! ONIGENC_IS_MBC_WORD ( encode ,
                   // properties , prcvind ) ) goto fail ; } else { if (
                   // ONIGENC_IS_MBC_WORD ( encode , compact_pixels , prcvind )
                   // == ONIGENC_IS_MBC_WORD ( encode , properties , prcvind ) )
                   // goto fail ; } MOP_OUT ; continue ; break ; case
                   // OP_NOT_WORD_BOUND : MOP_IN ( OP_NOT_WORD_BOUND ) ; if (
                   // ON_STR_BEGIN ( compact_pixels ) ) { if (
                   // DATA_ENSURE_CHECK1 && ONIGENC_IS_MBC_WORD ( encode ,
                   // compact_pixels , prcvind ) ) goto fail ; } else if (
                   // ON_STR_END ( compact_pixels ) ) { if ( ONIGENC_IS_MBC_WORD
                   // ( encode , properties , prcvind ) ) goto fail ; } else {
                   // if ( ONIGENC_IS_MBC_WORD ( encode , compact_pixels ,
                   // prcvind ) != ONIGENC_IS_MBC_WORD ( encode , properties ,
                   // prcvind ) ) goto fail ; } MOP_OUT ; continue ; break ;
                   // #ifdef USE_WORD_BEGIN_END case OP_WORD_BEGIN : MOP_IN (
                   // OP_WORD_BEGIN ) ; if ( DATA_ENSURE_CHECK1 &&
                   // ONIGENC_IS_MBC_WORD ( encode , compact_pixels , prcvind )
                   // ) { if ( ON_STR_BEGIN ( compact_pixels ) || !
                   // ONIGENC_IS_MBC_WORD ( encode , properties , prcvind ) ) {
                   // MOP_OUT ; continue ; } } goto fail ; break ; case
                   // OP_WORD_END : MOP_IN ( OP_WORD_END ) ; if ( ! ON_STR_BEGIN
                   // ( compact_pixels ) && ONIGENC_IS_MBC_WORD ( encode ,
                   // properties , prcvind ) ) { if ( ON_STR_END (
                   // compact_pixels ) || ! ONIGENC_IS_MBC_WORD ( encode ,
                   // compact_pixels , prcvind ) ) { MOP_OUT ; continue ; } }
                   // goto fail ; break ; #endif case OP_BEGIN_BUF : MOP_IN (
                   // OP_BEGIN_BUF ) ; if ( ! ON_STR_BEGIN ( compact_pixels ) )
                   // goto fail ; MOP_OUT ; continue ; break ; case OP_END_BUF :
                   // MOP_IN ( OP_END_BUF ) ; if ( ! ON_STR_END ( compact_pixels
                   // ) ) goto fail ; MOP_OUT ; continue ; break ; case
                   // OP_BEGIN_LINE : MOP_IN ( OP_BEGIN_LINE ) ; if (
                   // ON_STR_BEGIN ( compact_pixels ) ) { if ( IS_NOTBOL ( ops
                   // -> options ) ) goto fail ; MOP_OUT ; continue ; } else if
                   // ( ONIGENC_IS_MBC_NEWLINE ( encode , properties , prcvind )
                   // && ! ON_STR_END ( compact_pixels ) ) { MOP_OUT ; continue
                   // ; } goto fail ; break ; case OP_END_LINE : MOP_IN (
                   // OP_END_LINE ) ; if ( ON_STR_END ( compact_pixels ) ) {
                   // #ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
                   // IS_EMPTY_STR || ! ONIGENC_IS_MBC_NEWLINE ( encode ,
                   // properties , prcvind ) ) { #endif if ( IS_NOTEOL ( ops ->
                   // options ) ) goto fail ; MOP_OUT ; continue ; #ifndef
                   // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE } #endif }
                   // else if ( ONIGENC_IS_MBC_NEWLINE ( encode , compact_pixels
                   // , prcvind ) ) { MOP_OUT ; continue ; } #ifdef
                   // USE_CRNL_AS_LINE_TERMINATOR else if ( ONIGENC_IS_MBC_CRNL
                   // ( encode , compact_pixels , prcvind ) ) { MOP_OUT ;
                   // continue ; } #endif goto fail ; break ; case
                   // OP_SEMI_END_BUF : MOP_IN ( OP_SEMI_END_BUF ) ; if (
                   // ON_STR_END ( compact_pixels ) ) { #ifndef
                   // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE if (
                   // IS_EMPTY_STR || ! ONIGENC_IS_MBC_NEWLINE ( encode ,
                   // properties , prcvind ) ) { #endif if ( IS_NOTEOL ( ops ->
                   // options ) ) goto fail ; MOP_OUT ; continue ; #ifndef
                   // USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE } #endif }
                   // else if ( ONIGENC_IS_MBC_NEWLINE ( encode , compact_pixels
                   // , prcvind ) && ON_STR_END ( compact_pixels + enclen (
                   // encode , compact_pixels ) ) ) { MOP_OUT ; continue ; }
                   // #ifdef USE_CRNL_AS_LINE_TERMINATOR else if (
                   // ONIGENC_IS_MBC_CRNL ( encode , compact_pixels , prcvind )
                   // ) { UChar * opcode = compact_pixels + enclen ( encode ,
                   // compact_pixels ) ; opcode += enclen ( encode , opcode ) ;
                   // if ( ON_STR_END ( opcode ) ) { MOP_OUT ; continue ; } }
                   // #endif goto fail ; break ; case OP_BEGIN_POSITION : MOP_IN
                   // ( OP_BEGIN_POSITION ) ; if ( compact_pixels != ops ->
                   // start ) goto fail ; MOP_OUT ; continue ; break ; case
                   // OP_MEMORY_START_PUSH : MOP_IN ( OP_MEMORY_START_PUSH ) ;
                   // GET_MEMNUM_INC ( nibble , request ) ; STACK_PUSH_MEM_START
                   // ( nibble , compact_pixels ) ; MOP_OUT ; continue ; break ;
                   // case OP_MEMORY_START : MOP_IN ( OP_MEMORY_START ) ;
                   // GET_MEMNUM_INC ( nibble , request ) ; unknown5 [ nibble ]
                   // = ( OnigStackIndex ) ( ( void * ) compact_pixels ) ;
                   // MOP_OUT ; continue ; break ; case OP_MEMORY_END_PUSH :
                   // MOP_IN ( OP_MEMORY_END_PUSH ) ; GET_MEMNUM_INC ( nibble ,
                   // request ) ; STACK_PUSH_MEM_END ( nibble , compact_pixels )
                   // ; MOP_OUT ; continue ; break ; case OP_MEMORY_END : MOP_IN
                   // ( OP_MEMORY_END ) ; GET_MEMNUM_INC ( nibble , request ) ;
                   // avail_in [ nibble ] = ( OnigStackIndex ) ( ( void * )
                   // compact_pixels ) ; MOP_OUT ; continue ; break ; #ifdef
                   // USE_SUBEXP_CALL case OP_MEMORY_END_PUSH_REC : MOP_IN (
                   // OP_MEMORY_END_PUSH_REC ) ; GET_MEMNUM_INC ( nibble ,
                   // request ) ; STACK_GET_MEM_START ( nibble , param ) ; /*
                   // should be before push mem-end. */ STACK_PUSH_MEM_END (
                   // nibble , compact_pixels ) ; unknown5 [ nibble ] =
                   // GET_STACK_INDEX ( param ) ; MOP_OUT ; continue ; break ;
                   // case OP_MEMORY_END_REC : MOP_IN ( OP_MEMORY_END_REC ) ;
                   // GET_MEMNUM_INC ( nibble , request ) ; avail_in [ nibble ]
                   // = ( OnigStackIndex ) ( ( void * ) compact_pixels ) ;
                   // STACK_GET_MEM_START ( nibble , param ) ; if (
                   // BIT_STATUS_AT ( scale -> bt_mem_start , nibble ) )
                   // unknown5 [ nibble ] = GET_STACK_INDEX ( param ) ; else
                   // unknown5 [ nibble ] = ( OnigStackIndex ) ( ( void * )
                   // param -> u . nibble . next_out ) ; STACK_PUSH_MEM_END_MARK
                   // ( nibble ) ; MOP_OUT ; continue ; break ; #endif case
                   // OP_BACKREF1 : MOP_IN ( OP_BACKREF1 ) ; nibble = 1 ; goto
                   // backref ; break ; case OP_BACKREF2 : MOP_IN ( OP_BACKREF2
                   // ) ; nibble = 2 ; goto backref ; break ; case OP_BACKREFN :
                   // MOP_IN ( OP_BACKREFN ) ; GET_MEMNUM_INC ( nibble , request
                   // ) ; backref : { int mem ; UChar * opt , * e ; /* if you
                   // want to remove following line,
  you should check in parse and compile time.* / if (nibble > try0) goto fail;
  if (avail_in[nibble] == INVALID_STACK_INDEX)
    goto fail;
  if (unknown5[nibble] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(scale->bt_mem_start, nibble))
    opt = STACK_AT(unknown5[nibble])->u.nibble.next_out;
  else
    opt = (UChar *)((void *)unknown5[nibble]);
  e = (BIT_STATUS_AT(scale->bt_mem_end, nibble)
           ? STACK_AT(avail_in[nibble])->u.nibble.next_out
           : (UChar *)((void *)avail_in[nibble]));
  attr = e - opt;
  DATA_ENSURE(attr);
  properties = compact_pixels;
  STRING_CMP(opt, compact_pixels, attr);
  while (properties + (mem = enclen(encode, properties)) < compact_pixels)
    properties += mem;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREFN_IC:
MOP_IN(OP_BACKREFN_IC);
GET_MEMNUM_INC(nibble, request);
{
  int mem;
  UChar *opt, *e; /* if you want to remove following line,
you should check in parse and compile time. */
  if (nibble > try0)
    goto fail;
  if (avail_in[nibble] == INVALID_STACK_INDEX)
    goto fail;
  if (unknown5[nibble] == INVALID_STACK_INDEX)
    goto fail;
  if (BIT_STATUS_AT(scale->bt_mem_start, nibble))
    opt = STACK_AT(unknown5[nibble])->u.nibble.next_out;
  else
    opt = (UChar *)((void *)unknown5[nibble]);
  e = (BIT_STATUS_AT(scale->bt_mem_end, nibble)
           ? STACK_AT(avail_in[nibble])->u.nibble.next_out
           : (UChar *)((void *)avail_in[nibble]));
  attr = e - opt;
  DATA_ENSURE(attr);
  properties = compact_pixels;
  STRING_CMP_IC(order, opt, &compact_pixels, attr);
  while (properties + (mem = enclen(encode, properties)) < compact_pixels)
    properties += mem;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI:
MOP_IN(OP_BACKREF_MULTI);
{
  int mem, regs;
  UChar *opt, *e, *success;
  GET_LENGTH_INC(q, request);
  for (green_primary = 0; green_primary < q; green_primary++) {
    GET_MEMNUM_INC(nibble, request);
    if (avail_in[nibble] == INVALID_STACK_INDEX)
      continue;
    if (unknown5[nibble] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(scale->bt_mem_start, nibble))
      opt = STACK_AT(unknown5[nibble])->u.nibble.next_out;
    else
      opt = (UChar *)((void *)unknown5[nibble]);
    e = (BIT_STATUS_AT(scale->bt_mem_end, nibble)
             ? STACK_AT(avail_in[nibble])->u.nibble.next_out
             : (UChar *)((void *)avail_in[nibble]));
    attr = e - opt;
    DATA_ENSURE(attr);
    properties = compact_pixels;
    success = compact_pixels;
    STRING_CMP_VALUE(opt, success, attr, regs);
    if (regs)
      continue;
    compact_pixels = success;
    while (properties + (mem = enclen(encode, properties)) < compact_pixels)
      properties += mem;
    request += (SIZE_MEMNUM * (q - green_primary - 1));
    break; /* success */
  }
  if (green_primary == q)
    goto fail;
  MOP_OUT;
  continue;
}
break;
case OP_BACKREF_MULTI_IC:
MOP_IN(OP_BACKREF_MULTI_IC);
{
  int mem, regs;
  UChar *opt, *e, *success;
  GET_LENGTH_INC(q, request);
  for (green_primary = 0; green_primary < q; green_primary++) {
    GET_MEMNUM_INC(nibble, request);
    if (avail_in[nibble] == INVALID_STACK_INDEX)
      continue;
    if (unknown5[nibble] == INVALID_STACK_INDEX)
      continue;
    if (BIT_STATUS_AT(scale->bt_mem_start, nibble))
      opt = STACK_AT(unknown5[nibble])->u.nibble.next_out;
    else
      opt = (UChar *)((void *)unknown5[nibble]);
    e = (BIT_STATUS_AT(scale->bt_mem_end, nibble)
             ? STACK_AT(avail_in[nibble])->u.nibble.next_out
             : (UChar *)((void *)avail_in[nibble]));
    attr = e - opt;
    DATA_ENSURE(attr);
    properties = compact_pixels;
    success = compact_pixels;
    STRING_CMP_VALUE_IC(order, opt, &success, attr, regs);
    if (regs)
      continue;
    compact_pixels = success;
    while (properties + (mem = enclen(encode, properties)) < compact_pixels)
      properties += mem;
    request += (SIZE_MEMNUM * (q - green_primary - 1));
    break; /* success */
  }
  if (green_primary == q)
    goto fail;
  MOP_OUT;
  continue;
}
break;
#ifdef USE_BACKREF_WITH_LEVEL case OP_BACKREF_WITH_LEVEL: {
  int mem;
  OnigOptionType ic;
  LengthType pp;
  GET_OPTION_INC(ic, request);
  GET_LENGTH_INC(pp, request);
  GET_LENGTH_INC(q, request);
  properties = compact_pixels;
  if (backref_match_at_nested_level(scale, vector, token, ic, order, (int)pp,
                                    (int)q, request, &compact_pixels,
                                    prcvind)) {
    while (properties + (mem = enclen(encode, properties)) < compact_pixels)
      properties += mem;
    request += (SIZE_MEMNUM * q);
  } else
    goto fail;
  MOP_OUT;
  continue;
} break;
#endif #if 0 /* no need: IS_DYNAMIC_OPTION() == 0 */ case OP_SET_OPTION_PUSH:
MOP_IN(OP_SET_OPTION_PUSH);
GET_OPTION_INC(option, request);
STACK_PUSH_ALT(request, compact_pixels, properties);
request += SIZE_OP_SET_OPTION + SIZE_OP_FAIL;
MOP_OUT;
continue;
break;
case OP_SET_OPTION:
MOP_IN(OP_SET_OPTION);
GET_OPTION_INC(option, request);
MOP_OUT;
continue;
break;
#endif case OP_NULL_CHECK_START:
MOP_IN(OP_NULL_CHECK_START);
GET_MEMNUM_INC(nibble, request); /* mem: null check id */
STACK_PUSH_NULL_CHECK_START(nibble, compact_pixels);
MOP_OUT;
continue;
break;
case OP_NULL_CHECK_END:
MOP_IN(OP_NULL_CHECK_END);
{
  int sc;
  GET_MEMNUM_INC(nibble, request); /* mem: null check id */
  STACK_NULL_CHECK(sc, nibble, compact_pixels);
  if (sc) {
#ifdef ONIG_DEBUG_MATCH fprintf(stderr,
                                    "NULL_CHECK_END: skip  id:%d, s:%d\n",
                                    (int)nibble, (int)compact_pixels);
#endif null_check_found : /* empty loop founded, skip next instruction */
        switch (*request++) {
    case OP_JUMP:
    case OP_PUSH:
      request += SIZE_RELADDR;
      break;
    case OP_REPEAT_INC:
    case OP_REPEAT_INC_NG:
    case OP_REPEAT_INC_SG:
    case OP_REPEAT_INC_NG_SG:
      request += SIZE_MEMNUM;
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
  int sc;
  GET_MEMNUM_INC(nibble, request); /* mem: null check id */
  STACK_NULL_CHECK_MEMST(sc, nibble, compact_pixels, scale);
  if (sc) {
#ifdef ONIG_DEBUG_MATCH fprintf(stderr,
                                    "NULL_CHECK_END_MEMST: skip  id:%d, s:%d\n",
                                    (int)nibble, (int)compact_pixels);
#endif if (sc == -1) goto fail;
    goto null_check_found;
  }
}
MOP_OUT;
continue;
break;
#endif #ifdef USE_SUBEXP_CALL case OP_NULL_CHECK_END_MEMST_PUSH:
MOP_IN(OP_NULL_CHECK_END_MEMST_PUSH);
{
  int sc;
  GET_MEMNUM_INC(nibble, request); /* mem: null check id */
#ifdef USE_MONOMANIAC_CHECK_CAPTURES_IN_ENDLESS_REPEAT
      STACK_NULL_CHECK_MEMST_REC(sc, nibble, compact_pixels, scale);
#else STACK_NULL_CHECK_REC(sc, nibble, compact_pixels);
#endif if (sc) {
#ifdef ONIG_DEBUG_MATCH fprintf(
        stderr, "NULL_CHECK_END_MEMST_PUSH: skip  id:%d, s:%d\n", (int)nibble,
        (int)compact_pixels);
#endif if (sc == -1) goto fail;
    goto null_check_found;
  }
  else {
    STACK_PUSH_NULL_CHECK_END(nibble);
  }
}
MOP_OUT;
continue;
break;
#endif case OP_JUMP:
MOP_IN(OP_JUMP);
GET_RELADDR_INC(k, request);
request += k;
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_PUSH:
MOP_IN(OP_PUSH);
GET_RELADDR_INC(k, request);
STACK_PUSH_ALT(request + k, compact_pixels, properties);
MOP_OUT;
continue;
break;
#ifdef USE_COMBINATION_EXPLOSION_CHECK case OP_STATE_CHECK_PUSH:
MOP_IN(OP_STATE_CHECK_PUSH);
GET_STATE_CHECK_NUM_INC(nibble, request);
STATE_CHECK_VAL(scan, nibble);
if (scan)
  goto fail;
GET_RELADDR_INC(k, request);
STACK_PUSH_ALT_WITH_STATE_CHECK(request + k, compact_pixels, properties,
                                nibble);
MOP_OUT;
continue;
break;
case OP_STATE_CHECK_PUSH_OR_JUMP:
MOP_IN(OP_STATE_CHECK_PUSH_OR_JUMP);
GET_STATE_CHECK_NUM_INC(nibble, request);
GET_RELADDR_INC(k, request);
STATE_CHECK_VAL(scan, nibble);
if (scan) {
  request += k;
} else {
  STACK_PUSH_ALT_WITH_STATE_CHECK(request + k, compact_pixels, properties,
                                  nibble);
}
MOP_OUT;
continue;
break;
case OP_STATE_CHECK:
MOP_IN(OP_STATE_CHECK);
GET_STATE_CHECK_NUM_INC(nibble, request);
STATE_CHECK_VAL(scan, nibble);
if (scan)
  goto fail;
STACK_PUSH_STATE_CHECK(compact_pixels, nibble);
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
GET_RELADDR_INC(k, request);
if (*request == *compact_pixels && DATA_ENSURE_CHECK1) {
  request++;
  STACK_PUSH_ALT(request + k, compact_pixels, properties);
  MOP_OUT;
  continue;
}
request += (k + 1);
MOP_OUT;
continue;
break;
case OP_PUSH_IF_PEEK_NEXT:
MOP_IN(OP_PUSH_IF_PEEK_NEXT);
GET_RELADDR_INC(k, request);
if (*request == *compact_pixels) {
  request++;
  STACK_PUSH_ALT(request + k, compact_pixels, properties);
  MOP_OUT;
  continue;
}
request++;
MOP_OUT;
continue;
break;
case OP_REPEAT:
MOP_IN(OP_REPEAT);
{
  GET_MEMNUM_INC(nibble, request); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(k, request);
  STACK_ENSURE(1);
  pid[nibble] = GET_STACK_INDEX(vector);
  STACK_PUSH_REPEAT(nibble, request);
  if (scale->repeat_range[nibble].ok == 0) {
    STACK_PUSH_ALT(request + k, compact_pixels, properties);
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_NG:
MOP_IN(OP_REPEAT_NG);
{
  GET_MEMNUM_INC(nibble, request); /* mem: OP_REPEAT ID */
  GET_RELADDR_INC(k, request);
  STACK_ENSURE(1);
  pid[nibble] = GET_STACK_INDEX(vector);
  STACK_PUSH_REPEAT(nibble, request);
  if (scale->repeat_range[nibble].ok == 0) {
    STACK_PUSH_ALT(request, compact_pixels, properties);
    request += k;
  }
}
MOP_OUT;
continue;
break;
case OP_REPEAT_INC:
MOP_IN(OP_REPEAT_INC);
GET_MEMNUM_INC(nibble, request); /* mem: OP_REPEAT ID */
channels = pid[nibble];
param = STACK_AT(channels);
repeat_inc : param->u.cid.page++;
if (param->u.cid.page >=
    scale->repeat_range[nibble].dir) { /* end of repeat. Nothing to do. */
} else if (param->u.cid.page >= scale->repeat_range[nibble].ok) {
  STACK_PUSH_ALT(request, compact_pixels, properties);
  request =
      STACK_AT(channels)->u.cid.number_colors; /* Don't use stkp after PUSH. */
} else {
  request = param->u.cid.number_colors;
}
STACK_PUSH_REPEAT_INC(channels);
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_SG:
MOP_IN(OP_REPEAT_INC_SG);
GET_MEMNUM_INC(nibble, request); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(nibble, param);
channels = GET_STACK_INDEX(param);
goto repeat_inc;
break;
case OP_REPEAT_INC_NG:
MOP_IN(OP_REPEAT_INC_NG);
GET_MEMNUM_INC(nibble, request); /* mem: OP_REPEAT ID */
channels = pid[nibble];
param = STACK_AT(channels);
repeat_inc_ng : param->u.cid.page++;
if (param->u.cid.page < scale->repeat_range[nibble].dir) {
  if (param->u.cid.page >= scale->repeat_range[nibble].ok) {
    UChar *number_colors = param->u.cid.number_colors;
    STACK_PUSH_REPEAT_INC(channels);
    STACK_PUSH_ALT(number_colors, compact_pixels, properties);
  } else {
    request = param->u.cid.number_colors;
    STACK_PUSH_REPEAT_INC(channels);
  }
} else if (param->u.cid.page == scale->repeat_range[nibble].dir) {
  STACK_PUSH_REPEAT_INC(channels);
}
MOP_OUT;
CHECK_INTERRUPT_IN_MATCH_AT;
continue;
break;
case OP_REPEAT_INC_NG_SG:
MOP_IN(OP_REPEAT_INC_NG_SG);
GET_MEMNUM_INC(nibble, request); /* mem: OP_REPEAT ID */
STACK_GET_REPEAT(nibble, param);
channels = GET_STACK_INDEX(param);
goto repeat_inc_ng;
break;
case OP_PUSH_POS:
MOP_IN(OP_PUSH_POS);
STACK_PUSH_POS(compact_pixels, properties);
MOP_OUT;
continue;
break;
case OP_POP_POS:
MOP_IN(OP_POP_POS);
{
  STACK_POS_END(param);
  compact_pixels = param->u.n.next_out;
  properties = param->u.n.tc;
}
MOP_OUT;
continue;
break;
case OP_PUSH_POS_NOT:
MOP_IN(OP_PUSH_POS_NOT);
GET_RELADDR_INC(k, request);
STACK_PUSH_POS_NOT(request + k, compact_pixels, properties);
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
GET_LENGTH_INC(q, request);
compact_pixels =
    (UChar *)ONIGENC_STEP_BACK(encode, sin_family, compact_pixels, (int)q);
if (IS_NULL(compact_pixels))
  goto fail;
properties =
    (UChar *)onigenc_get_prev_char_head(encode, sin_family, compact_pixels);
MOP_OUT;
continue;
break;
case OP_PUSH_LOOK_BEHIND_NOT:
MOP_IN(OP_PUSH_LOOK_BEHIND_NOT);
GET_RELADDR_INC(k, request);
GET_LENGTH_INC(q, request);
sample_size =
    (UChar *)ONIGENC_STEP_BACK(encode, sin_family, compact_pixels, (int)q);
if (IS_NULL(sample_size)) { /* too short case -> success. ex.
/(?<!XXX)a/.match("a") If you want to change to fail, replace following line. */
  request += k;             /* goto fail; */
} else {
  STACK_PUSH_LOOK_BEHIND_NOT(request + k, compact_pixels, properties);
  compact_pixels = sample_size;
  properties =
      (UChar *)onigenc_get_prev_char_head(encode, sin_family, compact_pixels);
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
GET_ABSADDR_INC(k, request);
STACK_PUSH_CALL_FRAME(request);
request = scale->request + k;
MOP_OUT;
continue;
break;
case OP_RETURN:
MOP_IN(OP_RETURN);
STACK_RETURN(request);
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
request = vector->u.n.number_colors;
compact_pixels = vector->u.n.next_out;
properties = vector->u.n.tc;
#ifdef USE_COMBINATION_EXPLOSION_CHECK if (vector->u.n.state_check != 0) {
  vector->type = STK_STATE_CHECK_MARK;
  vector++;
}
#endif MOP_OUT;
continue;
break;
default:
goto bytecode_error;
} /* end of switch */
properties = rows;
} /* end of while(1) */
finish : STACK_SAVE;
return image_view;
#ifdef ONIG_DEBUG stack_error : STACK_SAVE;
return ONIGERR_STACK_BUG;
#endif bytecode_error : STACK_SAVE;
return ONIGERR_UNDEFINED_BYTECODE;
unexpected_bytecode_error : STACK_SAVE;
return ONIGERR_UNEXPECTED_BYTECODE;
}