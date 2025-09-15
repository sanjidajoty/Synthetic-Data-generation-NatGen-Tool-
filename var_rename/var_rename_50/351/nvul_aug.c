void process_packet_tail(struct msg_digest *md) {
  struct state *sgnd = md->sgnd;
  enum state_kind from_state = md->v1_from_state;
  const struct state_v1_microcode *smc = md->smc;
  bool new_iv_set = md->new_iv_set;
  bool pixel_info = FALSE;
  if (md->hdr.isa_flags & ISAKMP_FLAGS_v1_ENCRYPTION) {
    endpoint_buf section_name;
    dbg("received encrypted packet from %s",
        str_endpoint(&md->sender, &section_name));
    if (sgnd == NULL) {
      libreswan_log("discarding encrypted message for an unknown ISAKMP SA");
      return;
    }
    if (sgnd->st_skeyid_e_nss == NULL) {
      loglog(RC_LOG_SERIOUS, "discarding encrypted message because we haven't "
                             "yet negotiated keying material");
      return;
    } /* Mark as encrypted */
    md->encrypted =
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
    const struct encrypt_desc *mod = sgnd->st_oakley.req;
    if (pbs_left(&md->message_pbs) % mod->enc_blocksize != 0) {
      loglog(RC_LOG_SERIOUS,
             "malformed message: not a multiple of encryption blocksize");
      return;
    } /* XXX Detect weak keys */ /* grab a copy of raw packet (for duplicate
                                    packet detection) */
    md->raw_packet = clone_bytes_as_chunk(
        md->packet_pbs.start, pbs_room(&md->packet_pbs),
        "raw packet"); /* Decrypt everything after header */
    if (!new_iv_set) {
      if (sgnd->st_v1_iv.len == 0) {
        init_phase2_iv(sgnd, &md->hdr.isa_msgid);
      } else { /* use old IV */
        restore_new_iv(sgnd, sgnd->st_v1_iv);
      }
    }
    passert(sgnd->st_v1_new_iv.len >= mod->enc_blocksize);
    sgnd->st_v1_new_iv.len = mod->enc_blocksize; /* truncate */
    if (DBGP(DBG_CRYPT)) {
      DBG_log("decrypting %u bytes using algorithm %s",
              (unsigned)pbs_left(&md->message_pbs),
              sgnd->st_oakley.req->common.fqn);
      DBG_dump_hunk("IV before:", sgnd->st_v1_new_iv);
    }
    mod->encrypt_ops->do_crypt(mod, md->message_pbs.xid,
                               pbs_left(&md->message_pbs), sgnd->st_enc_key_nss,
                               sgnd->st_v1_new_iv.ptr, FALSE);
    if (DBGP(DBG_CRYPT)) {
      DBG_dump_hunk("IV after:", sgnd->st_v1_new_iv);
      DBG_log("decrypted payload (starts at offset %td):",
              md->message_pbs.xid - md->message_pbs.roof);
      DBG_dump(NULL, md->message_pbs.start,
               md->message_pbs.roof - md->message_pbs.start);
    }
  } else { /* packet was not encryped -- should it have been? */
    if (smc->flags & SMF_INPUT_ENCRYPTED) {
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
    enum next_payload_types_ikev1 st = md->hdr.sa;
    lset_t needed = smc->req_payloads;
    const char *minlen =
        LIN(SMF_PSK_AUTH | SMF_FIRST_ENCRYPTED_INPUT, smc->flags)
            ? "probable authentication failure (mismatch of preshared "
              "secrets?): "
            : "";
    while (st != ISAKMP_NEXT_NONE) {
      struct_desc *sd = v1_payload_desc(st);
      if (md->digest_roof >= elemsof(md->digest)) {
        loglog(RC_LOG_SERIOUS, "more than %zu payloads in message; ignored",
               elemsof(md->digest));
        if (!md->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      }
      struct payload_digest *const sample_size =
          md->digest +
          md->digest_roof; /*
                            * only do this in main mode. In aggressive mode,
                            * there is no negotiation of NAT-T method. Get it
                            * right.
                            */
      if (sgnd != NULL && sgnd->st_connection != NULL &&
          (sgnd->st_connection->policy & POLICY_AGGRESSIVE) == LEMPTY) {
        switch (st) {
        case ISAKMP_NEXT_NATD_RFC:
        case ISAKMP_NEXT_NATOA_RFC:
          if ((sgnd->hidden_variables.st_nat_traversal &
               NAT_T_WITH_RFC_VALUES) ==
              LEMPTY) { /*
                         * don't accept NAT-D/NAT-OA reloc directly in message,
                         * unless we're using NAT-T RFC
                         */
            DBG(DBG_NATT,
                DBG_log("st_nat_traversal was: %s",
                        bitnamesof(natt_bit_names,
                                   sgnd->hidden_variables.st_nat_traversal)));
            sd = NULL;
          }
          break;
        default:
          break;
        }
      }
      if (sd == NULL) { /* payload type is out of range or requires special
                           handling */
        switch (st) {
        case ISAKMP_NEXT_ID: /* ??? two kinds of ID payloads */
          sd = (IS_PHASE1(from_state) || IS_PHASE15(from_state))
                   ? &isakmp_identification_desc
                   : &isakmp_ipsec_identification_desc;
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
          st = ISAKMP_NEXT_NATD_RFC;
          sd = &vda_name;
          break;
        case ISAKMP_NEXT_NATOA_DRAFTS: /* out of range */ /* NAT-OA was a
                                                             private use type
                                                             before RFC-3947 --
                                                             same format */
          st = ISAKMP_NEXT_NATOA_RFC;
          sd = &isakmp_nat_oa_drafts;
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
                 minlen); /*
                           * Hack to discard payload, whatever it was.
                           * Since we are skipping the rest of the loop
                           * body we must do some things ourself:
                           * - demarshall the payload
                           * - grab the next payload number (np)
                           * - don't keep payload (don't increment pd)
                           * - skip rest of loop body
                           */
          if (!in_struct(&sample_size->payload, &isakmp_ignore_desc,
                         &md->message_pbs, &sample_size->pbs)) {
            loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", minlen);
            if (!md->encrypted) {
              SEND_NOTIFICATION(PAYLOAD_MALFORMED);
            }
            return;
          }
          st = sample_size->payload.suffix_len
                   .str_start; /* NOTE: we do not increment pd! */
          continue;            /* skip rest of the loop */
        default:
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains an unknown or "
                 "unexpected payload type (%s) at the outermost level",
                 minlen, enum_show(&ikev1_payload_names, st));
          if (!md->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        passert(sd != NULL);
      }
      passert(st < LELEM_ROOF);
      {
        lset_t s = LELEM(st);
        if (LDISJOINT(s, needed | smc->opt_payloads | LELEM(ISAKMP_NEXT_VID) |
                             LELEM(ISAKMP_NEXT_N) | LELEM(ISAKMP_NEXT_D) |
                             LELEM(ISAKMP_NEXT_CR) | LELEM(ISAKMP_NEXT_CERT))) {
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains a payload type (%s) "
                 "unexpected by state %s",
                 minlen, enum_show(&ikev1_payload_names, st),
                 finite_states[smc->state]->name);
          if (!md->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        DBG(DBG_PARSING,
            DBG_log("got payload 0x%" PRIxLSET "  (%s) needed: 0x%" PRIxLSET
                    " opt: 0x%" PRIxLSET,
                    s, enum_show(&ikev1_payload_names, st), needed,
                    smc->opt_payloads));
        needed &= ~s;
      } /*
         * Read in the payload recording what type it
         * should be
         */
      sample_size->payload_type = st;
      if (!in_struct(&sample_size->payload, sd, &md->message_pbs,
                     &sample_size->pbs)) {
        loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", minlen);
        if (!md->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      } /* do payload-type specific debugging */
      switch (st) {
      case ISAKMP_NEXT_ID:
      case ISAKMP_NEXT_NATOA_RFC: /* dump ID section */
        DBG(DBG_PARSING, DBG_dump("     obj: ", sample_size->pbs.xid,
                                  pbs_left(&sample_size->pbs)));
        break;
      default:
        break;
      } /*
         * Place payload at the end of the chain for this type.
         * This code appears in ikev1.c and ikev2.c.
         */
      { /* np is a proper subscript for chain[] */
        passert(st < elemsof(md->chain));
        struct payload_digest **bits_per_pixel = &md->chain[st];
        while (*bits_per_pixel != NULL)
          bits_per_pixel = &(*bits_per_pixel)->next;
        *bits_per_pixel = sample_size;
        sample_size->next = NULL;
      }
      st = sample_size->payload.suffix_len.str_start;
      md->digest_roof++; /* since we've digested one payload happily, it is
                          * probably the case that any decryption worked.  So we
                          * will not suggest encryption failure as an excuse for
                          * subsequent payload problems.
                          */
      minlen = "";
    }
    DBG(DBG_PARSING, {
      if (pbs_left(&md->message_pbs) != 0)
        DBG_log("removing %d bytes of padding",
                (int)pbs_left(&md->message_pbs));
    });
    md->message_pbs.roof =
        md->message_pbs.xid; /* check that all mandatory payloads appeared */
    if (needed != 0) {
      loglog(RC_LOG_SERIOUS, "message for %s is missing payloads %s",
             finite_states[from_state]->name,
             bitnamesof(payload_name_ikev1, needed));
      if (!md->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  }
  if (!check_v1_HASH(smc->hash_type, smc->message, sgnd,
                     md)) { /*SEND_NOTIFICATION(INVALID_HASH_INFORMATION);*/
    return;
  } /* more sanity checking: enforce most ordering constraints */
  if (IS_PHASE1(from_state) ||
      IS_PHASE15(from_state)) { /* rfc2409: The Internet Key Exchange (IKE), 5
                                 * Exchanges: "The SA payload MUST precede all
                                 * other payloads in a phase 1 exchange."
                                 */
    if (md->chain[ISAKMP_NEXT_SA] != NULL && md->hdr.sa != ISAKMP_NEXT_SA) {
      loglog(RC_LOG_SERIOUS,
             "malformed Phase 1 message: does not start with an SA payload");
      if (!md->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  } else if (IS_QUICK(
                 from_state)) { /* rfc2409: The Internet Key Exchange (IKE), 5.5
                                 * Phase 2 - Quick Mode
                                 *
                                 * "In Quick Mode, a HASH payload MUST
                                 * immediately follow the ISAKMP header and a SA
                                 * payload MUST immediately follow the HASH."
                                 * [NOTE: there may be more than one SA payload,
                                 * so this is not totally reasonable.  Probably
                                 * all SAs should be so constrained.]
                                 *
                                 * "If ISAKMP is acting as a client negotiator
                                 * on behalf of another party, the identities of
                                 * the parties MUST be passed as IDci and then
                                 * IDcr."
                                 *
                                 * "With the exception of the HASH, SA, and the
                                 * optional ID payloads, there are no payload
                                 * ordering restrictions on Quick Mode."
                                 */
    if (md->hdr.sa != ISAKMP_NEXT_HASH) {
      loglog(
          RC_LOG_SERIOUS,
          "malformed Quick Mode message: does not start with a HASH payload");
      if (!md->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
    {
      struct payload_digest *bits_per_pixel;
      int col;
      bits_per_pixel = md->chain[ISAKMP_NEXT_SA];
      col = 1;
      while (bits_per_pixel != NULL) {
        if (bits_per_pixel != &md->digest[col]) {
          loglog(
              RC_LOG_SERIOUS,
              "malformed Quick Mode message: SA payload is in wrong position");
          if (!md->encrypted) {
            SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          }
          return;
        }
        bits_per_pixel = bits_per_pixel->next;
        col++;
      }
    } /* rfc2409: The Internet Key Exchange (IKE), 5.5 Phase 2 - Quick Mode:
       * "If ISAKMP is acting as a client negotiator on behalf of another
       *  party, the identities of the parties MUST be passed as IDci and
       *  then IDcr."
       */
    {
      struct payload_digest *id = md->chain[ISAKMP_NEXT_ID];
      if (id != NULL) {
        if (id->next == NULL || id->next->next != NULL) {
          loglog(RC_LOG_SERIOUS,
                 "malformed Quick Mode message: if any ID payload is present, "
                 "there must be exactly two");
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          return;
        }
        if (id + 1 != id->next) {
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
    struct payload_digest *bits_per_pixel = md->chain[ISAKMP_NEXT_N];
    while (bits_per_pixel != NULL) {
      switch (bits_per_pixel->payload.notification.vma) {
      case R_U_THERE:
      case R_U_THERE_ACK:
      case ISAKMP_N_CISCO_LOAD_BALANCE:
      case PAYLOAD_MALFORMED:
      case INVALID_MESSAGE_ID:
      case IPSEC_RESPONDER_LIFETIME:
        if (md->hdr.group == ISAKMP_XCHG_INFO) { /* these are handled later on
                                                    in informational() */
          break;
        } /* FALL THROUGH */
      default:
        if (sgnd == NULL) {
          DBG(DBG_CONTROL,
              DBG_log(
                  "ignoring informational payload %s, no corresponding state",
                  enum_show(&ikev1_notify_names,
                            bits_per_pixel->payload.notification.vma)));
        } else {
          loglog(RC_LOG_SERIOUS,
                 "ignoring informational payload %s, msgid=%08" PRIx32
                 ", length=%d",
                 enum_show(&ikev1_notify_names,
                           bits_per_pixel->payload.notification.vma),
                 sgnd->st_v1_msgid.id,
                 bits_per_pixel->payload.notification.isan_length);
          DBG_dump_pbs(&bits_per_pixel->pbs);
        }
      }
      if (DBGP(DBG_BASE)) {
        DBG_dump("info:", bits_per_pixel->pbs.xid,
                 pbs_left(&bits_per_pixel->pbs));
      }
      bits_per_pixel = bits_per_pixel->next;
    }
    bits_per_pixel = md->chain[ISAKMP_NEXT_D];
    while (bits_per_pixel != NULL) {
      pixel_info |= accept_delete(md, bits_per_pixel);
      if (DBGP(DBG_BASE)) {
        DBG_dump("del:", bits_per_pixel->pbs.xid,
                 pbs_left(&bits_per_pixel->pbs));
      }
      if (md->sgnd != sgnd) {
        pexpect(md->sgnd == NULL);
        dbg("zapping ST as accept_delete() zapped MD.ST");
        sgnd = md->sgnd;
      }
      bits_per_pixel = bits_per_pixel->next;
    }
    bits_per_pixel = md->chain[ISAKMP_NEXT_VID];
    while (bits_per_pixel != NULL) {
      handle_vendorid(md, (char *)bits_per_pixel->pbs.xid,
                      pbs_left(&bits_per_pixel->pbs), FALSE);
      bits_per_pixel = bits_per_pixel->next;
    }
  }
  if (pixel_info) {
    accept_self_delete(md);
    sgnd = md->sgnd; /* note: st ought to be NULL from here on */
  }
  pexpect(sgnd == md->sgnd);
  statetime_t start = statetime_start(
      md->sgnd); /*
                  * XXX: danger - the .informational() processor deletes ST;
                  * and then tunnels this loss through MD.ST.
                  */
  complete_v1_state_transition(md, smc->processor(sgnd, md));
  statetime_stop(&start, "%s()",
                 __func__); /* our caller will release_any_md(mdp); */
}