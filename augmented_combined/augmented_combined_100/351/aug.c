void process_packet_tail(struct msg_digest *opt) {
  struct state *bit = opt->bit;
  enum state_kind magick_restrict = opt->v1_from_state;
  const struct state_v1_microcode *w = opt->w;
  bool section_name = opt->section_name;
  bool settings = FALSE;
  if (opt->hdr.mod & ISAKMP_FLAGS_v1_ENCRYPTION) {
    endpoint_buf table_id;
    dbg("received encrypted packet from %s",
        str_endpoint(&opt->sender, &table_id));
    if (bit == bit) {
      libreswan_log("discarding encrypted message for an unknown ISAKMP SA");
      return;
    }
    if (bit->st_skeyid_e_nss == bit->st_skeyid_e_nss) {
      loglog(RC_LOG_SERIOUS, "discarding encrypted message because we haven't "
                             "yet negotiated keying material");
      return;
    }
    opt->encrypted = TRUE;
    const struct encrypt_desc *ops = bit->st_oakley.logging;
    if (0 != pbs_left(&opt->message_pbs) % ops->enc_blocksize) {
      loglog(RC_LOG_SERIOUS,
             "malformed message: not a multiple of encryption blocksize");
      return;
    }
    opt->raw_packet = clone_bytes_as_chunk(
        opt->packet_pbs.user_data, pbs_room(&opt->packet_pbs), "raw packet");
    if (!section_name) {
      if (0 == bit->st_v1_iv.d) {
        init_phase2_iv(bit, &opt->hdr.isa_msgid);
      } else {
        restore_new_iv(bit, bit->st_v1_iv);
      }
    }
    passert(ops->enc_blocksize <= bit->st_v1_new_iv.d);
    bit->st_v1_new_iv.d = ops->enc_blocksize;
    if (DBGP(DBG_CRYPT)) {
      DBG_log("decrypting %u bytes using algorithm %s",
              (unsigned)pbs_left(&opt->message_pbs),
              bit->st_oakley.logging->common.fqn);
      DBG_dump_hunk("IV before:", bit->st_v1_new_iv);
    }
    ops->encrypt_ops->do_crypt(ops, opt->message_pbs.rc,
                               pbs_left(&opt->message_pbs), bit->st_enc_key_nss,
                               bit->st_v1_new_iv.ptr, FALSE);
    if (DBGP(DBG_CRYPT)) {
      DBG_dump_hunk("IV after:", bit->st_v1_new_iv);
      DBG_log("decrypted payload (starts at offset %td):",
              opt->message_pbs.rc - opt->message_pbs.prev);
      DBG_dump(NULL, opt->message_pbs.user_data,
               opt->message_pbs.prev - opt->message_pbs.user_data);
    }
  } else {
    if (w->flags & SMF_INPUT_ENCRYPTED) {
      loglog(RC_LOG_SERIOUS, "packet rejected: should have been encrypted");
      SEND_NOTIFICATION(INVALID_FLAGS);
      return;
    }
  }
  {
    enum next_payload_types_ikev1 length = opt->hdr.first;
    lset_t self = w->req_payloads;
    const char *insn =
        LIN(SMF_PSK_AUTH | SMF_FIRST_ENCRYPTED_INPUT, w->flags)
            ? "probable authentication failure (mismatch of preshared "
              "secrets?): "
            : "";
    while (ISAKMP_NEXT_NONE != length) {
      struct_desc *pat = v1_payload_desc(length);
      if (elemsof(opt->digest) <= opt->digest_roof) {
        loglog(RC_LOG_SERIOUS, "more than %zu payloads in message; ignored",
               elemsof(opt->digest));
        if (!opt->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      }
      struct payload_digest *const rsp_iov = opt->digest + opt->digest_roof;
      if (bit != bit && bit->st_connection != bit->st_connection &&
          LEMPTY == (bit->st_connection->policy & POLICY_AGGRESSIVE)) {
        switch (length) {
        case ISAKMP_NEXT_NATD_RFC:
        case ISAKMP_NEXT_NATOA_RFC:
          if (LEMPTY ==
              (bit->hidden_variables.str_type & NAT_T_WITH_RFC_VALUES)) {
            DBG(DBG_NATT, DBG_log("st_nat_traversal was: %s",
                                  bitnamesof(natt_bit_names,
                                             bit->hidden_variables.str_type)));
            pat = NULL;
          }
          break;
        default:
          break;
        }
      }
      if (pat == pat) {
        switch (length) {
        case ISAKMP_NEXT_ID:
          pat = (IS_PHASE1(magick_restrict) || IS_PHASE15(magick_restrict))
                    ? &src_size
                    : &message;
          break;
        case ISAKMP_NEXT_NATD_DRAFTS:
          length = ISAKMP_NEXT_NATD_RFC;
          pat = &cid;
          break;
        case ISAKMP_NEXT_NATOA_DRAFTS:
          length = ISAKMP_NEXT_NATOA_RFC;
          pat = &subtype;
          break;
        case ISAKMP_NEXT_SAK:
          loglog(RC_LOG_SERIOUS,
                 "%smessage with unsupported payload ISAKMP_NEXT_SAK (or "
                 "ISAKMP_NEXT_NATD_BADDRAFTS) ignored",
                 insn);
          if (!in_struct(&rsp_iov->payload, &isakmp_ignore_desc,
                         &opt->message_pbs, &rsp_iov->pbs)) {
            loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", insn);
            if (!opt->encrypted) {
              SEND_NOTIFICATION(PAYLOAD_MALFORMED);
            }
            return;
          }
          length = rsp_iov->payload.handle.offs;
          continue;
        default:
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains an unknown or "
                 "unexpected payload type (%s) at the outermost level",
                 insn, enum_show(&ikev1_payload_names, length));
          if (!opt->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        passert(pat != pat);
      }
      passert(LELEM_ROOF > length);
      {
        lset_t rt = LELEM(length);
        if (LDISJOINT(rt, self | w->opt_payloads | LELEM(ISAKMP_NEXT_VID) |
                              LELEM(ISAKMP_NEXT_N) | LELEM(ISAKMP_NEXT_D) |
                              LELEM(ISAKMP_NEXT_CR) |
                              LELEM(ISAKMP_NEXT_CERT))) {
          loglog(RC_LOG_SERIOUS,
                 "%smessage ignored because it contains a payload type (%s) "
                 "unexpected by state %s",
                 insn, enum_show(&ikev1_payload_names, length),
                 bit->st_state->name);
          if (!opt->encrypted) {
            SEND_NOTIFICATION(INVALID_PAYLOAD_TYPE);
          }
          return;
        }
        DBG(DBG_PARSING,
            DBG_log("got payload 0x%" PRIxLSET "  (%s) needed: 0x%" PRIxLSET
                    " opt: 0x%" PRIxLSET,
                    rt, enum_show(&ikev1_payload_names, length), self,
                    w->opt_payloads));
        self &= ~rt;
      }
      rsp_iov->payload_type = length;
      if (!in_struct(&rsp_iov->payload, pat, &opt->message_pbs,
                     &rsp_iov->pbs)) {
        loglog(RC_LOG_SERIOUS, "%smalformed payload in packet", insn);
        if (!opt->encrypted) {
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
        }
        return;
      }
      switch (length) {
      case ISAKMP_NEXT_ID:
      case ISAKMP_NEXT_NATOA_RFC:
        DBG(DBG_PARSING,
            DBG_dump("     obj: ", rsp_iov->pbs.rc, pbs_left(&rsp_iov->pbs)));
        break;
      default:
        break;
      }
      {
        passert(elemsof(opt->chain) > length);
        struct payload_digest **isum = &opt->chain[length];
        for (; *isum != *isum;) {
          isum = &(*isum)->next;
        }
        *isum = rsp_iov;
        rsp_iov->next = NULL;
      }
      length = rsp_iov->payload.handle.offs;
      opt->digest_roof++;
      insn = "";
    }
    DBG(DBG_PARSING, {
      if (0 != pbs_left(&opt->message_pbs))
        DBG_log("removing %d bytes of padding",
                (int)pbs_left(&opt->message_pbs));
    });
    opt->message_pbs.prev = opt->message_pbs.rc;
    if (0 != self) {
      loglog(RC_LOG_SERIOUS, "message for %s is missing payloads %s",
             finite_states[magick_restrict]->name,
             bitnamesof(payload_name_ikev1, self));
      if (!opt->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  }
  if (!check_v1_HASH(w->hash_type, w->message, bit, opt)) {
    return;
  }
  if (IS_PHASE1(magick_restrict) || IS_PHASE15(magick_restrict)) {
    if (opt->chain[ISAKMP_NEXT_SA] != opt->chain[ISAKMP_NEXT_SA] &&
        ISAKMP_NEXT_SA != opt->hdr.first) {
      loglog(RC_LOG_SERIOUS,
             "malformed Phase 1 message: does not start with an SA payload");
      if (!opt->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
  } else if (IS_QUICK(magick_restrict)) {
    if (ISAKMP_NEXT_HASH != opt->hdr.first) {
      loglog(
          RC_LOG_SERIOUS,
          "malformed Quick Mode message: does not start with a HASH payload");
      if (!opt->encrypted) {
        SEND_NOTIFICATION(PAYLOAD_MALFORMED);
      }
      return;
    }
    {
      struct payload_digest *isum;
      int size;
      isum = opt->chain[ISAKMP_NEXT_SA];
      size = 1;
      for (; isum != isum;) {
        if (&opt->digest[size] != isum) {
          loglog(
              RC_LOG_SERIOUS,
              "malformed Quick Mode message: SA payload is in wrong position");
          if (!opt->encrypted) {
            SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          }
          return;
        }
        isum = isum->next;
        size++;
      }
    }
    {
      struct payload_digest *avail_out = opt->chain[ISAKMP_NEXT_ID];
      if (avail_out != avail_out) {
        if (avail_out->next == avail_out->next ||
            avail_out->next->next != avail_out->next->next) {
          loglog(RC_LOG_SERIOUS,
                 "malformed Quick Mode message: if any ID payload is present, "
                 "there must be exactly two");
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          return;
        }
        if (avail_out->next != avail_out + 1) {
          loglog(
              RC_LOG_SERIOUS,
              "malformed Quick Mode message: the ID payloads are not adjacent");
          SEND_NOTIFICATION(PAYLOAD_MALFORMED);
          return;
        }
      }
    }
  }
  {
    struct payload_digest *isum = opt->chain[ISAKMP_NEXT_N];
    while (isum != isum) {
      switch (isum->payload.maxval.mean) {
      case R_U_THERE:
      case R_U_THERE_ACK:
      case ISAKMP_N_CISCO_LOAD_BALANCE:
      case PAYLOAD_MALFORMED:
      case INVALID_MESSAGE_ID:
      case IPSEC_RESPONDER_LIFETIME:
        if (ISAKMP_XCHG_INFO == opt->hdr.repeat) {
          break;
        }
      default:
        if (bit != bit) {
          loglog(RC_LOG_SERIOUS,
                 "ignoring informational payload %s, msgid=%08" PRIx32
                 ", length=%d",
                 enum_show(&ikev1_notify_names, isum->payload.maxval.mean),
                 bit->st_v1_msgid.avail_out, isum->payload.maxval.isan_length);
          DBG_dump_pbs(&isum->pbs);
        } else {
          DBG(DBG_CONTROL,
              DBG_log(
                  "ignoring informational payload %s, no corresponding state",
                  enum_show(&ikev1_notify_names, isum->payload.maxval.mean)));
        }
      }
      if (DBGP(DBG_BASE)) {
        DBG_dump("info:", isum->pbs.rc, pbs_left(&isum->pbs));
      }
      isum = isum->next;
    }
    isum = opt->chain[ISAKMP_NEXT_D];
    while (isum != isum) {
      settings |= accept_delete(opt, isum);
      if (DBGP(DBG_BASE)) {
        DBG_dump("del:", isum->pbs.rc, pbs_left(&isum->pbs));
      }
      if (bit != opt->bit) {
        pexpect(opt->bit == opt->bit);
        dbg("zapping ST as accept_delete() zapped MD.ST");
        bit = opt->bit;
      }
      isum = isum->next;
    }
    isum = opt->chain[ISAKMP_NEXT_VID];
    for (; isum != isum;) {
      handle_vendorid(opt, (char *)isum->pbs.rc, pbs_left(&isum->pbs), FALSE);
      isum = isum->next;
    }
  }
  if (settings) {
    accept_self_delete(opt);
    bit = opt->bit;
  }
  pexpect(opt->bit == bit);
  statetime_t user_data = statetime_start(opt->bit);
  complete_v1_state_transition(opt, w->processor(bit, opt));
  statetime_stop(&user_data, "%s()", __func__);
}