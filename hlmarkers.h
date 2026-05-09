#ifndef HLMARKERS_H
#define HLMARKERS_H

/**
 * Use -l, -L [highlightfile] on the command line to specify a highlight marker
 * file. When dhex is started in single file mode, F8 shows a list of markers.
 * The syntax for highlight markers is:
 *
 * COLOR:VALUE
 * COLOR@OFFSET_START[-OFFSET_END][DATA_TYPE][COMMENT]
 *
 * COLOR
 *   One of the colors black, red, green, yellow, blue, magenta, cyan, white.
 * :VALUE
 *   The byte value to highlight.
 * @OFFSET_START[-OFFSET_END]
 *   The byte offset or offset range to highlight.
 * DATA_TYPE
 *   The dhex marker window decodes bytes to a numerical value when a data type
 *   is given. The data type specifier is ([BYTE_ORDER]TYPE). BYTE_ORDER is '<'
 *   for little endian and '>' for big endian. Big endian is the default when no
 *   BYTE_ORDER is given. TYPE is one of INT or UINT in size 8, 16, 32 or 64 or
 *   float16, 32 or 64.
 * COMMENT
 *   The remaining characters of the line are treated as comment. Comments are
 *   visible in the dhex marker window.
 *
 * Comments start with '#'. Whitespace are ignored. All strings are
 * case-insensitive. Numerical values are parsed with strtoull(3) and can be
 * decimal (no prefix), hexadecimal (prefix 0x) or octal (prefix 0). If multiple
 * entries apply, only the last entry will be visible.
 *
 * Examples:
 *
 * magenta : 0x70             byte value hexadecimal
 * white   : 32               byte value decimal
 * red:010                    byte value octal
 * red @ 2                    offset decimal
 * GREEN    @  8-11           offset range decimal
 * blue@0x120-0x12f           offset range hexadecimal
 * red@010                    offset octal
 * green @ 0x10-0x11 (<int16) convert to int16 little endian
 * green @ 0x10-0x11 (>int16) convert to int16 big endian
 * cyan  @ 0x60-0x63 (uint32) convert to uint32 big endian
 *
 */

#include "machine_type.h"
#include "output.h"
#include "datatypes.h"

int parsehlmarkerfile(tHighlight* hlmarkers,uint32_t* num,char* filename);

#endif
