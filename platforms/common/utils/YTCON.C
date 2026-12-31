/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTCON.C - Plain console input and output for the utilities.            *
 *                                                                           *
 *    Original author: Alan D. Davenport (QuickBASIC, 1989-1994)             *
 *    C version:       Rick Hadsall, December 2026                           *
 *                                                                           *
 * Copyright (C) 2026 Elwynor Technologies.  All Rights Reserved.            *
 *                                                                           *
 * This program is free software: you can redistribute it and/or modify      *
 * it under the terms of the GNU Affero General Public License as published  *
 * by the Free Software Foundation, either version 3 of the License, or      *
 * (at your option) any later version.                                       *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the              *
 * GNU Affero General Public License for more details.                       *
 *                                                                           *
 * You should have received a copy of the GNU Affero General Public License  *
 * along with this program. If not, see <https://www.gnu.org/licenses/>.     *
 *                                                                           *
 ****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "YTCON.H"

#define WIDTH   80
#define ESCKEY  27

static SHORT col;                      /* where the cursor is, from 0        */

/*--- output ----------------------------------------------------------------*/

VOID
con_put(
const CHAR *text)
{
     SHORT n;

     n = ytu_len(text);
     if (*text == '\r') {              /* over the same line                 */
          plat_conput("\r");
          col = 0;
          text++;
          n--;
     }
     else if (col > 0 && col + n > WIDTH) {
          plat_conput("\n");
          col = 0;
     }
     plat_conput(text);
     col = (SHORT)((col + n) % WIDTH);
}

VOID
con_line(
const CHAR *text)
{
     con_put(text);
     plat_conput("\n");
     col = 0;
}

VOID
con_num(
FLOAT f)
{
     con_put(yt_join("%s ",strs(f)));
}

VOID
con_col(
SHORT n)
{
     if (col < n - 1) {
          con_put(spaces((SHORT)(n - 1 - col)));
     }
}

VOID
con_cls(VOID)
{
     plat_concls();
     col = 0;
}

VOID
con_beep(VOID)
{
     plat_conput("\007");
}

static VOID
show(                                  /* what the shared code reports       */
YTSES *s,
SHORT what,
SHORT num,
FLOAT secs,
const CHAR *text)
{
     (VOID)s;
     (VOID)num;
     (VOID)secs;
     switch (what) {
     case YQ_TEXT:
     case YQ_LOCAL:
          con_put(text);
          break;
     case YQ_LINE:
     case YQ_EMIT:
          con_line("");
          fflush(stdout);
          break;
     case YQ_STATUS:
          if (*text != '\0') {
               con_line(text);
          }
          break;
     }
}

VOID
con_start(
YTSES *s,
SHORT colour)
{
     memset(s,0,sizeof(YTSES));
     s->perform = show;
     s->local = TRUE;
     s->nstop = 1;
     if (colour >= 0) {
          plat_concol(colour);
     }
}

VOID
con_stop(
SHORT code)
{
     db_close();
     plat_concol(-1);
     fflush(stdout);
     exit(code);
}

/*--- input -----------------------------------------------------------------*/

SHORT
con_key(VOID)
{
     SHORT ch;

     fflush(stdout);
     ch = plat_conkey();
     if (ch < 0) {
          con_line("");
          con_stop(1);
     }
     return ch;
}

SHORT
con_pick(VOID)
{
     SHORT ch;
     CHAR one[2];

     ch = (SHORT)(con_key() & 0xDF);
     one[0] = (CHAR)(ch < ' ' ? '\0' : ch);
     one[1] = '\0';
     con_line(one);
     if (ch == '\r') {
          con_line("");
     }
     return ch;
}

SHORT
con_yn(VOID)
{
     SHORT ch;

     do {
          ch = con_key();
          if (ch >= 'a' && ch <= 'z') {
               ch &= 0xDF;
          }
     } while (ch != 'Y' && ch != 'N');
     con_line(ch == 'Y' ? "Y" : "N");
     return ch;
}

VOID
con_text(                              /* a line as typed                    */
const CHAR *prompt,
CHAR *dst,
USHORT size)
{
     CHAR line[LINSIZ];
     USHORT n;

     con_put(prompt);
     fflush(stdout);
     if (!plat_conline(line,sizeof(line))) {
          con_line("");
          con_stop(1);
     }
     n = (USHORT)strlen(line);
     while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) {
          line[--n] = '\0';
     }
     col = 0;
     ytu_copy(dst,size,line);
}

VOID
con_ask(
const CHAR *prompt,
CHAR *dst,
USHORT size)
{
     CHAR line[LINSIZ];
     CHAR *p;
     USHORT n;

     for ( ; ; ) {
          con_put(prompt);
          con_text("? ",line,sizeof(line));
          p = line;
          while (*p == ' ') {
               p++;
          }
          n = (USHORT)strlen(p);
          while (n > 0 && p[n - 1] == ' ') {
               p[--n] = '\0';
          }
          if (n > 1 && *p == '"' && p[n - 1] == '"') {
               p[n - 1] = '\0';
               p++;
               break;
          }
          if (strchr(p,',') == NULL) {
               break;
          }
          con_line("?Redo from start");
     }
     ytu_copy(dst,size,p);
}

FLOAT
con_asknum(
const CHAR *prompt)
{
     CHAR line[LINSIZ];

     for ( ; ; ) {
          con_ask(prompt,line,sizeof(line));
          if (strspn(line,"0123456789+-.eEdD ") == strlen(line)) {
               return dtos(ytu_val(line));
          }
          con_line("?Redo from start");
     }
}

/*--- shared pieces ---------------------------------------------------------*/

VOID
con_caps(
CHAR *text)
{
     CHAR *p;
     GBOOL word;
     UCHAR c;

     while (*text == ' ') {
          memmove(text,text + 1,strlen(text));
     }
     while (*text != '\0' && text[strlen(text) - 1] == ' ') {
          text[strlen(text) - 1] = '\0';
     }
     while ((p = strstr(text,"  ")) != NULL) {
          memmove(p,p + 1,strlen(p));
     }
     word = FALSE;                     /* inside a word                      */
     for ( ; *text != '\0' ; text++) {
          c = (UCHAR)*text;
          if (!word && c >= 'a' && c <= 'z') {
               *text = (CHAR)(c - 32);
          }
          else if (word && c >= 'A' && c <= 'Z') {
               *text = (CHAR)(c + 32);
          }
          word = c == '\'' || (c >= 'A' && c <= 'Z') || (c >= '`' && c <= '{');
     }
}

VOID
con_alone(VOID)                        /* nobody may be in the game          */
{
     if (!plat_lock("YTDATA.LCK")) {
          con_line("Yankee Trader is in use. Try again later.");
          con_stop(1);
     }
}

GBOOL
con_game(VOID)
{
     if (!db_open()) {
          return FALSE;
     }
     if (db_count() == 0) {
          db_close();
          plat_kill("YTDATA.DAT");
          return FALSE;
     }
     return TRUE;
}
