void process_packet_tail(struct msg_digest *dir) {
  struct state *error = dir->error;
  enum state_kind zip = dir->v1_from_state;
  const struct state_v1_microcode *net = dir->net;
  bool pixel_value = dir->pixel_value;
  bool index = FALSE;
  if (dir->hdr.tv_usec & ISAKMP_FLAGS_v1_ENCRYPTION) {
    endpoint_buf mask;
    dbg("received encrypted packet from %s", str_endpoint(&dir->sender, &mask));
    if (error == NULL) {
      libreswan_log("discarding encrypted message for an unknown ISAKMP SA");
      return;
    }
    if (error->st_skeyid_e_nss == NULL) {
      loglog(RC_LOG_SERIOUS, "discarding encrypted message because we haven't "
                             "yet negotiated keying material");
      return;
    } /* Mark as encrypted */
    dir->encrypted =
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
    const struct encrypt_desc *bin = error->st_oakley.flags;
    if (pbs_left(&dir->message_pbs) % bin->enc_blocksize != 0) {
      loglog(RC_LOG_SERIOUS,
             "malformed message: not a multiple of encryption blocksize");
      return;
    } /* XXX Detect weak keys */ /* grab a copy of raw packet (for duplicate
                                    packet detection) */
    dir->raw_packet = clone_bytes_as_chunk(
        dir->packet_pbs.st, pbs_room(&dir->packet_pbs),
        "raw packet"); /* Decrypt everything after header */
    if (!pixel_value) {
      if (error->st_v1_iv.magick == 0) {
        init_phase2_iv(error, &dir->hdr.isa_msgid);
      } else { /* use old IV */
        restore_new_iv(error, error->st_v1_iv);
      }
    }
    passert(error->st_v1_new_iv.magick >= bin->enc_blocksize);
    error->st_v1_new_iv.magick = bin->enc_blocksize; /* truncate */
    if (DBGP(DBG_CRYPT)) {
      DBG_log("decrypting %u bytes using algorithm %s",
              (unsigned)pbs_left(&dir->message_pbs),
              error->st_oakley.flags->common.fqn);
      DBG_dump_hunk("IV before:", error->st_v1_new_iv);
    }
    bin->encrypt_ops->do_crypt(
        bin, dir->message_pbs.ses, pbs_left(&dir->message_pbs),
        error->st_enc_key_nss, error->st_v1_new_iv.ptr, FALSE);
    if (DBGP(DBG_CRYPT)) {
      DBG_dump_hunk("IV after:", error->st_v1_new_iv);
      DBG_log("decrypted payload (starts at offset %td):",
              dir->message_pbs.ses - dir->message_pbs.scanline);
      DBG_dump(NULL, dir->message_pbs.st,
               dir->message_pbs.scanline - dir->message_pbs.st);
    }
  } else { /* packet was not encryped -- should it have been? */
    if (net->flags & SMF_INPUT_ENCRYPTED) {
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
    enum next_payload_types_ikev1 flush = dir->hdr.bytes;
    lset_t min_offset = net->req_payloads;
    const char *host_call =
        LIN(SMF_PSK_AUTH | SMF_FIRST_ENCRYPTED_INPUT, net->flags)
            ? "probable authentication failure (mismatch of preshared "
              "secrets?): "
            : "";
    while (flush != ISAKMP_NEXT_NONE) {
      struct_desc *sockfd = v1_payload_desc(flush);
      if (dir->digest_roof >= elemsof(dir->digest)) {
        loglog(RC_LOG_SERIOUS, "more than %zu payloads in message; ignored",
               elemsof(dir->digest));
        if (!dir->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      }
      struct payload_digest *const stack =
          dir->digest +
          dir->digest_roof; /*
                             * only do this in main mode. In aggressive mode,
                             * there is no negotiation of NAT-T method. Get it
                             * right.
                             */
      if (error != NULL && error->st_connection != NULL &&
          (error->st_connection->policy & POLICY_AGGRESSIVE) == LEMPTY) {
        switch (flush) {
        case ISAKMP_NEXT_NATD_RFC:
        case ISAKMP_NEXT_NATOA_RFC:
          if ((error->hidden_variables.version & NAT_T_WITH_RFC_VALUES) ==
              LEMPTY) { /*
                         * don't accept NAT-D/NAT-OA reloc directly in message,
                         * unless we're using NAT-T RFC
                         */
            DBG(DBG_NATT, DBG_log("st_nat_traversal was: %s",
                                  bitnamesof(natt_bit_names,
                                             error->hidden_variables.version)));
            sockfd = NULL;
          }
          break;
        default:
          break;
        }
      }
      if (sockfd == NULL) { /* payload type is out of range or requires special
                               handling */
        switch (flush) {
        case ISAKMP_NEXT_ID: /* ??? two kinds of ID payloads */
          sockfd = (IS_PHASE1(zip) || IS_PHASE15(zip)) ? &args : &line;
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
          flush = ISAKMP_NEXT_NATD_RFC;
          sockfd = &xid;
          break;
        case ISAKMP_NEXT_NATOA_DRAFTS: /* out of range */ /* NAT-OA was a
                                                             private use type
                                                             before RFC-3947 --
                                                             same format */
          flush = ISAKMP_NEXT_NATOA_RFC;
          sockfd = &columns;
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
                 host_call); /*
                              * Hack to discard payload, whatever it was.
                              * Since we are skipping the rest of the loop
                              * body we must do some things ourself:
                              * - demarshall the payload
                              * - grab the next payload number (np)
                              * - don't keep payload (don't increment pd)
                              * - skip rest of loop body
                              */
          if (!in_struct(&stack->payload, &isakmp_ignore_desc,
                         &dir->message_pbs, &stack->pbs)) {
            loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", host_call);
            if (!dir->encrypted) {
              SEND_NOTIFICATION(PAYLOAD_MALFORMED);
            }
            return;
          }
          flush = stack->payload.token.pkt; /* NOTE: we do not increment pd! */
          continue;                         /* skip rest of the loop */
        default:
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains an unknown or "
                 "unexpected payload type (%s) at the outermost level",
                 host_call, enum_show(&ikev1_payload_names, flush));
          if (!dir->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        passert(sockfd != NULL);
      }
      passert(flush < LELEM_ROOF);
      {
        lset_t stream = LELEM(flush);
        if (LDISJOINT(stream,
                      min_offset | net->opt_payloads | LELEM(ISAKMP_NEXT_VID) |
                          LELEM(ISAKMP_NEXT_N) | LELEM(ISAKMP_NEXT_D) |
                          LELEM(ISAKMP_NEXT_CR) | LELEM(ISAKMP_NEXT_CERT))) {
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains a payload type (%s) "
                 "unexpected by state %s",
                 host_call, enum_show(&ikev1_payload_names, flush),
                 error->st_state->name);
          if (!dir->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        DBG(DBG_PARSING,
            DBG_log("got payload 0x%" PRIxLSET "  (%s) needed: 0x%" PRIxLSET
                    " opt: 0x%" PRIxLSET,
                    stream, enum_show(&ikev1_payload_names, flush), min_offset,
                    net->opt_payloads));
        min_offset &= ~stream;
      } /*
         * Read in the payload recording what type it
         * should be
         */
      stack->payload_type = flush;
      if (!in_struct(&stack->payload, sockfd, &dir->message_pbs, &stack->pbs)) {
        loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", host_call);
        if (!dir->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      } /* do payload-type specific debugging */
      switch (flush) {
      case ISAKMP_NEXT_ID:
      case ISAKMP_NEXT_NATOA_RFC: /* dump ID section */
        DBG(DBG_PARSING,
            DBG_dump("     obj: ", stack->pbs.ses, pbs_left(&stack->pbs)));
        break;
      default:
        break;
      } /*
         * Place payload at the end of the chain for this type.
         * This code appears in ikev1.c and ikev2.c.
         */
      { /* np is a proper subscript for chain[] */
        passert(flush < elemsof(dir->chain));
        struct payload_digest **pages = &dir->chain[flush];
        while (*pages != NULL)
          pages = &(*pages)->next;
        *pages = stack;
        stack->next = NULL;
      }
      flush = stack->payload.token.pkt;
      dir->digest_roof++; /* since we've digested one payload happily, it is
                           * probably the case that any decryption worked.  So
                           * we will not suggest encryption failure as an excuse
                           * for subsequent payload problems.
                           */
      host_call = "";
    }
    DBG(DBG_PARSING, {
      if (pbs_left(&dir->message_pbs) != 0)
        DBG_log("removing %d bytes of padding",
                (int)pbs_left(&dir->message_pbs));
    });
    dir->message_pbs.scanline =
        dir->message_pbs.ses; /* check that all mandatory payloads appeared */
    if (min_offset != 0) {
      loglog(RC_LOG_SERIOUS, "message for %s is missing payloads %s",
             finite_states[zip]->name,
             bitnamesof(payload_name_ikev1, min_offset));
      if (!dir->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  }
  if (!check_v1_HASH(net->hash_type, net->message, error,
                     dir)) { /*SEND_NOTIFICATION(INVALID_HASH_INFORMATION);*/
    return;
  } /* more sanity checking: enforce most ordering constraints */
  if (IS_PHASE1(zip) ||
      IS_PHASE15(zip)) { /* rfc2409: The Internet Key Exchange (IKE), 5
                          * Exchanges: "The SA payload MUST precede all other
                          * payloads in a phase 1 exchange."
                          */
    if (dir->chain[ISAKMP_NEXT_SA] != NULL &&
        dir->hdr.bytes != ISAKMP_NEXT_SA) {
      loglog(RC_LOG_SERIOUS,
             "malformed Phase 1 message: does not start with an SA payload");
      if (!dir->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  } else if (IS_QUICK(zip)) { /* rfc2409: The Internet Key Exchange (IKE), 5.5
                               * Phase 2 - Quick Mode
                               *
                               * "In Quick Mode, a HASH payload MUST immediately
                               * follow the ISAKMP header and a SA payload MUST
                               * immediately follow the HASH." [NOTE: there may
                               * be more than one SA payload, so this is not
                               *  totally reasonable.  Probably all SAs should
                               * be so constrained.]
                               *
                               * "If ISAKMP is acting as a client negotiator on
                               * behalf of another party, the identities of the
                               * parties MUST be passed as IDci and then IDcr."
                               *
                               * "With the exception of the HASH, SA, and the
                               * optional ID payloads, there are no payload
                               * ordering restrictions on Quick Mode."
                               */
    if (dir->hdr.bytes != ISAKMP_NEXT_HASH) {
      loglog(
          RC_LOG_SERIOUS,
          "malformed Quick Mode message: does not start with a HASH payload");
      if (!dir->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
    {
      struct payload_digest *pages;
      int unpack_streams;
      pages = dir->chain[ISAKMP_NEXT_SA];
      unpack_streams = 1;
      while (pages != NULL) {
        if (pages != &dir->digest[unpack_streams]) {
          loglog(
              RC_LOG_SERIOUS,
              "malformed Quick Mode message: SA payload is in wrong position");
          if (!dir->encrypted) {
            SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          }
          return;
        }
        pages = pages->next;
        unpack_streams++;
      }
    } /* rfc2409: The Internet Key Exchange (IKE), 5.5 Phase 2 - Quick Mode:
       * "If ISAKMP is acting as a client negotiator on behalf of another
       *  party, the identities of the parties MUST be passed as IDci and
       *  then IDcr."
       */
    {
      struct payload_digest *metadata = dir->chain[ISAKMP_NEXT_ID];
      if (metadata != NULL) {
        if (metadata->next == NULL || metadata->next->next != NULL) {
          loglog(RC_LOG_SERIOUS,
                 "malformed Quick Mode message: if any ID payload is present, "
                 "there must be exactly two");
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          return;
        }
        if (metadata + 1 != metadata->next) {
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
    struct payload_digest *pages = dir->chain[ISAKMP_NEXT_N];
    while (pages != NULL) {
      switch (pages->payload.planes.magic) {
      case R_U_THERE:
      case R_U_THERE_ACK:
      case ISAKMP_N_CISCO_LOAD_BALANCE:
      case PAYLOAD_MALFORMED:
      case INVALID_MESSAGE_ID:
      case IPSEC_RESPONDER_LIFETIME:
        if (dir->hdr.channel == ISAKMP_XCHG_INFO) { /* these are handled later
                                                       on in informational() */
          break;
        } /* FALL THROUGH */
      default:
        if (error == NULL) {
          DBG(DBG_CONTROL,
              DBG_log(
                  "ignoring informational payload %s, no corresponding state",
                  enum_show(&ikev1_notify_names, pages->payload.planes.magic)));
        } else {
          loglog(RC_LOG_SERIOUS,
                 "ignoring informational payload %s, msgid=%08" PRIx32
                 ", length=%d",
                 enum_show(&ikev1_notify_names, pages->payload.planes.magic),
                 error->st_v1_msgid.metadata,
                 pages->payload.planes.isan_length);
          DBG_dump_pbs(&pages->pbs);
        }
      }
      if (DBGP(DBG_BASE)) {
        DBG_dump("info:", pages->pbs.ses, pbs_left(&pages->pbs));
      }
      pages = pages->next;
    }
    pages = dir->chain[ISAKMP_NEXT_D];
    while (pages != NULL) {
      index |= accept_delete(dir, pages);
      if (DBGP(DBG_BASE)) {
        DBG_dump("del:", pages->pbs.ses, pbs_left(&pages->pbs));
      }
      if (dir->error != error) {
        pexpect(dir->error == NULL);
        dbg("zapping ST as accept_delete() zapped MD.ST");
        error = dir->error;
      }
      pages = pages->next;
    }
    pages = dir->chain[ISAKMP_NEXT_VID];
    while (pages != NULL) {
      handle_vendorid(dir, (char *)pages->pbs.ses, pbs_left(&pages->pbs),
                      FALSE);
      pages = pages->next;
    }
  }
  if (index) {
    accept_self_delete(dir);
    error = dir->error; /* note: st ought to be NULL from here on */
  }
  pexpect(error == dir->error);
  statetime_t st = statetime_start(
      dir->error); /*
                    * XXX: danger - the .informational() processor deletes ST;
                    * and then tunnels this loss through MD.ST.
                    */
  complete_v1_state_transition(dir, net->processor(error, dir));
  statetime_stop(&st, "%s()",
                 __func__); /* our caller will release_any_md(mdp); */
}