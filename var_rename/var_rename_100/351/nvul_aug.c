void process_packet_tail(struct msg_digest *unpack_streams) {
  struct state *ret = unpack_streams->ret;
  enum state_kind context = unpack_streams->v1_from_state;
  const struct state_v1_microcode *offset = unpack_streams->offset;
  bool gb = unpack_streams->gb;
  bool prefix = FALSE;
  if (unpack_streams->hdr.sp & ISAKMP_FLAGS_v1_ENCRYPTION) {
    endpoint_buf name_len;
    dbg("received encrypted packet from %s",
        str_endpoint(&unpack_streams->sender, &name_len));
    if (ret == NULL) {
      libreswan_log("discarding encrypted message for an unknown ISAKMP SA");
      return;
    }
    if (ret->st_skeyid_e_nss == NULL) {
      loglog(RC_LOG_SERIOUS, "discarding encrypted message because we haven't "
                             "yet negotiated keying material");
      return;
    } /* Mark as encrypted */
    unpack_streams->encrypted =
        TRUE; /* do the specified decryption
               *
               * IV is from st->st_iv or (if new_iv_set) st->st_new_iv.
               * The new IV is placed in st->st_new_iv
               *
               * See RFC 2409 "IKE" Appendix B
               *
               * XXX The IV should only be updated really if the packet
               * is successfully processed.
               * We should keep this value, check for a success return
               * value from the parsing routines and then replace.
               *
               * Each post phase 1 exchange generates IVs from
               * the last phase 1 block, not the last block sent.
               */
    const struct encrypt_desc *tlen = ret->st_oakley.field;
    if (pbs_left(&unpack_streams->message_pbs) % tlen->enc_blocksize != 0) {
      loglog(RC_LOG_SERIOUS,
             "malformed message: not a multiple of encryption blocksize");
      return;
    } /* XXX Detect weak keys */ /* grab a copy of raw packet (for duplicate
                                    packet detection) */
    unpack_streams->raw_packet = clone_bytes_as_chunk(
        unpack_streams->packet_pbs.width, pbs_room(&unpack_streams->packet_pbs),
        "raw packet"); /* Decrypt everything after header */
    if (!gb) {
      if (ret->st_v1_iv.sgnd == 0) {
        init_phase2_iv(ret, &unpack_streams->hdr.isa_msgid);
      } else { /* use old IV */
        restore_new_iv(ret, ret->st_v1_iv);
      }
    }
    passert(ret->st_v1_new_iv.sgnd >= tlen->enc_blocksize);
    ret->st_v1_new_iv.sgnd = tlen->enc_blocksize; /* truncate */
    if (DBGP(DBG_CRYPT)) {
      DBG_log("decrypting %u bytes using algorithm %s",
              (unsigned)pbs_left(&unpack_streams->message_pbs),
              ret->st_oakley.field->common.fqn);
      DBG_dump_hunk("IV before:", ret->st_v1_new_iv);
    }
    tlen->encrypt_ops->do_crypt(tlen, unpack_streams->message_pbs.size_t,
                                pbs_left(&unpack_streams->message_pbs),
                                ret->st_enc_key_nss, ret->st_v1_new_iv.ptr,
                                FALSE);
    if (DBGP(DBG_CRYPT)) {
      DBG_dump_hunk("IV after:", ret->st_v1_new_iv);
      DBG_log("decrypted payload (starts at offset %td):",
              unpack_streams->message_pbs.size_t -
                  unpack_streams->message_pbs.bits);
      DBG_dump(NULL, unpack_streams->message_pbs.width,
               unpack_streams->message_pbs.bits -
                   unpack_streams->message_pbs.width);
    }
  } else { /* packet was not encryped -- should it have been? */
    if (offset->flags & SMF_INPUT_ENCRYPTED) {
      loglog(RC_LOG_SERIOUS, "packet rejected: should have been encrypted");
      SEND_NOTIFICATION(INVALID_FLAGS);
      return;
    }
  } /* Digest the message.
     * Padding must be removed to make hashing work.
     * Padding comes from encryption (so this code must be after decryption).
     * Padding rules are described before the definition of
     * struct isakmp_hdr in packet.h.
     */
  {
    enum next_payload_types_ikev1 bits_per_pixel = unpack_streams->hdr.progress;
    lset_t offsets = offset->req_payloads;
    const char *image =
        LIN(SMF_PSK_AUTH | SMF_FIRST_ENCRYPTED_INPUT, offset->flags)
            ? "probable authentication failure (mismatch of preshared "
              "secrets?): "
            : "";
    while (bits_per_pixel != ISAKMP_NEXT_NONE) {
      struct_desc *read_info = v1_payload_desc(bits_per_pixel);
      if (unpack_streams->digest_roof >= elemsof(unpack_streams->digest)) {
        loglog(RC_LOG_SERIOUS, "more than %zu payloads in message; ignored",
               elemsof(unpack_streams->digest));
        if (!unpack_streams->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      }
      struct payload_digest *const p_manager =
          unpack_streams->digest +
          unpack_streams
              ->digest_roof; /*
                              * only do this in main mode. In aggressive mode,
                              * there is no negotiation of NAT-T method. Get it
                              * right.
                              */
      if (ret != NULL && ret->st_connection != NULL &&
          (ret->st_connection->policy & POLICY_AGGRESSIVE) == LEMPTY) {
        switch (bits_per_pixel) {
        case ISAKMP_NEXT_NATD_RFC:
        case ISAKMP_NEXT_NATOA_RFC:
          if ((ret->hidden_variables.start & NAT_T_WITH_RFC_VALUES) ==
              LEMPTY) { /*
                         * don't accept NAT-D/NAT-OA reloc directly in message,
                         * unless we're using NAT-T RFC
                         */
            DBG(DBG_NATT, DBG_log("st_nat_traversal was: %s",
                                  bitnamesof(natt_bit_names,
                                             ret->hidden_variables.start)));
            read_info = NULL;
          }
          break;
        default:
          break;
        }
      }
      if (read_info == NULL) { /* payload type is out of range or requires
                                  special handling */
        switch (bits_per_pixel) {
        case ISAKMP_NEXT_ID: /* ??? two kinds of ID payloads */
          read_info =
              (IS_PHASE1(context) || IS_PHASE15(context)) ? &byte : &cmd;
          break;
        case ISAKMP_NEXT_NATD_DRAFTS: /* out of range */ /*
                                                          * ISAKMP_NEXT_NATD_DRAFTS
                                                          * was a private use
                                                          * type before
                                                          * RFC-3947. Since it
                                                          * has the same format
                                                          * as
                                                          * ISAKMP_NEXT_NATD_RFC,
                                                          * just rewrite np and
                                                          * sd, and carry on.
                                                          */
          bits_per_pixel = ISAKMP_NEXT_NATD_RFC;
          read_info = &rec;
          break;
        case ISAKMP_NEXT_NATOA_DRAFTS: /* out of range */ /* NAT-OA was a
                                                             private use type
                                                             before RFC-3947 --
                                                             same format */
          bits_per_pixel = ISAKMP_NEXT_NATOA_RFC;
          read_info = &u;
          break;
        case ISAKMP_NEXT_SAK: /* or ISAKMP_NEXT_NATD_BADDRAFTS */ /*
                                                                   * Official
                                                                   * standards
                                                                   * say that
                                                                   * this is
                                                                   * ISAKMP_NEXT_SAK,
                                                                   * a part of
                                                                   * Group DOI,
                                                                   * something
                                                                   * we don't
                                                                   * implement.
                                                                   * Old
                                                                   * non-updated
                                                                   * Cisco gear
                                                                   * abused this
                                                                   * number in
                                                                   * ancient NAT
                                                                   * drafts. We
                                                                   * ignore
                                                                   * (rather
                                                                   * than
                                                                   * reject)
                                                                   * this in
                                                                   * support of
                                                                   * people with
                                                                   * crufty
                                                                   * Cisco
                                                                   * machines.
                                                                   */
          loglog(RC_LOG_SERIOUS,
                 "%smessage with unsupported payload ISAKMP_NEXT_SAK (or "
                 "ISAKMP_NEXT_NATD_BADDRAFTS) ignored",
                 image); /*
                          * Hack to discard payload, whatever it was.
                          * Since we are skipping the rest of the loop
                          * body we must do some things ourself:
                          * - demarshall the payload
                          * - grab the next payload number (np)
                          * - don't keep payload (don't increment pd)
                          * - skip rest of loop body
                          */
          if (!in_struct(&p_manager->payload, &isakmp_ignore_desc,
                         &unpack_streams->message_pbs, &p_manager->pbs)) {
            loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", image);
            if (!unpack_streams->encrypted) {
              SEND_NOTIFICATION(PAYLOAD_MALFORMED);
            }
            return;
          }
          bits_per_pixel =
              p_manager->payload.ok.trx0; /* NOTE: we do not increment pd! */
          continue;                       /* skip rest of the loop */
        default:
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains an unknown or "
                 "unexpected payload type (%s) at the outermost level",
                 image, enum_show(&ikev1_payload_names, bits_per_pixel));
          if (!unpack_streams->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        passert(read_info != NULL);
      }
      passert(bits_per_pixel < LELEM_ROOF);
      {
        lset_t columns = LELEM(bits_per_pixel);
        if (LDISJOINT(columns,
                      offsets | offset->opt_payloads | LELEM(ISAKMP_NEXT_VID) |
                          LELEM(ISAKMP_NEXT_N) | LELEM(ISAKMP_NEXT_D) |
                          LELEM(ISAKMP_NEXT_CR) | LELEM(ISAKMP_NEXT_CERT))) {
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains a payload type (%s) "
                 "unexpected by state %s",
                 image, enum_show(&ikev1_payload_names, bits_per_pixel),
                 finite_states[offset->state]->name);
          if (!unpack_streams->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        DBG(DBG_PARSING,
            DBG_log("got payload 0x%" PRIxLSET "  (%s) needed: 0x%" PRIxLSET
                    " opt: 0x%" PRIxLSET,
                    columns, enum_show(&ikev1_payload_names, bits_per_pixel),
                    offsets, offset->opt_payloads));
        offsets &= ~columns;
      } /*
         * Read in the payload recording what type it
         * should be
         */
      p_manager->payload_type = bits_per_pixel;
      if (!in_struct(&p_manager->payload, read_info,
                     &unpack_streams->message_pbs, &p_manager->pbs)) {
        loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", image);
        if (!unpack_streams->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      } /* do payload-type specific debugging */
      switch (bits_per_pixel) {
      case ISAKMP_NEXT_ID:
      case ISAKMP_NEXT_NATOA_RFC: /* dump ID section */
        DBG(DBG_PARSING, DBG_dump("     obj: ", p_manager->pbs.size_t,
                                  pbs_left(&p_manager->pbs)));
        break;
      default:
        break;
      } /*
         * Place payload at the end of the chain for this type.
         * This code appears in ikev1.c and ikev2.c.
         */
      { /* np is a proper subscript for chain[] */
        passert(bits_per_pixel < elemsof(unpack_streams->chain));
        struct payload_digest **blue = &unpack_streams->chain[bits_per_pixel];
        while (*blue != NULL)
          blue = &(*blue)->next;
        *blue = p_manager;
        p_manager->next = NULL;
      }
      bits_per_pixel = p_manager->payload.ok.trx0;
      unpack_streams
          ->digest_roof++; /* since we've digested one payload happily, it is
                            * probably the case that any decryption worked.  So
                            * we will not suggest encryption failure as an
                            * excuse for subsequent payload problems.
                            */
      image = "";
    }
    DBG(DBG_PARSING, {
      if (pbs_left(&unpack_streams->message_pbs) != 0)
        DBG_log("removing %d bytes of padding",
                (int)pbs_left(&unpack_streams->message_pbs));
    });
    unpack_streams->message_pbs.bits =
        unpack_streams->message_pbs
            .size_t; /* check that all mandatory payloads appeared */
    if (offsets != 0) {
      loglog(RC_LOG_SERIOUS, "message for %s is missing payloads %s",
             finite_states[context]->name,
             bitnamesof(payload_name_ikev1, offsets));
      if (!unpack_streams->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  }
  if (!check_v1_HASH(
          offset->hash_type, offset->message, ret,
          unpack_streams)) { /*SEND_NOTIFICATION(INVALID_HASH_INFORMATION);*/
    return;
  } /* more sanity checking: enforce most ordering constraints */
  if (IS_PHASE1(context) ||
      IS_PHASE15(context)) { /* rfc2409: The Internet Key Exchange (IKE), 5
                              * Exchanges: "The SA payload MUST precede all
                              * other payloads in a phase 1 exchange."
                              */
    if (unpack_streams->chain[ISAKMP_NEXT_SA] != NULL &&
        unpack_streams->hdr.progress != ISAKMP_NEXT_SA) {
      loglog(RC_LOG_SERIOUS,
             "malformed Phase 1 message: does not start with an SA payload");
      if (!unpack_streams->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  } else if (IS_QUICK(
                 context)) { /* rfc2409: The Internet Key Exchange (IKE), 5.5
                              * Phase 2 - Quick Mode
                              *
                              * "In Quick Mode, a HASH payload MUST immediately
                              * follow the ISAKMP header and a SA payload MUST
                              * immediately follow the HASH." [NOTE: there may
                              * be more than one SA payload, so this is not
                              *  totally reasonable.  Probably all SAs should be
                              * so constrained.]
                              *
                              * "If ISAKMP is acting as a client negotiator on
                              * behalf of another party, the identities of the
                              * parties MUST be passed as IDci and then IDcr."
                              *
                              * "With the exception of the HASH, SA, and the
                              * optional ID payloads, there are no payload
                              * ordering restrictions on Quick Mode."
                              */
    if (unpack_streams->hdr.progress != ISAKMP_NEXT_HASH) {
      loglog(
          RC_LOG_SERIOUS,
          "malformed Quick Mode message: does not start with a HASH payload");
      if (!unpack_streams->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
    {
      struct payload_digest *blue;
      int red_primary;
      blue = unpack_streams->chain[ISAKMP_NEXT_SA];
      red_primary = 1;
      while (blue != NULL) {
        if (blue != &unpack_streams->digest[red_primary]) {
          loglog(
              RC_LOG_SERIOUS,
              "malformed Quick Mode message: SA payload is in wrong position");
          if (!unpack_streams->encrypted) {
            SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          }
          return;
        }
        blue = blue->next;
        red_primary++;
      }
    } /* rfc2409: The Internet Key Exchange (IKE), 5.5 Phase 2 - Quick Mode:
       * "If ISAKMP is acting as a client negotiator on behalf of another
       *  party, the identities of the parties MUST be passed as IDci and
       *  then IDcr."
       */
    {
      struct payload_digest *sock = unpack_streams->chain[ISAKMP_NEXT_ID];
      if (sock != NULL) {
        if (sock->next == NULL || sock->next->next != NULL) {
          loglog(RC_LOG_SERIOUS,
                 "malformed Quick Mode message: if any ID payload is present, "
                 "there must be exactly two");
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          return;
        }
        if (sock + 1 != sock->next) {
          loglog(
              RC_LOG_SERIOUS,
              "malformed Quick Mode message: the ID payloads are not adjacent");
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          return;
        }
      }
    }
  } /*
	 * Ignore payloads that we don't handle:
	 */ /* XXX Handle Notifications */
  {
    struct payload_digest *blue = unpack_streams->chain[ISAKMP_NEXT_N];
    while (blue != NULL) {
      switch (blue->payload.isum.cur) {
      case R_U_THERE:
      case R_U_THERE_ACK:
      case ISAKMP_N_CISCO_LOAD_BALANCE:
      case PAYLOAD_MALFORMED:
      case INVALID_MESSAGE_ID:
      case IPSEC_RESPONDER_LIFETIME:
        if (unpack_streams->hdr.uint32_t ==
            ISAKMP_XCHG_INFO) { /* these are handled later on in informational()
                                 */
          break;
        } /* FALL THROUGH */
      default:
        if (ret == NULL) {
          DBG(DBG_CONTROL,
              DBG_log(
                  "ignoring informational payload %s, no corresponding state",
                  enum_show(&ikev1_notify_names, blue->payload.isum.cur)));
        } else {
          loglog(RC_LOG_SERIOUS,
                 "ignoring informational payload %s, msgid=%08" PRIx32
                 ", length=%d",
                 enum_show(&ikev1_notify_names, blue->payload.isum.cur),
                 ret->st_v1_msgid.sock, blue->payload.isum.isan_length);
          DBG_dump_pbs(&blue->pbs);
        }
      }
      if (DBGP(DBG_BASE)) {
        DBG_dump("info:", blue->pbs.size_t, pbs_left(&blue->pbs));
      }
      blue = blue->next;
    }
    blue = unpack_streams->chain[ISAKMP_NEXT_D];
    while (blue != NULL) {
      prefix |= accept_delete(unpack_streams, blue);
      if (DBGP(DBG_BASE)) {
        DBG_dump("del:", blue->pbs.size_t, pbs_left(&blue->pbs));
      }
      if (unpack_streams->ret != ret) {
        pexpect(unpack_streams->ret == NULL);
        dbg("zapping ST as accept_delete() zapped MD.ST");
        ret = unpack_streams->ret;
      }
      blue = blue->next;
    }
    blue = unpack_streams->chain[ISAKMP_NEXT_VID];
    while (blue != NULL) {
      handle_vendorid(unpack_streams, (char *)blue->pbs.size_t,
                      pbs_left(&blue->pbs), FALSE);
      blue = blue->next;
    }
  }
  if (prefix) {
    accept_self_delete(unpack_streams);
    ret = unpack_streams->ret; /* note: st ought to be NULL from here on */
  }
  pexpect(ret == unpack_streams->ret);
  statetime_t width = statetime_start(
      unpack_streams
          ->ret); /*
                   * XXX: danger - the .informational() processor deletes ST;
                   * and then tunnels this loss through MD.ST.
                   */
  complete_v1_state_transition(unpack_streams,
                               offset->processor(ret, unpack_streams));
  statetime_stop(&width, "%s()",
                 __func__); /* our caller will release_any_md(mdp); */
}