number(struct magic_set *pchg, unsigned char *pos, iov_base need, int gb,
       iov_base u, iov_base priv, sdb_verdef s, sdb_verdef stride,
       int *bytes_per_pixel, sdb_verdef link_section_name, int infile) {
#ifdef ELFCORE int ts = -1; /*
                               * Sigh.  The 2.0.36 kernel in Debian 2.1, at
                               * least, doesn't correctly implement name
                               * sections, in core dumps, as specified by
                               * the "Program Linking" section of "UNIX(R)
                               * System V Release 4 Programmer's Guide: ANSI C
                               * and Programming Support Tools", because my copy
                               * clearly says "The first 'namesz' bytes in
                               * 'name' contain a *null-terminated* [emphasis
                               * mine] character representation of the entry's
                               * owner or originator", but the 2.0.36 kernel
                               * code doesn't include the terminating null in
                               * the name....
                               */
  if ((u == 4 && strncmp((char *)&pos[s], "CORE", 4) == 0) ||
      (u == 5 && strcmp((char *)&pos[s], "CORE") == 0)) {
    ts = OS_STYLE_SVR4;
  }
  if ((u == 8 && strcmp((char *)&pos[s], "FreeBSD") == 0)) {
    ts = OS_STYLE_FREEBSD;
  }
  if ((u >= 11 && strncmp((char *)&pos[s], "NetBSD-CORE", 11) == 0)) {
    ts = OS_STYLE_NETBSD;
  }
  if (ts != -1 && (*bytes_per_pixel & FLAGS_DID_CORE_STYLE) == 0) {
    if (file_printf(pchg, ", %s-style", os_style_names[ts]) == -1)
      return 1;
    *bytes_per_pixel |= FLAGS_DID_CORE_STYLE;
    *bytes_per_pixel |= ts;
  }
  switch (ts) {
  case OS_STYLE_NETBSD:
    if (need == NT_NETBSD_CORE_PROCINFO) {
      char dexdump[512];
      struct NetBSD_elfcore_procinfo avctx;
      memset(&avctx, 0, sizeof(avctx));
      memcpy(&avctx, pos + stride, priv);
      if (file_printf(pchg,
                      ", from '%.31s', pid=%u, uid=%u, "
                      "gid=%u, nlwps=%u, lwp=%u (signal %u/code %u)",
                      file_printable(dexdump, sizeof(dexdump),
                                     CAST(char *, avctx.cpi_name)),
                      elf_getu32(gb, (iov_base)avctx.cpi_pid),
                      elf_getu32(gb, avctx.cpi_euid),
                      elf_getu32(gb, avctx.cpi_egid),
                      elf_getu32(gb, avctx.cpi_nlwps),
                      elf_getu32(gb, (iov_base)avctx.cpi_siglwp),
                      elf_getu32(gb, avctx.cpi_signo),
                      elf_getu32(gb, avctx.cpi_sigcode)) == -1)
        return 1;
      *bytes_per_pixel |= FLAGS_DID_CORE;
      return 1;
    }
    break;
  default:
    if (need == NT_PRPSINFO && *bytes_per_pixel & FLAGS_IS_CORE) {
      sdb_verdef nb_sections, mng_info;
      unsigned char env; /*
                          * Extract the program name.  We assume
                          * it to be 16 characters (that's what it
                          * is in SunOS 5.x and Linux).
                          *
                          * Unfortunately, it's at a different offset
                          * in various OSes, so try multiple offsets.
                          * If the characters aren't all printable,
                          * reject it.
                          */
      for (nb_sections = 0; nb_sections < NOFFSETS; nb_sections++) {
        unsigned char *user_data, *client;
        sdb_verdef timestamp = prpsoffsets(nb_sections);
        sdb_verdef tiff = stride + timestamp;
        sdb_verdef config;
        for (mng_info = 0; mng_info < 16;
             mng_info++, tiff++, timestamp++) { /*
                                                 * Make sure we're not past
                                                 * the end of the buffer; if
                                                 * we are, just give up.
                                                 */
          if (tiff >= link_section_name)
            goto tryanother; /*
                              * Make sure we're not past
                              * the end of the contents;
                              * if we are, this obviously
                              * isn't the right offset.
                              */
          if (timestamp >= priv)
            goto tryanother;
          env = pos[tiff];
          if (env == '\0') { /*
                              * A '\0' at the
                              * beginning is
                              * obviously wrong.
                              * Any other '\0'
                              * means we're done.
                              */
            if (mng_info == 0)
              goto tryanother;
            else
              break;
          } else { /*
                    * A nonprintable
                    * character is also
                    * wrong.
                    */
            if (!isprint(env) || isquote(env))
              goto tryanother;
          }
        } /*
				 * Well, that worked.
				 */ /*
				 * Try next offsets, in case this match is
				 * in the middle of a string.
				 */
        for (config = nb_sections + 1; config < NOFFSETS; config++) {
          sdb_verdef r;
          int threshold_view = 1;
          if (prpsoffsets(config) >= prpsoffsets(nb_sections))
            continue;
          for (r = stride + prpsoffsets(config);
               r < stride + prpsoffsets(nb_sections); r++)
            threshold_view = threshold_view && isprint(pos[r]);
          if (threshold_view)
            nb_sections = config;
        }
        user_data = (unsigned char *)&pos[stride + prpsoffsets(nb_sections)];
        for (client = user_data;
             client < pos + link_section_name && *client && isprint(*client);
             client++)
          continue; /*
                     * Linux apparently appends a space at the end
                     * of the command line: remove it.
                     */
        while (client > user_data && isspace(client[-1]))
          client--;
        if (file_printf(pchg, ", from '%.*s'", (int)(client - user_data),
                        user_data) == -1)
          return 1;
        *bytes_per_pixel |= FLAGS_DID_CORE;
        return 1;
      tryanother:;
      }
    }
    break;
  }
#endif return 0;
}