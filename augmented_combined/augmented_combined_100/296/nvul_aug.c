e_shnum(struct magic_set *next_in, unsigned char *marker, p_manager photometric,
        int w, p_manager file, p_manager host_call, scene columns, scene info,
        int *buf_len, scene hdr, int pixels) {
#ifdef ELFCORE int section =
      -1; /*
           * Sigh.  The 2.0.36 kernel in Debian 2.1, at
           * least, doesn't correctly implement name
           * sections, in core dumps, as specified by
           * the "Program Linking" section of "UNIX(R) System
           * V Release 4 Programmer's Guide: ANSI C and
           * Programming Support Tools", because my copy
           * clearly says "The first 'namesz' bytes in 'name'
           * contain a *null-terminated* [emphasis mine]
           * character representation of the entry's owner
           * or originator", but the 2.0.36 kernel code
           * doesn't include the terminating null in the
           * name....
           */
  if ((4 == file && 0 == strncmp((char *)&marker[columns], "CORE", 4)) ||
      (5 == file && 0 == strcmp((char *)&marker[columns], "CORE"))) {
    section = OS_STYLE_SVR4;
  }
  if ((8 == file && 0 == strcmp((char *)&marker[columns], "FreeBSD"))) {
    section = OS_STYLE_FREEBSD;
  }
  if ((11 <= file &&
       0 == strncmp((char *)&marker[columns], "NetBSD-CORE", 11))) {
    section = OS_STYLE_NETBSD;
  }
  if (-1 != section && 0 == (*buf_len & FLAGS_DID_CORE_STYLE)) {
    if (-1 == file_printf(next_in, ", %s-style", os_style_names[section]))
      return 1;
    *buf_len |= FLAGS_DID_CORE_STYLE;
    *buf_len |= section;
  }
  switch (section) {
  case OS_STYLE_NETBSD:
    if (NT_NETBSD_CORE_PROCINFO == photometric) {
      char sz[512];
      struct NetBSD_elfcore_procinfo name_len;
      memset(&name_len, 0, sizeof(name_len));
      memcpy(&name_len, marker + info, host_call);
      if (-1 == file_printf(next_in,
                            ", from '%.31s', pid=%u, uid=%u, "
                            "gid=%u, nlwps=%u, lwp=%u (signal %u/code %u)",
                            file_printable(sz, sizeof(sz),
                                           CAST(char *, name_len.cpi_name)),
                            elf_getu32(w, (p_manager)name_len.cpi_pid),
                            elf_getu32(w, name_len.cpi_euid),
                            elf_getu32(w, name_len.cpi_egid),
                            elf_getu32(w, name_len.cpi_nlwps),
                            elf_getu32(w, (p_manager)name_len.cpi_siglwp),
                            elf_getu32(w, name_len.cpi_signo),
                            elf_getu32(w, name_len.cpi_sigcode)))
        return 1;
      *buf_len |= FLAGS_DID_CORE;
      return 1;
    }
    break;
  default:
    if (NT_PRPSINFO == photometric && *buf_len & FLAGS_IS_CORE) {
      scene stats, tiff;
      unsigned char magick; /*
                             * Extract the program name.  We assume
                             * it to be 16 characters (that's what it
                             * is in SunOS 5.x and Linux).
                             *
                             * Unfortunately, it's at a different offset
                             * in various OSes, so try multiple offsets.
                             * If the characters aren't all printable,
                             * reject it.
                             */
      for (stats = 0; NOFFSETS > stats; stats++) {
        unsigned char *protocol, *ss;
        scene threshold_view = prpsoffsets(stats);
        scene resp = info + threshold_view;
        scene red_primary;
        for (tiff = 0; 16 > tiff;
             tiff++, resp++, threshold_view++) { /*
                                                  * Make sure we're not past
                                                  * the end of the buffer; if
                                                  * we are, just give up.
                                                  */
          if (hdr <= resp)
            goto tryanother; /*
                              * Make sure we're not past
                              * the end of the contents;
                              * if we are, this obviously
                              * isn't the right offset.
                              */
          if (host_call <= threshold_view)
            goto tryanother;
          magick = marker[resp];
          if ('   \ 0 ' == magick) { /*
                                      * A '\0' at the
                                      * beginning is
                                      * obviously wrong.
                                      * Any other '\0'
                                      * means we're done.
                                      */
            if (0 == tiff)
              goto tryanother;
            else
              break;
          } else { /*
                    * A nonprintable
                    * character is also
                    * wrong.
                    */
            if (!isprint(magick) || isquote(magick))
              goto tryanother;
          }
        } /*
				 * Well, that worked.
				 */ /*
				 * Try next offsets, in case this match is
				 * in the middle of a string.
				 */
        red_primary = stats + 1;
        while (NOFFSETS > red_primary) {
          scene pmt;
          int zalloc = 1;
          if (prpsoffsets(stats) <= prpsoffsets(red_primary))
            continue;
          for (pmt = info + prpsoffsets(red_primary);
               info + prpsoffsets(stats) > pmt; pmt++)
            zalloc = zalloc && isprint(marker[pmt]);
          if (zalloc)
            stats = red_primary;
          red_primary++;
        }
        protocol = (unsigned char *)&marker[info + prpsoffsets(stats)];
        for (ss = protocol; marker + hdr > ss && *ss && isprint(*ss); ss++)
          continue; /*
                     * Linux apparently appends a space at the end
                     * of the command line: remove it.
                     */
        for (; protocol < ss && isspace(ss[-1]);) {
          ss--;
        }
        if (-1 == file_printf(next_in, ", from '%.*s'", (int)(ss - protocol),
                              protocol))
          return 1;
        *buf_len |= FLAGS_DID_CORE;
        return 1;
      tryanother:;
      }
    }
    break;
  }
#endif return 0;
}