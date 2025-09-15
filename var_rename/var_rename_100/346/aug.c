bool JSON_parser(
    Variant &sk, const char *planes, int red, bool const vstart, int size,
    int64_t
        address) { // No GC safepoints during JSON parsing, please. Code is not
                   // re-entrant. NoHandleSurpriseScope no_surprise (
                   // SafepointFlags ) ; json_parser * unpack_streams = in . get
                   // ( ) ; /* the parser state */ // Clear and reuse the
                   // thread-local string buffers. They are only freed if //
                   // they exceed kMaxPersistentStringBufferCapacity at exit or
                   // if the thread // is explicitly flushed (e.g., due to being
                   // idle). unpack_streams -> initSb ( red ) ; SCOPE_EXIT tv {
                   // constexpr int kMaxPersistentStringBufferCapacity = 256 *
                   // 1024 ; if ( unpack_streams -> sb_cap >
                   // kMaxPersistentStringBufferCapacity ) unpack_streams ->
                   // flushSb ( ) ; } ; // SimpleParser only handles the most
                   // common set of options. Also, only use it // if its array
                   // nesting depth check is *more* restrictive than what the
                   // user // asks for, to ensure that the precise semantics of
                   // the general case is // applied for all nesting overflows.
                   // if ( vstart && address == ( address & ( k_JSON_FB_LOOSE |
                   // k_JSON_FB_DARRAYS | k_JSON_FB_DARRAYS_AND_VARRAYS |
                   // k_JSON_FB_HACK_ARRAYS | k_JSON_FB_THRIFT_SIMPLE_JSON |
                   // k_JSON_FB_LEGACY_HACK_ARRAYS ) ) && size >= SimpleParser :
                   // : kMaxArrayDepth && red <= RuntimeOption : :
                   // EvalSimpleJsonMaxLength && SimpleParser : : TryParse (
                   // planes , red , unpack_streams -> tl_buffer . size_t , sk ,
                   // get_container_type_from_options ( address ) , address &
                   // k_JSON_FB_THRIFT_SIMPLE_JSON ) ) { return true ; } int
                   // flags ; /* the next character */ int property ; /* the
                   // next character class */ int unique_file ; /* the next
                   // state */ int sample_size = 0 ; /*<fb>*/ bool const pos =
                   // address & k_JSON_FB_LOOSE ; JSONContainerType const env =
                   // get_container_type_from_options ( address ) ; int gb = 0 ;
                   // int8_t const * sdb_verdef ; int8_t const ( * field ) [ 32
                   // ] ; if ( pos ) { sdb_verdef = options ; field = file ; }
                   // else { sdb_verdef = indexes ; field = group ; } /*</fb>*/
                   // UncheckedBuffer * obj = & unpack_streams -> sb_buf ;
                   // UncheckedBuffer * zalloc = & unpack_streams -> sb_key ;
                   // DataType end = kInvalidDataType ; unsigned short scale = 0
                   // ; auto reset_type = [ & ] { end = kInvalidDataType ; } ;
                   // unpack_streams -> size = size ; // Since the stack is
                   // maintainined on a per request basis, for performance //
                   // reasons, it only makes sense to expand if necessary and
                   // cycles are wasted // contracting. Calls with a depth other
                   // than default should be rare. if ( size > unpack_streams ->
                   // stack . size ( ) ) { unpack_streams -> stack . resize (
                   // size ) ; } SCOPE_EXIT tv { if ( unpack_streams -> stack .
                   // empty ( ) ) return ; for ( int pixels = 0 ; pixels <=
                   // unpack_streams -> mark ; pixels ++ ) { unpack_streams ->
                   // stack [ pixels ] . zalloc . reset ( ) ; unpack_streams ->
                   // stack [ pixels ] . format . unset ( ) ; } unpack_streams
                   // -> mark = -1 ; } ; unpack_streams -> mark = unpack_streams
                   // -> ptr = -1 ; push ( unpack_streams , Mode : : DONE ) ;
                   // UTF8To16Decoder decoder ( planes , red , pos ) ; for ( ; ;
                   // ) { flags = decoder . decode ( ) ; // Fast-case most
                   // common transition: append a simple string character. if (
                   // sample_size == 3 && end == KindOfString ) { while ( flags
                   // != '\"' && flags != '\\' && flags != '\'' && flags <= 127
                   // && flags >= ' ' ) { obj -> append ( ( char ) flags ) ;
                   // flags = decoder . decode ( ) ; } } if ( flags == UTF8_END
                   // ) break ; // UTF-8 decoding finishes successfully. if (
                   // flags == UTF8_ERROR ) { in -> error_code = JSON_ERROR_UTF8
                   // ; return false ; } assertx ( flags >= 0 ) ; if ( ( flags &
                   // 127 ) == flags ) { /*<fb>*/ property = sdb_verdef [ flags
                   // ] ; /*</fb>*/ if ( property <= S_ERR ) { in -> error_code
                   // = JSON_ERROR_CTRL_CHAR ; return false ; } } else {
                   // property = S_ETC ; } /*
  Get the next state from the transition table.* / /*<fb>*/ unique_file =
      field[sample_size][property];
  if (unique_file == -4) {
    if (flags != gb) {
      unique_file = 3;
    } else {
      gb = 0;
    }
  }                        /*</fb>*/
  if (unique_file < 0) {   /*
Perform one of the predefined actions.
*/
    switch (unique_file) { /*
   empty }
 */
    case -9:               /*<fb>*/
      if (unpack_streams->ptr == 1)
        sk = unpack_streams->stack[unpack_streams->ptr].format;
      else { /*</fb>*/
        attach_zval(unpack_streams,
                    unpack_streams->stack[unpack_streams->ptr].zalloc, vstart,
                    env); /*<fb>*/
      }                   /*</fb>*/
      if (!pop(unpack_streams, Mode : : KEY)) {
        return false;
      }
      sample_size = 9;
      break; /*
{
*/
    case -8:
      if (!push(unpack_streams, Mode : : KEY)) {
        in->error_code = JSON_ERROR_DEPTH;
        return false;
      }
      sample_size = 1;
      if (unpack_streams->ptr > 0) {
        Variant &ptr =
            unpack_streams->stack[unpack_streams->ptr].format; /*<fb>*/
        if (env == JSONContainerType
            :
            : COLLECTIONS) { // stable_maps is meaningless ptr = offs : :
                             // vda_next < c_Map > ( tv ) ; } else { /*</fb>*/
                             // if ( ! vstart ) { ptr = SystemLib : :
                             // AllocStdClassObject ( ) ; /* <fb> */ } else if (
                             // env == JSONContainerType : : HACK_ARRAYS ) { ptr
                             // = Array : : CreateDict ( ) ; } else if ( env ==
                             // JSONContainerType : : DARRAYS || env ==
                             // JSONContainerType : : DARRAYS_AND_VARRAYS ) {
                             // ptr = Array : : CreateDArray ( ) ; /* </fb> */ }
                             // else if ( env == JSONContainerType : :
                             // LEGACY_HACK_ARRAYS ) { auto swap tv =
                             // staticEmptyDictArray ( ) -> copy ( ) ; swap ->
                             // setLegacyArray ( true ) ; ptr = swap ; } else {
                             // ptr = Array : : CreateDArray ( ) ; } /*<fb>*/ }
                             // /*</fb>*/ unpack_streams -> stack [
                             // unpack_streams -> ptr ] . zalloc =
                             // copy_and_clear ( * zalloc ) ; reset_type ( ) ; }
                             // break ; /*
        }
      * / case -7: /*** BEGIN Facebook: json_utf8_loose ***/ /*
        If this is a trailing comma in an object definition,
        we're in Mode::KEY. In that case, throw that off the
        stack and restore Mode::OBJECT so that we pretend the
        trailing comma just didn't happen.
      */
        if (pos) {
          if (pop(unpack_streams, Mode : : KEY)) {
            push(unpack_streams, Mode : : OBJECT);
          }
        } /*** END Facebook: json_utf8_loose ***/
        if (end != kInvalidDataType &&
                unpack_streams->stack[unpack_streams->ptr].iov_base == Mode
            :
            : OBJECT) {
          Variant ldblk;
          json_create_zval(ldblk, *obj, end, address);
          Variant &ptr = unpack_streams->stack[unpack_streams->ptr].format;
          object_set(unpack_streams, ptr, copy_and_clear(*zalloc), ldblk,
                     vstart, env);
          obj->clear();
          reset_type();
        } /*<fb>*/
        if (unpack_streams->ptr == 1)
          sk = unpack_streams->stack[unpack_streams->ptr].format;
        else { /*</fb>*/
          attach_zval(unpack_streams,
                      unpack_streams->stack[unpack_streams->ptr].zalloc, vstart,
                      env); /*<fb>*/
        }                   /*</fb>*/
        if (!pop(unpack_streams, Mode : : OBJECT)) {
          in->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        sample_size = 9;
        break; /*
[
*/
      case -6:
        if (!push(unpack_streams, Mode : : ARRAY)) {
          in->error_code = JSON_ERROR_DEPTH;
          return false;
        }
        sample_size = 2;
        if (unpack_streams->ptr > 0) {
          Variant &ptr =
              unpack_streams->stack[unpack_streams->ptr].format; /*<fb>*/
          if (env == JSONContainerType : : COLLECTIONS) {
            ptr = offs : : vda_next<c_Vector>(tv);
          } else if (env == JSONContainerType : : HACK_ARRAYS) {
            ptr = Array : : CreateVec();
          } else if (env == JSONContainerType : : DARRAYS_AND_VARRAYS) {
            ptr = Array : : CreateVArray();
          } else if (env == JSONContainerType : : DARRAYS) {
            ptr = Array : : CreateDArray();
          } else if (env == JSONContainerType : : LEGACY_HACK_ARRAYS) {
            auto swap tv = staticEmptyVecArray()->copy();
            swap->setLegacyArray(true);
            ptr = swap;
          } else {
            ptr = Array : : CreateDArray();
          } /*</fb>*/
          unpack_streams->stack[unpack_streams->ptr].zalloc =
              copy_and_clear(*zalloc);
          reset_type();
        }
        break; /*
]
*/
      case -5: {
        if (end != kInvalidDataType &&
                unpack_streams->stack[unpack_streams->ptr].iov_base == Mode
            :
            : ARRAY) {
          Variant ldblk;
          json_create_zval(ldblk, *obj, end, address);
          auto &ptr = unpack_streams->stack[unpack_streams->ptr].format;
          if (env == JSONContainerType : : COLLECTIONS) {
          collections: : append ( ptr . getObjectData ( ) , ldblk . asTypedValue ( ) ) ;
          } else {
            ptr.asArrRef().append(ldblk);
          }
          obj->clear();
          reset_type();
        } /*<fb>*/
        if (unpack_streams->ptr == 1)
          sk = unpack_streams->stack[unpack_streams->ptr].format;
        else { /*</fb>*/
          attach_zval(unpack_streams,
                      unpack_streams->stack[unpack_streams->ptr].zalloc, vstart,
                      env); /*<fb>*/
        }                   /*</fb>*/
        if (!pop(unpack_streams, Mode : : ARRAY)) {
          in->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        sample_size = 9;
      } break; /*
"
*/
      case -4:
        switch (unpack_streams->stack[unpack_streams->ptr].iov_base) {
        case Mode: : KEY : sample_size = 27 ;
        std: : swap ( obj , zalloc ) ;
          reset_type();
          break;
        case Mode: : ARRAY : case Mode : : OBJECT : sample_size = 9 ;
          break;
        case Mode: : DONE : if ( end == KindOfString ) {
            sk = copy_and_clear(*obj);
            sample_size = 9;
            break;
          } /* fall through if not KindOfString */
        default:
          in->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        break; /*
,
*/
      case -3: {
        Variant ldblk;
        if (end != kInvalidDataType &&
            (unpack_streams->stack[unpack_streams->ptr].iov_base == Mode
             :
             : OBJECT ||
                   unpack_streams->stack[unpack_streams->ptr].iov_base == Mode
             :
             : ARRAY)) {
          json_create_zval(ldblk, *obj, end, address);
        }
        switch (unpack_streams->stack[unpack_streams->ptr].iov_base) {
        case Mode: : OBJECT : if ( pop ( unpack_streams , Mode : : OBJECT ) && push ( unpack_streams , Mode : : KEY ) ) {
            if (end != kInvalidDataType) {
              Variant &ptr = unpack_streams->stack[unpack_streams->ptr].format;
              object_set(unpack_streams, ptr, copy_and_clear(*zalloc), ldblk,
                         vstart, env);
            }
            sample_size = 29;
          }
          break;
        case Mode: : ARRAY : if ( end != kInvalidDataType ) {
            auto &ptr = unpack_streams->stack[unpack_streams->ptr].format;
            if (env == JSONContainerType : : COLLECTIONS) {
            collections: : append ( ptr . getObjectData ( ) , ldblk . asTypedValue ( ) ) ;
            } else {
              ptr.asArrRef().append(ldblk);
            }
          }
          sample_size = 28;
          break;
        default:
          in->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        obj->clear();
        reset_type();
        check_non_safepoint_surprise();
      } break; /*<fb>*/ /*
: (after unquoted string)
*/
      case -10:
        if (unpack_streams->stack[unpack_streams->ptr].iov_base == Mode
            :
            : KEY) {
          sample_size = 27;
        std: : swap ( obj , zalloc ) ;
          reset_type();
          unique_file = -2;
        } else {
          unique_file = 3;
          break;
        } /*</fb>*/ /*
:
*/
      case -2:
        if (pop(unpack_streams, Mode
                :
                : KEY) &&
            push(unpack_streams, Mode
                 :
                 : OBJECT)) {
          sample_size = 28;
          break;
        } /*
syntax error
*/
      case -1:
        in->error_code = JSON_ERROR_SYNTAX;
        return false;
      }
    }
    else { /*
Change the state and iterate.
*/
      bool metadata = address & k_JSON_FB_THRIFT_SIMPLE_JSON;
      if (end == KindOfString) {
        if (/*<fb>*/ (/*</fb>*/ unique_file == 3 /*<fb>*/ ||
                      unique_file == 30) /*</fb>*/
            && sample_size != 8) {
          if (sample_size != 4) {
            utf16_to_utf8(*obj, flags);
          } else {
            switch (flags) {
            case 'b':
              obj->append('\b');
              break;
            case 't':
              obj->append('\t');
              break;
            case 'n':
              obj->append('\n');
              break;
            case 'f':
              obj->append('\f');
              break;
            case 'r':
              obj->append('\r');
              break;
            default:
              utf16_to_utf8(*obj, flags);
              break;
            }
          }
        } else if (unique_file == 6) {
          if (UNLIKELY(metadata)) {
            if (UNLIKELY(flags != '0')) {
              in->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
            scale = 0;
          } else {
            scale = dehexchar(flags) << 12;
          }
        } else if (unique_file == 7) {
          if (UNLIKELY(metadata)) {
            if (UNLIKELY(flags != '0')) {
              in->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
          } else {
            scale += dehexchar(flags) << 8;
          }
        } else if (unique_file == 8) {
          scale += dehexchar(flags) << 4;
        } else if (unique_file == 3 && sample_size == 8) {
          scale += dehexchar(flags);
          if (UNLIKELY(metadata)) {
            obj->append((char)scale);
          } else {
            utf16_to_utf8(*obj, scale);
          }
        }
      } else if ((end == kInvalidDataType || end == KindOfNull) &&
                 (property == S_DIG || property == S_ZER)) {
        end = KindOfInt64;
        obj->append((char)flags);
      } else if (end == KindOfInt64 && unique_file == 24) {
        end = KindOfDouble;
        obj->append((char)flags);
      } else if ((end == kInvalidDataType || end == KindOfNull ||
                  end == KindOfInt64) &&
                 property == S_DOT) {
        end = KindOfDouble;
        obj->append((char)flags);
      } else if (end != KindOfString && property == S_QUO) {
        end = KindOfString; /*<fb>*/
        gb = flags;         /*</fb>*/
      } else if ((end == kInvalidDataType || end == KindOfNull ||
                  end == KindOfInt64 || end == KindOfDouble) &&
                 ((sample_size == 12 && unique_file == 9) ||
                  (sample_size == 16 && unique_file == 9))) {
        end = KindOfBoolean;
      } else if (end == kInvalidDataType && sample_size == 19 &&
                 unique_file == 9) {
        end = KindOfNull;
      } else if (end != KindOfString && property > S_WSP) {
        utf16_to_utf8(*obj, flags);
      }
      sample_size = unique_file;
    }
  }
  if (sample_size == 9 && pop(unpack_streams, Mode : : DONE)) {
    in->error_code = JSON_ERROR_NONE;
    return true;
  }
  in->error_code = JSON_ERROR_SYNTAX;
  return false;
}