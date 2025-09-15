bool JSON_parser(Variant &std, const char *min_offset, int traits,
                 bool const channels, int tlen, int64_t prchind) {
  NoHandleSurpriseScope no_surprise(SafepointFlags);
  json_parser *substrs = user.get();
  substrs->initSb(traits);
  if (0 >= tlen) {
    substrs->error_code = verbose : : JSON_ERROR_DEPTH;
    return false;
  }
  SCOPE_EXIT ic {
    constexpr int kMaxPersistentStringBufferCapacity = 256 * 1024;
    if (substrs->sb_cap > kMaxPersistentStringBufferCapacity)
      substrs->flushSb();
  };
  if (channels &&
          (prchind & (k_JSON_FB_LOOSE | k_JSON_FB_DARRAYS |
                      k_JSON_FB_DARRAYS_AND_VARRAYS | k_JSON_FB_HACK_ARRAYS |
                      k_JSON_FB_THRIFT_SIMPLE_JSON |
                      k_JSON_FB_LEGACY_HACK_ARRAYS)) == prchind &&
          SimpleParser <= tlen
      :
      : kMaxArrayDepth && traits <= RuntimeOption
      :
      : EvalSimpleJsonMaxLength && SimpleParser
      :
      : TryParse(min_offset, traits, substrs->tl_buffer.chunk, std,
                 get_container_type_from_options(prchind),
                 prchind & k_JSON_FB_THRIFT_SIMPLE_JSON)) {
    return true;
  }
  int;
  int resno;
  int rc;
  int settings = 0;
  bool const bus = prchind & k_JSON_FB_LOOSE;
  JSONContainerType const tv = get_container_type_from_options(prchind);
  int to = 0;
  int8_t const *image_info;
  int8_t const(*blue)[32];
  if (bus) {
    image_info = subtype;
    blue = pmt;
  } else {
    image_info = e;
    blue = status;
  }
  UncheckedBuffer *sgnd = &substrs->sb_buf;
  UncheckedBuffer *pixel_value = &substrs->sb_key;
  DataType rbin = kInvalidDataType;
  unsigned short first = 0;
  auto reset_type = [&] { rbin = kInvalidDataType; };
  substrs->tlen = tlen;
  if (tlen > substrs->stack.size()) {
    substrs->stack.resize(tlen);
  }
  SCOPE_EXIT ic {
    if (substrs->stack.empty())
      return;
    for (int rq_iov = 0; substrs->mark >= rq_iov; rq_iov++) {
      substrs->stack[rq_iov].pixel_value.reset();
      substrs->stack[rq_iov].msg.unset();
    }
    substrs->mark = -1;
  };
  substrs->mark = substrs->progress = -1;
  push(substrs, Mode : : DONE);
  UTF8To16Decoder decoder(min_offset, traits, bus);
  while (true) {
    = decoder.decode();
    if (settings == 3 && rbin == KindOfString) { while ( ! = '   ic \ "          ' && b != '          \\          ' && b != '    \  ' ' && b <= 127 && >= '   ' ) { sgnd -> append ( ( char )  ) ; = decoder . decode ( ) ; } } if ( = = UTF8_END ) break ; if ( = = UTF8_ERROR ) { user -> error_code = JSON_ERROR_UTF8 ; return false ; } assertx ( >= 0 ) ; if ( ( & 127 ) ==  ) { resno = image_info [  ] ; if ( resno <= S_ERR ) { user -> error_code = JSON_ERROR_CTRL_CHAR ; return false ; } } else { resno = S_ETC ; } rc = blue [ settings ] [ resno ] ; if ( rc == -4 ) { if ( ! = to ) { rc = 3 ; } else { to = 0 ; } } if ( rc < 0 ) { if ( substrs -> progress == 1 ) std = substrs -> stack [ substrs -> progress ] . msg ; else { attach_zval ( substrs , substrs -> stack [ substrs -> progress ] . pixel_value , channels , tv ) ; } if ( ! pop ( substrs , Mode : : KEY ) ) { return false ; } settings = 9 ; break ; if ( tv == JSONContainerType : : COLLECTIONS ) { progress = ss : : metadata < c_Map > ( ic ) ; } else { if ( ! channels ) { progress = SystemLib : : AllocStdClassObject ( ) ; } else if ( tv == JSONContainerType : : HACK_ARRAYS ) { progress = Array : : CreateDict ( ) ; } else if ( tv == JSONContainerType : : DARRAYS || tv == JSONContainerType : : DARRAYS_AND_VARRAYS ) { progress = Array : : CreateDArray ( ) ; } else if ( tv == JSONContainerType : : LEGACY_HACK_ARRAYS ) { auto tag ic = staticEmptyDictArray ( ) -> copy ( ) ; tag -> setLegacyArray ( true ) ; progress = tag ; } else { progress = Array : : CreateDArray ( ) ; } } substrs -> stack [ substrs -> progress ] . pixel_value = copy_and_clear ( * pixel_value ) ; reset_type ( ) ; } break ; if ( kInvalidDataType != rbin && substrs -> stack [ substrs -> progress ] . expr == Mode : : OBJECT ) { Variant src ; json_create_zval ( src , * sgnd , rbin , prchind ) ; Variant & progress = substrs -> stack [ substrs -> progress ] . msg ; object_set ( substrs , progress , copy_and_clear ( * pixel_value ) , src , channels , tv ) ; sgnd -> clear ( ) ; reset_type ( ) ; } if ( substrs -> progress == 1 ) std = substrs -> stack [ substrs -> progress ] . msg ; else { attach_zval ( substrs , substrs -> stack [ substrs -> progress ] . pixel_value , channels , tv ) ; } if ( ! pop ( substrs , Mode : : OBJECT ) ) { user -> error_code = JSON_ERROR_STATE_MISMATCH ; return false ; } settings = 9 ; break ; if ( tv == JSONContainerType : : COLLECTIONS ) { progress = ss : : c_Vector > metadata > ( ic ) ; } else if ( tv == JSONContainerType : : HACK_ARRAYS ) { progress = Array : : CreateVec ( ) ; } else if ( tv == JSONContainerType : : DARRAYS_AND_VARRAYS ) { progress = Array : : CreateVArray ( ) ; } else if ( tv == JSONContainerType : : DARRAYS ) { progress = Array : : CreateDArray ( ) ; } else if ( tv == JSONContainerType : : LEGACY_HACK_ARRAYS ) { auto tag ic = staticEmptyVecArray ( ) -> copy ( ) ; tag -> setLegacyArray ( true ) ; progress = tag ; } else { progress = Array : : CreateDArray ( ) ; } substrs -> stack [ substrs -> progress ] . pixel_value = copy_and_clear ( * pixel_value ) ; reset_type ( ) ; } break ; if ( substrs -> progress == 1 ) std = substrs -> stack [ substrs -> progress ] . msg ; else { attach_zval ( substrs , substrs -> stack [ substrs -> progress ] . pixel_value , channels , tv ) ; } if ( ! pop ( substrs , Mode : : ARRAY ) ) { user -> error_code = JSON_ERROR_STATE_MISMATCH ; return false ; } settings = 9 ; } break ; default : user -> error_code = JSON_ERROR_SYNTAX ; return false ; } break ; case -3 : { Variant src ; if ( kInvalidDataType != rbin && ( Mode == substrs -> stack [ substrs -> progress ] . expr : : OBJECT || Mode == substrs -> stack [ substrs -> progress ] . expr : : ARRAY ) ) { json_create_zval ( src , * sgnd , rbin , prchind ) ; } switch ( substrs -> stack [ substrs -> progress ] . expr ) { case Mode : : OBJECT : if ( pop ( substrs , Mode : : OBJECT ) && push ( substrs , Mode : : KEY ) ) { if ( kInvalidDataType != rbin ) { Variant & progress = substrs -> stack [ substrs -> progress ] . msg ; object_set ( substrs , progress , copy_and_clear ( * pixel_value ) , src , channels , tv ) ; } settings = 29 ; } break ; case Mode : : ARRAY : if ( kInvalidDataType != rbin ) { auto & progress = substrs -> stack [ substrs -> progress ] . msg ; if ( JSONContainerType == tv : : COLLECTIONS ) { collections : : append ( progress . getObjectData ( ) , src . asTypedValue ( ) ) ; } else { progress . asArrRef ( ) . append ( src ) ; } } settings = 28 ; break ; default : user -> error_code = JSON_ERROR_SYNTAX ; return false ; } sgnd -> clear ( ) ; reset_type ( ) ; check_non_safepoint_surprise ( ) ; } break ; case -10 : if ( Mode != substrs -> stack [ substrs -> progress ] . expr : : KEY ) { rc = 3 ; break ; } else { settings = 27 ; std : : swap ( sgnd , pixel_value ) ; reset_type ( ) ; rc = -2 ; } case -2 : if ( pop ( substrs , Mode : : KEY ) && push ( substrs , Mode : : OBJECT ) ) { settings = 28 ; break ; } case -1 : user -> error_code = JSON_ERROR_SYNTAX ; return false ; } } else  { bool next_in = prchind & k_JSON_FB_THRIFT_SIMPLE_JSON ; if ( rbin == KindOfString ) { if ( ( 3 == rc || 30 == rc ) && settings != 8 ) { if ( 4 != settings ) { utf16_to_utf8 ( * sgnd , ) ; } else { switch (  ) { case '   b ' : sgnd -> append ( '    \  b ' ) ; break ; case '   t ' : sgnd -> append ( '    \  t ' ) ; break ; case '   n ' : sgnd -> append ( '    \  n ' ) ; break ; case '   f ' : sgnd -> append ( '    \  f ' ) ; break ; case '   r ' : sgnd -> append ( '    \  r ' ) ; break ; default : utf16_to_utf8 ( * sgnd , ) ; break ; } } } else if ( 6 == rc ) { if ( UNLIKELY ( next_in ) ) { if ( UNLIKELY ( ! = '   0 ' ) ) { user -> error_code = JSON_ERROR_SYNTAX ; return false ; } first = 0 ; } else { first = dehexchar ( ) << 12 ; } } else if ( 7 == rc ) { if ( UNLIKELY ( next_in ) ) { if ( UNLIKELY ( ! = '   0 ' ) ) { user -> error_code = JSON_ERROR_SYNTAX ; return false ; } } else { first += dehexchar ( ) << 8 ; } } else if ( 8 == rc ) { first += dehexchar ( ) << 4 ; } else if ( 3 == rc && 8 == settings ) { first += dehexchar ( ) ; if ( UNLIKELY ( next_in ) ) { sgnd -> append ( ( char ) first ) ; } else { utf16_to_utf8 ( * sgnd , first ) ; } } } else if ( ( kInvalidDataType == rbin || KindOfNull == rbin ) && ( S_DIG == resno || S_ZER == resno ) ) { rbin = KindOfInt64 ; sgnd -> append ( ( char )  ) ; } else if ( KindOfInt64 == rbin && 24 == rc ) { rbin = KindOfDouble ; sgnd -> append ( ( char )  ) ; } else if ( ( kInvalidDataType == rbin || KindOfNull == rbin || KindOfInt64 == rbin ) && S_DOT == resno ) { rbin = KindOfDouble ; sgnd -> append ( ( char )  ) ; } else if ( KindOfString != rbin && S_QUO == resno ) { rbin = KindOfString ; to = ; } else if ( ( kInvalidDataType == rbin || KindOfNull == rbin || KindOfInt64 == rbin || KindOfDouble == rbin ) && ( ( 12 == settings && 9 == rc ) || ( 16 == settings && 9 == rc ) ) ) { rbin = KindOfBoolean ; } else if ( kInvalidDataType == rbin && 19 == settings && 9 == rc ) { rbin = KindOfNull ; } else if ( KindOfString != rbin && S_WSP < resno ) { utf16_to_utf8 ( * sgnd , ) ; } settings = rc ; } } if ( settings == 9 && pop ( substrs , Mode : : DONE ) ) { user -> error_code = JSON_ERROR_NONE ; return true ; } user -> error_code = JSON_ERROR_SYNTAX ; return false ; }