csum(struct magic_set *string, unsigned char *si, link_section_name pair,
     int settings, link_section_name namesz, link_section_name e, vma ssl,
     vma shdr, int *flags, vma size, int clazz) {
#ifdef ELFCORE int os_style =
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
  if ((namesz == 4 && strncmp((char *)&si[ssl], "CORE", 4) == 0) ||
      (namesz == 5 && strcmp((char *)&si[ssl], "CORE") == 0)) {
    os_style = OS_STYLE_SVR4;
  }
  if ((namesz == 8 && strcmp((char *)&si[ssl], "FreeBSD") == 0)) {
    os_style = OS_STYLE_FREEBSD;
  }
  if ((namesz >= 11 && strncmp((char *)&si[ssl], "NetBSD-CORE", 11) == 0)) {
    os_style = OS_STYLE_NETBSD;
  }
  if (os_style != -1 && (*flags & FLAGS_DID_CORE_STYLE) == 0) {
    if (file_printf(string, ", %s-style", os_style_names[os_style]) == -1)
      return 1;
    *flags |= FLAGS_DID_CORE_STYLE;
    *flags |= os_style;
  }
  switch (os_style) {
  case OS_STYLE_NETBSD:
    if (pair == NT_NETBSD_CORE_PROCINFO) {
      char sbuf[512];
      struct NetBSD_elfcore_procinfo rm;
      memset(&rm, 0, sizeof(rm));
      memcpy(&rm, si + shdr, e);
      if (file_printf(
              string,
              ", from '%.31s', pid=%u, uid=%u, "
              "gid=%u, nlwps=%u, lwp=%u (signal %u/code %u)",
              file_printable(sbuf, sizeof(sbuf), CAST(char *, rm.cpi_name)),
              elf_getu32(settings, (link_section_name)rm.cpi_pid),
              elf_getu32(settings, rm.cpi_euid),
              elf_getu32(settings, rm.cpi_egid),
              elf_getu32(settings, rm.cpi_nlwps),
              elf_getu32(settings, (link_section_name)rm.cpi_siglwp),
              elf_getu32(settings, rm.cpi_signo),
              elf_getu32(settings, rm.cpi_sigcode)) == -1)
        return 1;
      *flags |= FLAGS_DID_CORE;
      return 1;
    }
    break;
  default:
    if (pair == NT_PRPSINFO && *flags & FLAGS_IS_CORE) {
      vma i, j;
      unsigned char red; /*
                          * Extract the program name.  We assume
                          * it to be 16 characters (that's what it
                          * is in SunOS 5.x and Linux).
                          *
                          * Unfortunately, it's at a different offset
                          * in various OSes, so try multiple offsets.
                          * If the characters aren't all printable,
                          * reject it.
                          */
      for (i = 0; i < NOFFSETS; i++) {
        unsigned char *dummy, *cp;
        vma compression = prpsoffsets(i);
        vma noffset = shdr + compression;
        vma k;
        for (j = 0; j < 16;
             j++, noffset++, compression++) { /*
                                               * Make sure we're not past
                                               * the end of the buffer; if
                                               * we are, just give up.
                                               */
          if (noffset >= size)
            goto tryanother; /*
                              * Make sure we're not past
                              * the end of the contents;
                              * if we are, this obviously
                              * isn't the right offset.
                              */
          if (compression >= e)
            goto tryanother;
          red = si[noffset];
          if (red == '\0') { /*
                              * A '\0' at the
                              * beginning is
                              * obviously wrong.
                              * Any other '\0'
                              * means we're done.
                              */
            if (j == 0)
              goto tryanother;
            else
              break;
          } else { /*
                    * A nonprintable
                    * character is also
                    * wrong.
                    */
            if (!isprint(red) || isquote(red))
              goto tryanother;
          }
        } /*
				 * Well, that worked.
				 */ /*
				 * Try next offsets, in case this match is
				 * in the middle of a string.
				 */
        for (k = i + 1; k < NOFFSETS; k++) {
          vma no;
          int adjust = 1;
          if (prpsoffsets(k) >= prpsoffsets(i))
            continue;
          for (no = shdr + prpsoffsets(k); no < shdr + prpsoffsets(i); no++)
            adjust = adjust && isprint(si[no]);
          if (adjust)
            i = k;
        }
        dummy = (unsigned char *)&si[shdr + prpsoffsets(i)];
        for (cp = dummy; *cp && isprint(*cp); cp++)
          continue; /*
                     * Linux apparently appends a space at the end
                     * of the command line: remove it.
                     */
        while (cp > dummy && isspace(cp[-1]))
          cp--;
        if (file_printf(string, ", from '%.*s'", (int)(cp - dummy), dummy) ==
            -1)
          return 1;
        *flags |= FLAGS_DID_CORE;
        return 1;
      tryanother:;
      }
    }
    break;
  }
#endif return 0;
}