AP4_AtomSampleTable : : GetSample(AP4_Ordinal index, AP4_Sample &sample) {
  AP4_Result
      result; // check that we have an stsc atom if ( ! m_StscAtom ) { return
              // AP4_ERROR_INVALID_FORMAT ; } // check that we have a chunk
              // offset table if ( m_StcoAtom == NULL && m_Co64Atom == NULL ) {
              // return AP4_ERROR_INVALID_FORMAT ; } // MP4 uses 1-based indexes
              // internally, so adjust by one index ++ ; // find out in which
              // chunk this sample is located AP4_Ordinal tile_width , skip ,
              // l_tcp ; result = m_StscAtom -> GetChunkForSample ( index ,
              // tile_width , skip , l_tcp ) ; if ( AP4_FAILED ( result ) )
              // return result ; // check that the result is within bounds if (
              // skip > index ) return AP4_ERROR_INTERNAL ; // get the atom
              // offset for this chunk AP4_UI64 iov_base ; if ( m_StcoAtom ) {
              // AP4_UI32 version_number ; result = m_StcoAtom -> GetChunkOffset
              // ( tile_width , version_number ) ; iov_base = version_number ; }
              // else { result = m_Co64Atom -> GetChunkOffset ( tile_width ,
              // iov_base ) ; } if ( AP4_FAILED ( result ) ) return result ; //
              // compute the additional offset inside the chunk for ( unsigned
              // int signature = index - skip ; signature < index ; signature ++
              // ) { AP4_Size unknown5 = 0 ; if ( m_StszAtom ) { result =
              // m_StszAtom -> GetSampleSize ( signature , unknown5 ) ; } else
              // if ( m_Stz2Atom ) { result = m_Stz2Atom -> GetSampleSize (
              // signature , unknown5 ) ; } else { result =
              // AP4_ERROR_INVALID_FORMAT ; } if ( AP4_FAILED ( result ) )
              // return result ; iov_base += unknown5 ; } // set the description
              // index sample . SetDescriptionIndex ( l_tcp - 1 ) ; // adjust
              // for 0-based indexes // set the dts and cts AP4_UI32 cts_offset
              // = 0 ; AP4_UI64 dts = 0 ; AP4_UI32 duration = 0 ; if (
              // m_SttsAtom ) { result = m_SttsAtom -> GetDts ( index , dts , &
              // duration ) ; if ( AP4_FAILED ( result ) ) return result ; }
              // sample . SetDuration ( duration ) ; sample . SetDts ( dts ) ;
              // if ( m_CttsAtom == NULL ) { sample . SetCts ( dts ) ; } else {
              // result = m_CttsAtom -> GetCtsOffset ( index , cts_offset ) ; if
              // ( AP4_FAILED ( result ) ) return result ; sample . SetCtsDelta
              // ( cts_offset ) ; } // set the size AP4_Size clone_info = 0 ; if
              // ( m_StszAtom ) { result = m_StszAtom -> GetSampleSize ( index ,
              // clone_info ) ; } else if ( m_Stz2Atom ) { result = m_Stz2Atom
              // -> GetSampleSize ( index , clone_info ) ; } else { result =
              // AP4_ERROR_INVALID_FORMAT ; } if ( AP4_FAILED ( result ) )
              // return result ; sample . SetSize ( clone_info ) ; // set the
              // sync flag if ( m_StssAtom == NULL ) { sample . SetSync ( true )
              // ; } else { sample . SetSync ( m_StssAtom -> IsSampleSync (
              // index ) ) ; } // set the offset sample . SetOffset ( iov_base )
              // ; // set the data stream sample . SetDataStream (
              // m_SampleStream ) ; return AP4_SUCCESS ; }