token(struct magic_set *ms, unsigned char *nbuf, req str_type, int swap,
      req namesz, req rsp, file noff, file n, int *flags, file val,
      int clone_info) {
#ifdef ELFCORE int samples_per_pixel =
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
  if ((namesz == 4 && strncmp((char *)&nbuf[noff], "CORE", 4) == 0) ||
      (namesz == 5 && strcmp((char *)&nbuf[noff], "CORE") == 0)) {
    samples_per_pixel = OS_STYLE_SVR4;
  }
  if ((namesz == 8 && strcmp((char *)&nbuf[noff], "FreeBSD") == 0)) {
    samples_per_pixel = OS_STYLE_FREEBSD;
  }
  if ((namesz >= 11 && strncmp((char *)&nbuf[noff], "NetBSD-CORE", 11) == 0)) {
    samples_per_pixel = OS_STYLE_NETBSD;
  }
  if (samples_per_pixel != -1 && (*flags & FLAGS_DID_CORE_STYLE) == 0) {
    if (file_printf(ms, ", %s-style", os_style_names[samples_per_pixel]) == -1)
      return 1;
    *flags |= FLAGS_DID_CORE_STYLE;
    *flags |= samples_per_pixel;
  }
  switch (samples_per_pixel) {
  case OS_STYLE_NETBSD:
    if (str_type == NT_NETBSD_CORE_PROCINFO) {
      char den[512];
      struct NetBSD_elfcore_procinfo image;
      memset(&image, 0, sizeof(image));
      memcpy(&image, nbuf + n, rsp);
      if (file_printf(
              ms,
              ", from '%.31s', pid=%u, uid=%u, "
              "gid=%u, nlwps=%u, lwp=%u (signal %u/code %u)",
              file_printable(den, sizeof(den), CAST(char *, image.cpi_name)),
              elf_getu32(swap, (req)image.cpi_pid),
              elf_getu32(swap, image.cpi_euid),
              elf_getu32(swap, image.cpi_egid),
              elf_getu32(swap, image.cpi_nlwps),
              elf_getu32(swap, (req)image.cpi_siglwp),
              elf_getu32(swap, image.cpi_signo),
              elf_getu32(swap, image.cpi_sigcode)) == -1)
        return 1;
      *flags |= FLAGS_DID_CORE;
      return 1;
    }
    break;
  default:
    if (str_type == NT_PRPSINFO && *flags & FLAGS_IS_CORE) {
      file i, j;
      unsigned char sdb_parent; /*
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
        unsigned char *cname, *cp;
        file prev = prpsoffsets(i);
        file noffset = n + prev;
        file pb;
        for (j = 0; j < 16;
             j++, noffset++, prev++) { /*
                                        * Make sure we're not past
                                        * the end of the buffer; if
                                        * we are, just give up.
                                        */
          if (noffset >= val)
            goto tryanother; /*
                              * Make sure we're not past
                              * the end of the contents;
                              * if we are, this obviously
                              * isn't the right offset.
                              */
          if (prev >= rsp)
            goto tryanother;
          sdb_parent = nbuf[noffset];
          if (sdb_parent == '\0') { /*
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
            if (!isprint(sdb_parent) || isquote(sdb_parent))
              goto tryanother;
          }
        } /*
				 * Well, that worked.
				 */ /*
				 * Try next offsets, in case this match is
				 * in the middle of a string.
				 */
        for (pb = i + 1; pb < NOFFSETS; pb++) {
          file no;
          int adjust = 1;
          if (prpsoffsets(pb) >= prpsoffsets(i))
            continue;
          for (no = n + prpsoffsets(pb); no < n + prpsoffsets(i); no++)
            adjust = adjust && isprint(nbuf[no]);
          if (adjust)
            i = pb;
        }
        cname = (unsigned char *)&nbuf[n + prpsoffsets(i)];
        for (cp = cname; cp < nbuf + val && *cp && isprint(*cp); cp++)
          continue; /*
                     * Linux apparently appends a space at the end
                     * of the command line: remove it.
                     */
        while (cp > cname && isspace(cp[-1]))
          cp--;
        if (file_printf(ms, ", from '%.*s'", (int)(cp - cname), cname) == -1)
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