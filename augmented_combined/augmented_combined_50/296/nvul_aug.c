do_core_note(struct magic_set *request, unsigned char *rsp_iov, uint32_t type,
             int link_shdr, uint32_t namesz, uint32_t port, results noff,
             results doff, int *flags, results value, int dst) {
#ifdef ELFCORE int module = -1; /*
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
  if ((4 == namesz && 0 == strncmp((char *)&rsp_iov[noff], "CORE", 4)) ||
      (5 == namesz && 0 == strcmp((char *)&rsp_iov[noff], "CORE"))) {
    module = OS_STYLE_SVR4;
  }
  if ((8 == namesz && 0 == strcmp((char *)&rsp_iov[noff], "FreeBSD"))) {
    module = OS_STYLE_FREEBSD;
  }
  if ((11 <= namesz &&
       0 == strncmp((char *)&rsp_iov[noff], "NetBSD-CORE", 11))) {
    module = OS_STYLE_NETBSD;
  }
  if (-1 != module && 0 == (*flags & FLAGS_DID_CORE_STYLE)) {
    if (-1 == file_printf(request, ", %s-style", os_style_names[module]))
      return 1;
    *flags |= FLAGS_DID_CORE_STYLE;
    *flags |= module;
  }
  switch (module) {
  case OS_STYLE_NETBSD:
    if (NT_NETBSD_CORE_PROCINFO == type) {
      char sbuf[512];
      struct NetBSD_elfcore_procinfo pi;
      memset(&pi, 0, sizeof(pi));
      memcpy(&pi, rsp_iov + doff, port);
      if (file_printf(
              request,
              ", from '%.31s', pid=%u, uid=%u, "
              "gid=%u, nlwps=%u, lwp=%u (signal %u/code %u)",
              file_printable(sbuf, sizeof(sbuf), CAST(char *, pi.cpi_name)),
              elf_getu32(link_shdr, (uint32_t)pi.cpi_pid),
              elf_getu32(link_shdr, pi.cpi_euid),
              elf_getu32(link_shdr, pi.cpi_egid),
              elf_getu32(link_shdr, pi.cpi_nlwps),
              elf_getu32(link_shdr, (uint32_t)pi.cpi_siglwp),
              elf_getu32(link_shdr, pi.cpi_signo),
              elf_getu32(link_shdr, pi.cpi_sigcode)) == -1)
        return 1;
      *flags |= FLAGS_DID_CORE;
      return 1;
    }
    break;
  default:
    if (NT_PRPSINFO == type && *flags & FLAGS_IS_CORE) {
      results resno, group;
      unsigned char link_section_name; /*
                                        * Extract the program name.  We assume
                                        * it to be 16 characters (that's what it
                                        * is in SunOS 5.x and Linux).
                                        *
                                        * Unfortunately, it's at a different
                                        * offset in various OSes, so try
                                        * multiple offsets. If the characters
                                        * aren't all printable, reject it.
                                        */
      for (resno = 0; resno < NOFFSETS; resno++) {
        unsigned char *info, *cp;
        results photometric = prpsoffsets(resno);
        results noffset = doff + photometric;
        results k;
        for (group = 0; group < 16;
             group++, noffset++, photometric++) { /*
                                                   * Make sure we're not past
                                                   * the end of the buffer; if
                                                   * we are, just give up.
                                                   */
          if (noffset >= value)
            goto tryanother; /*
                              * Make sure we're not past
                              * the end of the contents;
                              * if we are, this obviously
                              * isn't the right offset.
                              */
          if (photometric >= port)
            goto tryanother;
          link_section_name = rsp_iov[noffset];
          if (link_section_name == '   \ 0 ') { /*
                                                 * A '\0' at the
                                                 * beginning is
                                                 * obviously wrong.
                                                 * Any other '\0'
                                                 * means we're done.
                                                 */
            if (group == 0)
              goto tryanother;
            else
              break;
          } else { /*
                    * A nonprintable
                    * character is also
                    * wrong.
                    */
            if (!isprint(link_section_name) || isquote(link_section_name))
              goto tryanother;
          }
        } /*
				 * Well, that worked.
				 */ /*
				 * Try next offsets, in case this match is
				 * in the middle of a string.
				 */
        k = resno + 1;
        while (k < NOFFSETS) {
          results no;
          int top = 1;
          if (prpsoffsets(k) >= prpsoffsets(resno))
            continue;
          for (no = doff + prpsoffsets(k); no < doff + prpsoffsets(resno); no++)
            top = top && isprint(rsp_iov[no]);
          if (top)
            resno = k;
          k++;
        }
        info = (unsigned char *)&rsp_iov[doff + prpsoffsets(resno)];
        for (cp = info; cp < rsp_iov + value && *cp && isprint(*cp); cp++)
          continue; /*
                     * Linux apparently appends a space at the end
                     * of the command line: remove it.
                     */
        for (; cp > info && isspace(cp[-1]);) {
          cp--;
        }
        if (file_printf(request, ", from '%.*s'", (int)(cp - info), info) == -1)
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