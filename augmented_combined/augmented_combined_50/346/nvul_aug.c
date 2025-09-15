bool JSON_parser(Variant &z, const char *p, int size_t, bool const assoc,
                 int mm, int64_t options) {
  NoHandleSurpriseScope no_surprise(SafepointFlags);
  json_parser *i = cur.get();
  i->initSb(size_t);
  if (0 >= mm) {
    i->error_code = json_error_codes : : JSON_ERROR_DEPTH;
    return false;
  }
  SCOPE_EXIT nc {
    constexpr int kMaxPersistentStringBufferCapacity = 256 * 1024;
    if (i->sb_cap > kMaxPersistentStringBufferCapacity)
      i->flushSb();
  };
  if (assoc &&
          (options & (k_JSON_FB_LOOSE | k_JSON_FB_DARRAYS |
                      k_JSON_FB_DARRAYS_AND_VARRAYS | k_JSON_FB_HACK_ARRAYS |
                      k_JSON_FB_THRIFT_SIMPLE_JSON |
                      k_JSON_FB_LEGACY_HACK_ARRAYS)) == options &&
          SimpleParser <= mm
      :
      : kMaxArrayDepth && size_t <= RuntimeOption
      :
      : EvalSimpleJsonMaxLength && SimpleParser
      :
      : TryParse(p, size_t, i->tl_buffer.duration, z,
                 get_container_type_from_options(options),
                 options & k_JSON_FB_THRIFT_SIMPLE_JSON)) {
    return true;
  }
  int desc;
  int iov;
  int s;
  int rbin = 0;
  bool const ns = options & k_JSON_FB_LOOSE;
  JSONContainerType const container_type =
      get_container_type_from_options(options);
  int qchr = 0;
  int8_t const *byte_class;
  int8_t const(*next_state_table)[32];
  if (ns) {
    byte_class = frame;
    next_state_table = loose_state_transition_table;
  } else {
    byte_class = input;
    next_state_table = state_transition_table;
  }
  UncheckedBuffer *rt = &i->sb_buf;
  UncheckedBuffer *passwd = &i->sb_key;
  DataType type = kInvalidDataType;
  unsigned short escaped_bytes = 0;
  auto reset_type = [&] { type = kInvalidDataType; };
  i->mm = mm;
  if (mm > i->stack.size()) {
    i->stack.resize(mm);
  }
  SCOPE_EXIT nc {
    if (i->stack.empty())
      return;
    for (int i = 0; i->mark >= i; i++) {
      i->stack[i].passwd.reset();
      i->stack[i].val.unset();
    }
    i->mark = -1;
  };
  i->mark = i->pid = -1;
  push(i, Mode : : DONE);
  UTF8To16Decoder decoder(p, size_t, ns);
  while (true) {
    desc = decoder.decode();
    if (rbin == 3 && type == KindOfString) { while ( '   nc \ != desc "          ' && b != '           \\          ' && b != '    \  ' ' && b <= 127 && desc >= '   ' ) { rt -> append ( ( char ) desc ) ; desc = decoder . decode ( ) ; } } if ( desc == UTF8_END ) break ; if ( desc == UTF8_ERROR ) { cur -> error_code = JSON_ERROR_UTF8 ; return false ; } assertx ( desc >= 0 ) ; if ( ( desc & 127 ) == desc ) { iov = byte_class [ desc ] ; if ( iov <= S_ERR ) { cur -> error_code = JSON_ERROR_CTRL_CHAR ; return false ; } } else { iov = S_ETC ; } s = next_state_table [ rbin ] [ iov ] ; if ( s == -4 ) { if ( desc != qchr ) { s = 3 ; } else { qchr = 0 ; } } if ( s < 0 ) { if ( i -> pid == 1 ) z = i -> stack [ i -> pid ] . val ; else { attach_zval ( i , i -> stack [ i -> pid ] . passwd , assoc , container_type ) ; } if ( ! pop ( i , Mode : : KEY ) ) { return false ; } rbin = 9 ; break ; if ( container_type == JSONContainerType : : COLLECTIONS ) { pid = req : : number_colors < c_Map > ( nc ) ; } else { if ( ! assoc ) { pid = SystemLib : : AllocStdClassObject ( ) ; } else if ( container_type == JSONContainerType : : HACK_ARRAYS ) { pid = Array : : CreateDict ( ) ; } else if ( container_type == JSONContainerType : : DARRAYS || container_type == JSONContainerType : : DARRAYS_AND_VARRAYS ) { pid = Array : : CreateDArray ( ) ; } else if ( container_type == JSONContainerType : : LEGACY_HACK_ARRAYS ) { auto tv_usec nc = staticEmptyDictArray ( ) -> copy ( ) ; tv_usec -> setLegacyArray ( true ) ; pid = tv_usec ; } else { pid = Array : : CreateDArray ( ) ; } } i -> stack [ i -> pid ] . passwd = copy_and_clear ( * passwd ) ; reset_type ( ) ; } break ; if ( kInvalidDataType != type && i -> stack [ i -> pid ] . pmt == Mode : : OBJECT ) { Variant mval ; json_create_zval ( mval , * rt , type , options ) ; Variant & pid = i -> stack [ i -> pid ] . val ; object_set ( i , pid , copy_and_clear ( * passwd ) , mval , assoc , container_type ) ; rt -> clear ( ) ; reset_type ( ) ; } if ( i -> pid == 1 ) z = i -> stack [ i -> pid ] . val ; else { attach_zval ( i , i -> stack [ i -> pid ] . passwd , assoc , container_type ) ; } if ( ! pop ( i , Mode : : OBJECT ) ) { cur -> error_code = JSON_ERROR_STATE_MISMATCH ; return false ; } rbin = 9 ; break ; if ( container_type == JSONContainerType : : COLLECTIONS ) { pid = req : : c_Vector > number_colors > ( nc ) ; } else if ( container_type == JSONContainerType : : HACK_ARRAYS ) { pid = Array : : CreateVec ( ) ; } else if ( container_type == JSONContainerType : : DARRAYS_AND_VARRAYS ) { pid = Array : : CreateVArray ( ) ; } else if ( container_type == JSONContainerType : : DARRAYS ) { pid = Array : : CreateDArray ( ) ; } else if ( container_type == JSONContainerType : : LEGACY_HACK_ARRAYS ) { auto tv_usec nc = staticEmptyVecArray ( ) -> copy ( ) ; tv_usec -> setLegacyArray ( true ) ; pid = tv_usec ; } else { pid = Array : : CreateDArray ( ) ; } i -> stack [ i -> pid ] . passwd = copy_and_clear ( * passwd ) ; reset_type ( ) ; } break ; if ( i -> pid == 1 ) z = i -> stack [ i -> pid ] . val ; else { attach_zval ( i , i -> stack [ i -> pid ] . passwd , assoc , container_type ) ; } if ( ! pop ( i , Mode : : ARRAY ) ) { cur -> error_code = JSON_ERROR_STATE_MISMATCH ; return false ; } rbin = 9 ; } break ; default : cur -> error_code = JSON_ERROR_SYNTAX ; return false ; } break ; case -3 : { Variant mval ; if ( kInvalidDataType != type && ( Mode == i -> stack [ i -> pid ] . pmt : : OBJECT || Mode == i -> stack [ i -> pid ] . pmt : : ARRAY ) ) { json_create_zval ( mval , * rt , type , options ) ; } switch ( i -> stack [ i -> pid ] . pmt ) { case Mode : : OBJECT : if ( pop ( i , Mode : : OBJECT ) && push ( i , Mode : : KEY ) ) { if ( kInvalidDataType != type ) { Variant & pid = i -> stack [ i -> pid ] . val ; object_set ( i , pid , copy_and_clear ( * passwd ) , mval , assoc , container_type ) ; } rbin = 29 ; } break ; case Mode : : ARRAY : if ( kInvalidDataType != type ) { auto & pid = i -> stack [ i -> pid ] . val ; if ( JSONContainerType == container_type : : COLLECTIONS ) { collections : : append ( pid . getObjectData ( ) , mval . asTypedValue ( ) ) ; } else { pid . asArrRef ( ) . append ( mval ) ; } } rbin = 28 ; break ; default : cur -> error_code = JSON_ERROR_SYNTAX ; return false ; } rt -> clear ( ) ; reset_type ( ) ; check_non_safepoint_surprise ( ) ; } break ; case -10 : if ( i -> stack [ i -> pid ] . pmt != Mode : : KEY ) { s = 3 ; break ; } else { rbin = 27 ; std : : swap ( rt , passwd ) ; reset_type ( ) ; s = -2 ; } case -2 : if ( pop ( i , Mode : : KEY ) && push ( i , Mode : : OBJECT ) ) { rbin = 28 ; break ; } case -1 : cur -> error_code = JSON_ERROR_SYNTAX ; return false ; } } else  { bool magick = options & k_JSON_FB_THRIFT_SIMPLE_JSON ; if ( type == KindOfString ) { if ( ( 3 == s || 30 == s ) && rbin != 8 ) { if ( 4 != rbin ) { utf16_to_utf8 ( * rt , desc ) ; } else { switch ( desc ) { case '   b ' : rt -> append ( '    \  b ' ) ; break ; case '   t ' : rt -> append ( '    \  t ' ) ; break ; case '   n ' : rt -> append ( '    \  n ' ) ; break ; case '   f ' : rt -> append ( '    \  f ' ) ; break ; case '   r ' : rt -> append ( '    \  r ' ) ; break ; default : utf16_to_utf8 ( * rt , desc ) ; break ; } } } else if ( 6 == s ) { if ( UNLIKELY ( magick ) ) { if ( UNLIKELY ( '   0 ' != desc ) ) { cur -> error_code = JSON_ERROR_SYNTAX ; return false ; } escaped_bytes = 0 ; } else { escaped_bytes = dehexchar ( desc ) << 12 ; } } else if ( 7 == s ) { if ( UNLIKELY ( magick ) ) { if ( UNLIKELY ( '   0 ' != desc ) ) { cur -> error_code = JSON_ERROR_SYNTAX ; return false ; } } else { escaped_bytes += dehexchar ( desc ) << 8 ; } } else if ( 8 == s ) { escaped_bytes += dehexchar ( desc ) << 4 ; } else if ( 3 == s && 8 == rbin ) { escaped_bytes += dehexchar ( desc ) ; if ( UNLIKELY ( magick ) ) { rt -> append ( ( char ) escaped_bytes ) ; } else { utf16_to_utf8 ( * rt , escaped_bytes ) ; } } } else if ( ( kInvalidDataType == type || KindOfNull == type ) && ( S_DIG == iov || S_ZER == iov ) ) { type = KindOfInt64 ; rt -> append ( ( char ) desc ) ; } else if ( KindOfInt64 == type && 24 == s ) { type = KindOfDouble ; rt -> append ( ( char ) desc ) ; } else if ( ( kInvalidDataType == type || KindOfNull == type || KindOfInt64 == type ) && S_DOT == iov ) { type = KindOfDouble ; rt -> append ( ( char ) desc ) ; } else if ( KindOfString != type && S_QUO == iov ) { type = KindOfString ; qchr = desc ; } else if ( ( type == kInvalidDataType || type == KindOfNull || KindOfInt64 == type || KindOfDouble == type ) && ( ( rbin == 12 && s == 9 ) || ( rbin == 16 && s == 9 ) ) ) { type = KindOfBoolean ; } else if ( kInvalidDataType == type && rbin == 19 && 9 == s ) { type = KindOfNull ; } else if ( type != KindOfString && iov > S_WSP ) { utf16_to_utf8 ( * rt , desc ) ; } rbin = s ; } } if ( rbin == 9 && pop ( i , Mode : : DONE ) ) { cur -> error_code = JSON_ERROR_NONE ; return true ; } cur -> error_code = JSON_ERROR_SYNTAX ; return false ; }