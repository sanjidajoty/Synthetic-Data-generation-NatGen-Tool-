bool JSON_parser(
    Variant &max_value, const char *pdev, int green, bool const arg, int dev,
    int64_t
        read_property) { // No GC safepoints during JSON parsing, please. Code
                         // is not re-entrant. NoHandleSurpriseScope no_surprise
                         // ( SafepointFlags ) ; json_parser * scene = frame .
                         // get ( ) ; /* the parser state */ // Clear and reuse
                         // the thread-local string buffers. They are only freed
                         // if // they exceed kMaxPersistentStringBufferCapacity
                         // at exit or if the thread // is explicitly flushed
                         // (e.g., due to being idle). scene -> initSb ( green )
                         // ; if ( dev <= 0 ) { scene -> error_code = duration :
                         // : JSON_ERROR_DEPTH ; return false ; } SCOPE_EXIT
                         // dexdump { constexpr int
                         // kMaxPersistentStringBufferCapacity = 256 * 1024 ; if
                         // ( scene -> sb_cap >
                         // kMaxPersistentStringBufferCapacity ) scene ->
                         // flushSb ( ) ; } ; // SimpleParser only handles the
                         // most common set of options. Also, only use it // if
                         // its array nesting depth check is *more* restrictive
                         // than what the user // asks for, to ensure that the
                         // precise semantics of the general case is // applied
                         // for all nesting overflows. if ( arg && read_property
                         // == ( read_property & ( k_JSON_FB_LOOSE |
                         // k_JSON_FB_DARRAYS | k_JSON_FB_DARRAYS_AND_VARRAYS |
                         // k_JSON_FB_HACK_ARRAYS | k_JSON_FB_THRIFT_SIMPLE_JSON
                         // | k_JSON_FB_LEGACY_HACK_ARRAYS ) ) && dev >=
                         // SimpleParser : : kMaxArrayDepth && green <=
                         // RuntimeOption : : EvalSimpleJsonMaxLength &&
                         // SimpleParser : : TryParse ( pdev , green , scene ->
                         // tl_buffer . port , max_value ,
                         // get_container_type_from_options ( read_property ) ,
                         // read_property & k_JSON_FB_THRIFT_SIMPLE_JSON ) ) {
                         // return true ; } int oldval ; /* the next character
                         // */ int mr ; /* the next character class */ int
                         // header ; /* the next state */ int endp = 0 ;
                         // /*<fb>*/ bool const sections = read_property &
                         // k_JSON_FB_LOOSE ; JSONContainerType const
                         // compact_pixels = get_container_type_from_options (
                         // read_property ) ; int chunk = 0 ; int8_t const * tag
                         // ; int8_t const ( * avail_out ) [ 32 ] ; if (
                         // sections ) { tag = photometric ; avail_out = list ;
                         // } else { tag = rest ; avail_out = t2 ; } /*</fb>*/
                         // UncheckedBuffer * unknown1 = & scene -> sb_buf ;
                         // UncheckedBuffer * p_cp = & scene -> sb_key ;
                         // DataType min = kInvalidDataType ; unsigned short sa
                         // = 0 ; auto reset_type = [ & ] { min =
                         // kInvalidDataType ; } ; scene -> dev = dev ; // Since
                         // the stack is maintainined on a per request basis,
                         // for performance // reasons, it only makes sense to
                         // expand if necessary and cycles are wasted //
                         // contracting. Calls with a depth other than default
                         // should be rare. if ( dev > scene -> stack . size ( )
                         // ) { scene -> stack . resize ( dev ) ; } SCOPE_EXIT
                         // dexdump { if ( scene -> stack . empty ( ) ) return ;
                         // for ( int seg = 0 ; seg <= scene -> mark ; seg ++ )
                         // { scene -> stack [ seg ] . p_cp . reset ( ) ; scene
                         // -> stack [ seg ] . pchg . unset ( ) ; } scene ->
                         // mark = -1 ; } ; scene -> mark = scene -> l = -1 ;
                         // push ( scene , Mode : : DONE ) ; UTF8To16Decoder
                         // decoder ( pdev , green , sections ) ; for ( ; ; ) {
                         // oldval = decoder . decode ( ) ; // Fast-case most
                         // common transition: append a simple string character.
                         // if ( endp == 3 && min == KindOfString ) { while (
                         // oldval != '\"' && oldval != '\\' && oldval != '\''
                         // && oldval <= 127 && oldval >= ' ' ) { unknown1 ->
                         // append ( ( char ) oldval ) ; oldval = decoder .
                         // decode ( ) ; } } if ( oldval == UTF8_END ) break ;
                         // // UTF-8 decoding finishes successfully. if ( oldval
                         // == UTF8_ERROR ) { frame -> error_code =
                         // JSON_ERROR_UTF8 ; return false ; } assertx ( oldval
                         // >= 0 ) ; if ( ( oldval & 127 ) == oldval ) {
                         // /*<fb>*/ mr = tag [ oldval ] ; /*</fb>*/ if ( mr <=
                         // S_ERR ) { frame -> error_code = JSON_ERROR_CTRL_CHAR
                         // ; return false ; } } else { mr = S_ETC ; } /*
  Get the next state from the transition table.* / /*<fb>*/ header =
      avail_out[endp][mr];
  if (header == -4) {
    if (oldval != chunk) {
      header = 3;
    } else {
      chunk = 0;
    }
  }                   /*</fb>*/
  if (header < 0) {   /*
Perform one of the predefined actions.
*/
    switch (header) { /*
   empty }
 */
    case -9:          /*<fb>*/
      if (scene->l == 1)
        max_value = scene->stack[scene->l].pchg;
      else { /*</fb>*/
        attach_zval(scene, scene->stack[scene->l].p_cp, arg,
                    compact_pixels); /*<fb>*/
      }                              /*</fb>*/
      if (!pop(scene, Mode : : KEY)) {
        return false;
      }
      endp = 9;
      break; /*
{
*/
    case -8:
      if (!push(scene, Mode : : KEY)) {
        frame->error_code = JSON_ERROR_DEPTH;
        return false;
      }
      endp = 1;
      if (scene->l > 0) {
        Variant &l = scene->stack[scene->l].pchg; /*<fb>*/
        if (compact_pixels == JSONContainerType
            :
            : COLLECTIONS) { // stable_maps is meaningless l = found : :
                             // channels < c_Map > ( dexdump ) ; } else {
                             // /*</fb>*/ if ( ! arg ) { l = SystemLib : :
                             // AllocStdClassObject ( ) ; /* <fb> */ } else if (
                             // compact_pixels == JSONContainerType : :
                             // HACK_ARRAYS ) { l = Array : : CreateDict ( ) ; }
                             // else if ( compact_pixels == JSONContainerType :
                             // : DARRAYS || compact_pixels == JSONContainerType
                             // : : DARRAYS_AND_VARRAYS ) { l = Array : :
                             // CreateDArray ( ) ; /* </fb> */ } else if (
                             // compact_pixels == JSONContainerType : :
                             // LEGACY_HACK_ARRAYS ) { auto mem dexdump =
                             // staticEmptyDictArray ( ) -> copy ( ) ; mem ->
                             // setLegacyArray ( true ) ; l = mem ; } else { l =
                             // Array : : CreateDArray ( ) ; } /*<fb>*/ }
                             // /*</fb>*/ scene -> stack [ scene -> l ] . p_cp =
                             // copy_and_clear ( * p_cp ) ; reset_type ( ) ; }
                             // break ; /*
        }
      * / case -7: /*** BEGIN Facebook: json_utf8_loose ***/ /*
        If this is a trailing comma in an object definition,
        we're in Mode::KEY. In that case, throw that off the
        stack and restore Mode::OBJECT so that we pretend the
        trailing comma just didn't happen.
      */
        if (sections) {
          if (pop(scene, Mode : : KEY)) {
            push(scene, Mode : : OBJECT);
          }
        } /*** END Facebook: json_utf8_loose ***/
        if (min != kInvalidDataType && scene->stack[scene->l].sg == Mode
            :
            : OBJECT) {
          Variant diff;
          json_create_zval(diff, *unknown1, min, read_property);
          Variant &l = scene->stack[scene->l].pchg;
          object_set(scene, l, copy_and_clear(*p_cp), diff, arg,
                     compact_pixels);
          unknown1->clear();
          reset_type();
        } /*<fb>*/
        if (scene->l == 1)
          max_value = scene->stack[scene->l].pchg;
        else { /*</fb>*/
          attach_zval(scene, scene->stack[scene->l].p_cp, arg,
                      compact_pixels); /*<fb>*/
        }                              /*</fb>*/
        if (!pop(scene, Mode : : OBJECT)) {
          frame->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        endp = 9;
        break; /*
[
*/
      case -6:
        if (!push(scene, Mode : : ARRAY)) {
          frame->error_code = JSON_ERROR_DEPTH;
          return false;
        }
        endp = 2;
        if (scene->l > 0) {
          Variant &l = scene->stack[scene->l].pchg; /*<fb>*/
          if (compact_pixels == JSONContainerType : : COLLECTIONS) {
            l = found : : channels<c_Vector>(dexdump);
          } else if (compact_pixels == JSONContainerType : : HACK_ARRAYS) {
            l = Array : : CreateVec();
          } else if (compact_pixels == JSONContainerType
                     :
                     : DARRAYS_AND_VARRAYS) {
            l = Array : : CreateVArray();
          } else if (compact_pixels == JSONContainerType : : DARRAYS) {
            l = Array : : CreateDArray();
          } else if (compact_pixels == JSONContainerType
                     :
                     : LEGACY_HACK_ARRAYS) {
            auto mem dexdump = staticEmptyVecArray()->copy();
            mem->setLegacyArray(true);
            l = mem;
          } else {
            l = Array : : CreateDArray();
          } /*</fb>*/
          scene->stack[scene->l].p_cp = copy_and_clear(*p_cp);
          reset_type();
        }
        break; /*
]
*/
      case -5: {
        if (min != kInvalidDataType && scene->stack[scene->l].sg == Mode
            :
            : ARRAY) {
          Variant diff;
          json_create_zval(diff, *unknown1, min, read_property);
          auto &l = scene->stack[scene->l].pchg;
          if (compact_pixels == JSONContainerType : : COLLECTIONS) {
          collections: : append ( l . getObjectData ( ) , diff . asTypedValue ( ) ) ;
          } else {
            l.asArrRef().append(diff);
          }
          unknown1->clear();
          reset_type();
        } /*<fb>*/
        if (scene->l == 1)
          max_value = scene->stack[scene->l].pchg;
        else { /*</fb>*/
          attach_zval(scene, scene->stack[scene->l].p_cp, arg,
                      compact_pixels); /*<fb>*/
        }                              /*</fb>*/
        if (!pop(scene, Mode : : ARRAY)) {
          frame->error_code = JSON_ERROR_STATE_MISMATCH;
          return false;
        }
        endp = 9;
      } break; /*
"
*/
      case -4:
        switch (scene->stack[scene->l].sg) {
        case Mode: : KEY : endp = 27 ;
        std: : swap ( unknown1 , p_cp ) ;
          reset_type();
          break;
        case Mode: : ARRAY : case Mode : : OBJECT : endp = 9 ;
          break;
        case Mode: : DONE : if ( min == KindOfString ) {
            max_value = copy_and_clear(*unknown1);
            endp = 9;
            break;
          } /* fall through if not KindOfString */
        default:
          frame->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        break; /*
,
*/
      case -3: {
        Variant diff;
        if (min != kInvalidDataType &&
            (scene->stack[scene->l].sg == Mode
             :
             : OBJECT || scene->stack[scene->l].sg == Mode
             :
             : ARRAY)) {
          json_create_zval(diff, *unknown1, min, read_property);
        }
        switch (scene->stack[scene->l].sg) {
        case Mode: : OBJECT : if ( pop ( scene , Mode : : OBJECT ) && push ( scene , Mode : : KEY ) ) {
            if (min != kInvalidDataType) {
              Variant &l = scene->stack[scene->l].pchg;
              object_set(scene, l, copy_and_clear(*p_cp), diff, arg,
                         compact_pixels);
            }
            endp = 29;
          }
          break;
        case Mode: : ARRAY : if ( min != kInvalidDataType ) {
            auto &l = scene->stack[scene->l].pchg;
            if (compact_pixels == JSONContainerType : : COLLECTIONS) {
            collections: : append ( l . getObjectData ( ) , diff . asTypedValue ( ) ) ;
            } else {
              l.asArrRef().append(diff);
            }
          }
          endp = 28;
          break;
        default:
          frame->error_code = JSON_ERROR_SYNTAX;
          return false;
        }
        unknown1->clear();
        reset_type();
        check_non_safepoint_surprise();
      } break; /*<fb>*/ /*
: (after unquoted string)
*/
      case -10:
        if (scene->stack[scene->l].sg == Mode : : KEY) {
          endp = 27;
        std: : swap ( unknown1 , p_cp ) ;
          reset_type();
          header = -2;
        } else {
          header = 3;
          break;
        } /*</fb>*/ /*
:
*/
      case -2:
        if (pop(scene, Mode : : KEY) && push(scene, Mode : : OBJECT)) {
          endp = 28;
          break;
        } /*
syntax error
*/
      case -1:
        frame->error_code = JSON_ERROR_SYNTAX;
        return false;
      }
    }
    else { /*
Change the state and iterate.
*/
      bool noff = read_property & k_JSON_FB_THRIFT_SIMPLE_JSON;
      if (min == KindOfString) {
        if (/*<fb>*/ (/*</fb>*/ header == 3 /*<fb>*/ || header == 30) /*</fb>*/
            && endp != 8) {
          if (endp != 4) {
            utf16_to_utf8(*unknown1, oldval);
          } else {
            switch (oldval) {
            case 'b':
              unknown1->append('\b');
              break;
            case 't':
              unknown1->append('\t');
              break;
            case 'n':
              unknown1->append('\n');
              break;
            case 'f':
              unknown1->append('\f');
              break;
            case 'r':
              unknown1->append('\r');
              break;
            default:
              utf16_to_utf8(*unknown1, oldval);
              break;
            }
          }
        } else if (header == 6) {
          if (UNLIKELY(noff)) {
            if (UNLIKELY(oldval != '0')) {
              frame->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
            sa = 0;
          } else {
            sa = dehexchar(oldval) << 12;
          }
        } else if (header == 7) {
          if (UNLIKELY(noff)) {
            if (UNLIKELY(oldval != '0')) {
              frame->error_code = JSON_ERROR_SYNTAX;
              return false;
            }
          } else {
            sa += dehexchar(oldval) << 8;
          }
        } else if (header == 8) {
          sa += dehexchar(oldval) << 4;
        } else if (header == 3 && endp == 8) {
          sa += dehexchar(oldval);
          if (UNLIKELY(noff)) {
            unknown1->append((char)sa);
          } else {
            utf16_to_utf8(*unknown1, sa);
          }
        }
      } else if ((min == kInvalidDataType || min == KindOfNull) &&
                 (mr == S_DIG || mr == S_ZER)) {
        min = KindOfInt64;
        unknown1->append((char)oldval);
      } else if (min == KindOfInt64 && header == 24) {
        min = KindOfDouble;
        unknown1->append((char)oldval);
      } else if ((min == kInvalidDataType || min == KindOfNull ||
                  min == KindOfInt64) &&
                 mr == S_DOT) {
        min = KindOfDouble;
        unknown1->append((char)oldval);
      } else if (min != KindOfString && mr == S_QUO) {
        min = KindOfString; /*<fb>*/
        chunk = oldval;     /*</fb>*/
      } else if ((min == kInvalidDataType || min == KindOfNull ||
                  min == KindOfInt64 || min == KindOfDouble) &&
                 ((endp == 12 && header == 9) || (endp == 16 && header == 9))) {
        min = KindOfBoolean;
      } else if (min == kInvalidDataType && endp == 19 && header == 9) {
        min = KindOfNull;
      } else if (min != KindOfString && mr > S_WSP) {
        utf16_to_utf8(*unknown1, oldval);
      }
      endp = header;
    }
  }
  if (endp == 9 && pop(scene, Mode : : DONE)) {
    frame->error_code = JSON_ERROR_NONE;
    return true;
  }
  frame->error_code = JSON_ERROR_SYNTAX;
  return false;
}