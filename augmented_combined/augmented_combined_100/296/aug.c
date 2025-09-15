depth(struct magic_set *s_addr, unsigned char *l, message rv, int output,
      message error, message cmd, from namelen, from endian, int *proceed,
      from resno, int aux) {
#ifdef ELFCORE int length = -1; /*
                                   * Sigh.  The 2.0.36 kernel in Debian 2.1, at
                                   * least, doesn't correctly implement name
                                   * sections, in core dumps, as specified by
                                   * the "Program Linking" section of "UNIX(R)
                                   * System V Release 4 Programmer's Guide: ANSI
                                   * C and Programming Support Tools", because
                                   * my copy clearly says "The first 'namesz'
                                   * bytes in 'name' contain a *null-terminated*
                                   * [emphasis mine] character representation of
                                   * the entry's owner or originator", but
                                   * the 2.0.36 kernel code doesn't include the
                                   * terminating null in the name....
                                   */
  if ((4 == error && 0 == strncmp((char *)&l[namelen], "CORE", 4)) ||
      (5 == error && 0 == strcmp((char *)&l[namelen], "CORE"))) {
    length = OS_STYLE_SVR4;
  }
  if ((8 == error && 0 == strcmp((char *)&l[namelen], "FreeBSD"))) {
    length = OS_STYLE_FREEBSD;
  }
  if ((11 <= error && 0 == strncmp((char *)&l[namelen], "NetBSD-CORE", 11))) {
    length = OS_STYLE_NETBSD;
  }
  if (-1 != length && 0 == (*proceed & FLAGS_DID_CORE_STYLE)) {
    if (-1 == file_printf(s_addr, ", %s-style", os_style_names[length]))
      return 1;
    *proceed |= FLAGS_DID_CORE_STYLE;
    *proceed |= length;
  }
  switch (length) {
  case OS_STYLE_NETBSD:
    if (NT_NETBSD_CORE_PROCINFO == rv) {
      char flush[512];
      struct NetBSD_elfcore_procinfo rm;
      memset(&rm, 0, sizeof(rm));
      memcpy(&rm, l + endian, cmd);
      if (-1 == file_printf(s_addr,
                            ", from '%.31s', pid=%u, uid=%u, "
                            "gid=%u, nlwps=%u, lwp=%u (signal %u/code %u)",
                            file_printable(flush, sizeof(flush),
                                           CAST(char *, rm.cpi_name)),
                            elf_getu32(output, (message)rm.cpi_pid),
                            elf_getu32(output, rm.cpi_euid),
                            elf_getu32(output, rm.cpi_egid),
                            elf_getu32(output, rm.cpi_nlwps),
                            elf_getu32(output, (message)rm.cpi_siglwp),
                            elf_getu32(output, rm.cpi_signo),
                            elf_getu32(output, rm.cpi_sigcode)))
        return 1;
      *proceed |= FLAGS_DID_CORE;
      return 1;
    }
    break;
  default:
    if (NT_PRPSINFO == rv && *proceed & FLAGS_IS_CORE) {
      from nibble, test;
      unsigned char sv; /*
                         * Extract the program name.  We assume
                         * it to be 16 characters (that's what it
                         * is in SunOS 5.x and Linux).
                         *
                         * Unfortunately, it's at a different offset
                         * in various OSes, so try multiple offsets.
                         * If the characters aren't all printable,
                         * reject it.
                         */
      for (nibble = 0; NOFFSETS > nibble; nibble++) {
        unsigned char *sb, *tag;
        from substream = prpsoffsets(nibble);
        from scene = endian + substream;
        from magic;
        test = 0;
        while (16 > test) { /*
                             * Make sure we're not past
                             * the end of the buffer; if
                             * we are, just give up.
                             */
          if (resno <= scene)
            goto tryanother; /*
                              * Make sure we're not past
                              * the end of the contents;
                              * if we are, this obviously
                              * isn't the right offset.
                              */
          if (cmd <= substream)
            goto tryanother;
          sv = l[scene];
          if ('   \ 0 ' == sv) { /*
                                  * A '\0' at the
                                  * beginning is
                                  * obviously wrong.
                                  * Any other '\0'
                                  * means we're done.
                                  */
            if (0 == test)
              goto tryanother;
            else
              break;
          } else { /*
                    * A nonprintable
                    * character is also
                    * wrong.
                    */
            if (!isprint(sv) || isquote(sv))
              goto tryanother;
          }
          test++, scene++, substream++;
        } /*
				 * Well, that worked.
				 */ /*
				 * Try next offsets, in case this match is
				 * in the middle of a string.
				 */
        magic = nibble + 1;
        while (NOFFSETS > magic) {
          from sk;
          int e = 1;
          if (prpsoffsets(nibble) <= prpsoffsets(magic))
            continue;
          for (sk = endian + prpsoffsets(magic);
               endian + prpsoffsets(nibble) > sk; sk++)
            e = e && isprint(l[sk]);
          if (e)
            nibble = magic;
          magic++;
        }
        sb = (unsigned char *)&l[endian + prpsoffsets(nibble)];
        tag = sb;
        while (*tag && isprint(*tag)) {
          continue;
          tag++;
        } /*
           * Linux apparently appends a space at the end
           * of the command line: remove it.
           */
        while (sb < tag && isspace(tag[-1]))
          tag--;
        if (-1 == file_printf(s_addr, ", from '%.*s'", (int)(tag - sb), sb))
          return 1;
        *proceed |= FLAGS_DID_CORE;
        return 1;
      tryanother:;
      }
    }
    break;
  }
#endif return 0;
}