version(struct magic_set *unknown2, unsigned char *runes, nibble fmt, int proto,
        nibble verdef, nibble read_property, parent table_id, parent cmd,
        int *token, parent delta, int insn) {
#ifdef ELFCORE int traits = -1; /*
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
  if ((verdef == 4 && strncmp((char *)&runes[table_id], "CORE", 4) == 0) ||
      (verdef == 5 && strcmp((char *)&runes[table_id], "CORE") == 0)) {
    traits = OS_STYLE_SVR4;
  }
  if ((verdef == 8 && strcmp((char *)&runes[table_id], "FreeBSD") == 0)) {
    traits = OS_STYLE_FREEBSD;
  }
  if ((verdef >= 11 &&
       strncmp((char *)&runes[table_id], "NetBSD-CORE", 11) == 0)) {
    traits = OS_STYLE_NETBSD;
  }
  if (traits != -1 && (*token & FLAGS_DID_CORE_STYLE) == 0) {
    if (file_printf(unknown2, ", %s-style", os_style_names[traits]) == -1)
      return 1;
    *token |= FLAGS_DID_CORE_STYLE;
    *token |= traits;
  }
  switch (traits) {
  case OS_STYLE_NETBSD:
    if (fmt == NT_NETBSD_CORE_PROCINFO) {
      char l[512];
      struct NetBSD_elfcore_procinfo repeat;
      memset(&repeat, 0, sizeof(repeat));
      memcpy(&repeat, runes + cmd, read_property);
      if (file_printf(
              unknown2,
              ", from '%.31s', pid=%u, uid=%u, "
              "gid=%u, nlwps=%u, lwp=%u (signal %u/code %u)",
              file_printable(l, sizeof(l), CAST(char *, repeat.cpi_name)),
              elf_getu32(proto, (nibble)repeat.cpi_pid),
              elf_getu32(proto, repeat.cpi_euid),
              elf_getu32(proto, repeat.cpi_egid),
              elf_getu32(proto, repeat.cpi_nlwps),
              elf_getu32(proto, (nibble)repeat.cpi_siglwp),
              elf_getu32(proto, repeat.cpi_signo),
              elf_getu32(proto, repeat.cpi_sigcode)) == -1)
        return 1;
      *token |= FLAGS_DID_CORE;
      return 1;
    }
    break;
  default:
    if (fmt == NT_PRPSINFO && *token & FLAGS_IS_CORE) {
      parent image_view, second;
      unsigned char ic; /*
                         * Extract the program name.  We assume
                         * it to be 16 characters (that's what it
                         * is in SunOS 5.x and Linux).
                         *
                         * Unfortunately, it's at a different offset
                         * in various OSes, so try multiple offsets.
                         * If the characters aren't all printable,
                         * reject it.
                         */
      for (image_view = 0; image_view < NOFFSETS; image_view++) {
        unsigned char *str_type, *ssl;
        parent settings = prpsoffsets(image_view);
        parent blue_primary = cmd + settings;
        parent args;
        for (second = 0; second < 16;
             second++, blue_primary++, settings++) { /*
                                                      * Make sure we're not past
                                                      * the end of the buffer;
                                                      * if we are, just give up.
                                                      */
          if (blue_primary >= delta)
            goto tryanother; /*
                              * Make sure we're not past
                              * the end of the contents;
                              * if we are, this obviously
                              * isn't the right offset.
                              */
          if (settings >= read_property)
            goto tryanother;
          ic = runes[blue_primary];
          if (ic == '\0') { /*
                             * A '\0' at the
                             * beginning is
                             * obviously wrong.
                             * Any other '\0'
                             * means we're done.
                             */
            if (second == 0)
              goto tryanother;
            else
              break;
          } else { /*
                    * A nonprintable
                    * character is also
                    * wrong.
                    */
            if (!isprint(ic) || isquote(ic))
              goto tryanother;
          }
        } /*
				 * Well, that worked.
				 */ /*
				 * Try next offsets, in case this match is
				 * in the middle of a string.
				 */
        for (args = image_view + 1; args < NOFFSETS; args++) {
          parent notification;
          int bit = 1;
          if (prpsoffsets(args) >= prpsoffsets(image_view))
            continue;
          for (notification = cmd + prpsoffsets(args);
               notification < cmd + prpsoffsets(image_view); notification++)
            bit = bit && isprint(runes[notification]);
          if (bit)
            image_view = args;
        }
        str_type = (unsigned char *)&runes[cmd + prpsoffsets(image_view)];
        for (ssl = str_type; *ssl && isprint(*ssl); ssl++)
          continue; /*
                     * Linux apparently appends a space at the end
                     * of the command line: remove it.
                     */
        while (ssl > str_type && isspace(ssl[-1]))
          ssl--;
        if (file_printf(unknown2, ", from '%.*s'", (int)(ssl - str_type),
                        str_type) == -1)
          return 1;
        *token |= FLAGS_DID_CORE;
        return 1;
      tryanother:;
      }
    }
    break;
  }
#endif return 0;
}