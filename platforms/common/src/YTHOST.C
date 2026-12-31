/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTHOST.C - The door: caller, local screen, sysop keys.                 *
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
#include <math.h>
#include "YTENG.H"
#include "YTGAME.H"
#include "YTDROP.H"
#include "YTPLAT.H"

/* The door: runs one session of the game for the caller in the drop file    */
/* and shows its output, at the caller and on this machine's screen.         */

#define KEYCR   13
#define KEYESC  27
#define KEYF4   (PLAT_F1 + 3)
#define KEYF5   (PLAT_F1 + 4)
#define KEYF8   (PLAT_F1 + 7)
#define KEYF9   (PLAT_F1 + 8)
#define KEYF10  (PLAT_F1 + 9)
#define KEYWAIT 50                     /* ms per look at the keyboard        */

static FLOAT idlet;                    /* caller fell asleep at this time    */
static SHORT later;                    /* F8 or F10, done at the next prompt */
static GBOOL ansend;                   /* rest of opening screen not wanted  */

static VOID askline(YTSES *s);

/*--- local screen ----------------------------------------------------------*/

static VOID
ltext(
YTSES *s,
const CHAR *text)
{
     if (s->ldisp) {
          plat_lout(text,(USHORT)strlen(text));
     }
}

static VOID
rtext(                                 /* caller                             */
YTSES *s,
const CHAR *text)
{
     if (!s->local) {
          plat_out(text,(USHORT)strlen(text));
     }
}

static VOID
status(                                /* row 25: game, caller, alias        */
YTSES *s)
{
     SHORT row,col;

     if (!s->ldisp) {
          return;
     }
     plat_lpos(&row,&col);
     plat_lgoto(25,1);
     plat_lattr(11,1);
     ltext(s,spaces(79));
     plat_lgoto(25,1);
     plat_lattr(14,3);
     ltext(s," Yankee Trader ");
     plat_lattr(11,1);
     ltext(s," ");
     ltext(s,lefts(yt_join(" | %s | %s",s->realnm,s->alias),63));
     plat_lattr(7,0);
     plat_lgoto(row,col);
}

static VOID
drawclk(                               /* row 25: time left                  */
YTSES *s,
SHORT low,
const CHAR *text)
{
     SHORT row,col;

     if (!s->ldisp) {
          return;
     }
     plat_lpos(&row,&col);
     plat_lgoto(25,71);
     plat_lattr((SHORT)(low ? 12 : 11),1);
     ltext(s,text);
     plat_lgoto(row,col);
     plat_lattr(7,0);
}

/*--- keys ------------------------------------------------------------------*/

static VOID
carrier(                               /* caller gone?                       */
YTSES *s)
{
     if (!s->exiting && !plat_carrier()) {
          ltext(s,"(**CARRIER DROPPED**) Returning to bbs!");
          s->exiting = TRUE;
     }
}

static VOID
sound(                                 /* F4: sound on or off                */
YTSES *s)
{
     s->sndloc = !s->sndloc;
     if (s->local) {
          s->sndrem = s->sndloc;
     }
     ltext(s,s->sndloc ? "\r\nSound ON\r\n" : "\r\nSound OFF\r\n");
}

static VOID
snoop(                                 /* F9: local screen on or off         */
YTSES *s)
{
     if (s->local) {
          return;
     }
     s->ldisp = !s->ldisp;
     if (s->ldisp) {
          status(s);
          plat_lgoto(24,1);
          ltext(s,"SNOOP ON\r\n");
     }
     else {
          plat_lclear();
     }
}

static SHORT
getkey(                                /* next key, sysop's keys taken out   */
YTSES *s,
SHORT ms,
SHORT *src)
{
     SHORT ch;

     ch = plat_key(ms,src);
     if (ch < PLAT_F1) {
          return ch;
     }
     switch (ch) {
     case KEYF4:
          sound(s);
          break;
     case KEYF5:
          s->exiting = TRUE;
          break;
     case KEYF8:
     case KEYF10:
          later = ch;
          break;
     case KEYF9:
          snoop(s);
          break;
     }
     return -1;
}

static VOID
adjtime(                               /* F8: change the time left           */
YTSES *s)
{
     CHAR line[16];
     CHAR one[2];
     SHORT ch,n,src;
     FLOAT now;
     DOUBLE mins;

     now = sint(yt_timer(s));
     ltext(s,yt_join("\r\nSysOp, how many minutes till user is forced off "
          "[%s ] ",strs(sint(sdiv(ssub(s->tmend,now),60.0f)))));
     n = 0;
     line[0] = '\0';
     one[1] = '\0';
     do {
          ch = plat_key(KEYWAIT,&src);
          carrier(s);
          if (ch < 0 || src != PLAT_LOCAL) {
               continue;
          }
          if (ch == 8 && n > 0) {
               line[--n] = '\0';
               ltext(s,"\b \b");
          }
          else if (ch >= ' ' && ch < 127 && n < (SHORT)sizeof(line) - 1) {
               one[0] = line[n++] = (CHAR)ch;
               line[n] = '\0';
               ltext(s,one);
          }
     } while (ch != KEYCR && !s->exiting);
     ltext(s,"\r\n");
     if (n > 0) {
          mins = ytu_val(line);
          if (mins > 90.0) {
               mins = 90.0;
          }
          s->tmend = sadd(sint(yt_timer(s)),smul(dtos(mins),60.0f));
     }
     yt_emits(s,s->pend);
}

static VOID
chat(                                  /* F10: sysop and caller type         */
YTSES *s)
{
     FLOAT saved;
     CHAR one[2];
     SHORT ch,src;

     saved = ssub(s->tmend,sint(yt_timer(s)));
     s->noeol = FALSE;
     if (s->ldisp) {
          plat_lattr(30,0);
          ltext(s,yt_join("\r\n\r\n%s - Hit ESC to exit chat mode\r\n",
               s->sysfst));
     }
     yt_blank(s);
     s->fg = 2;
     s->hi = 1;
     yt_say(s,Y0738,s->first,s->sysfst);
     yt_blank(s);
     one[1] = '\0';
     do {
          ch = getkey(s,KEYWAIT,&src);
          carrier(s);
          if (ch < 0) {
               continue;
          }
          s->fg = src == PLAT_LOCAL ? 6 : 3;
          if (ch == KEYCR) {
               yt_blank(s);
          }
          else if (ch == 8) {
               rtext(s,"\b \b");
               yt_emit(s,YQ_BACK,1,0.0f,"");
          }
          else if (ch <= 127) {
               one[0] = (CHAR)ch;
               s->hi = 1;
               yt_puts(s,one);
               if ((s->col > 70 && ch == ' ') || s->col > 79) {
                    yt_blank(s);
               }
          }
     } while (ch != KEYESC && !s->exiting);
     s->tmend = sadd(sint(yt_timer(s)),saved);
     idlet = sadd(sint(yt_timer(s)),240.0f);
     s->inbuf[0] = '\0';
     ytu_copy(s->kbuff,sizeof(s->kbuff),"\r");
}

static VOID
sysop(                                 /* F8 and F10, kept for a quiet time  */
YTSES *s)
{
     SHORT which;

     which = later;
     later = 0;
     if (which == KEYF8) {
          adjtime(s);
     }
     else if (which == KEYF10) {
          chat(s);
     }
}

/*--- waiting ---------------------------------------------------------------*/

static VOID
waitkey(                               /* wait, any key ends it              */
YTSES *s,
FLOAT secs)
{
     FLOAT until;
     SHORT src;

     until = sadd(yt_timer(s),secs);
     while (!s->exiting && yt_timer(s) < until) {
          if (getkey(s,0,&src) >= 0) {
               return;
          }
          sysop(s);
          plat_idle();
     }
}

static VOID
checks(                                /* asleep, gone, or out of time?      */
YTSES *s)
{
     if (!s->local && yt_timer(s) > idlet) {
          yt_para(s,Y0739);
          s->exiting = TRUE;
          return;
     }
     carrier(s);
     yt_clock(s);
     if (yt_timer(s) > s->tmend) {
          yt_para(s,Y0740);
          s->exiting = TRUE;
     }
}

static VOID
askline(                               /* a line into s->inbuf               */
YTSES *s)
{
     SHORT ch,src;
     GBOOL done;

     idlet = sadd(sint(yt_timer(s)),180.0f);
     checks(s);
     done = yt_line_begin(s);
     while (!done && !s->exiting) {
          ch = getkey(s,KEYWAIT,&src);
          sysop(s);
          checks(s);
          done = yt_line_ahead(s);
          if (ch >= 0 && !done) {
               done = yt_line_key(s,ch);
          }
     }
}

/*--- what the game sends ---------------------------------------------------*/

static VOID
perform(
YTSES *s,
SHORT what,
SHORT num,
FLOAT secs,
const CHAR *text)
{
     SHORT ch,src,row,col;

     carrier(s);
     if (s->exiting) {
          return;
     }
     switch (what) {
     case YQ_TEXT:
          ltext(s,text);
          rtext(s,text);
          break;
     case YQ_REMOTE:
          rtext(s,text);
          break;
     case YQ_LOCAL:
          ltext(s,text);
          break;
     case YQ_COLOR:
          if (s->ldisp) {
               plat_lattr((SHORT)(num & 0xFF),(SHORT)(num >> 8));
          }
          break;
     case YQ_LINE:
          ltext(s,"\r\n");
          rtext(s,"\r\n");
          break;
     case YQ_EMIT:
          rtext(s,"\n\r");
          ltext(s,"\r\n");
          break;
     case YQ_PAUSE:
          waitkey(s,secs);
          break;
     case YQ_PLAY:
          plat_play(text);
          break;
     case YQ_GATE:
          askline(s);
          if (!s->exiting) {
               yt_feed_more(s);
          }
          break;
     case YQ_BELL:
          if (s->local) {
               plat_beep();
          }
          else {
               rtext(s,"\007");
          }
          break;
     case YQ_BACK:
          if (s->ldisp) {
               plat_lpos(&row,&col);
               if (col > 1) {
                    plat_lgoto(row,(SHORT)(col - 1));
                    if (num != 0) {
                         ltext(s," ");
                         plat_lgoto(row,(SHORT)(col - 1));
                    }
               }
          }
          break;
     case YQ_FLUSH:
          while (getkey(s,0,&src) >= 0) {
          }
          break;
     case YQ_POLL:
          ch = getkey(s,0,&src);
          if (ch >= 0) {
               yt_typed(s,ch);
          }
          break;
     case YQ_ANSI:
          if (ansend) {
               break;
          }
          if (s->ldisp) {
               plat_ansi(text,(USHORT)strlen(text));
               plat_ansi("\r\n",2);
          }
          ansend = plat_typed(PLAT_LOCAL);
          if (!ansend) {
               rtext(s,text);
               rtext(s,"\n\r");
               ansend = !s->local && plat_typed(PLAT_REMOTE);
          }
          break;
     case YQ_ANSEND:
          if (!ansend) {
               waitkey(s,secs);
          }
          ansend = FALSE;
          rtext(s,"\033[0m");
          if (s->ldisp) {
               plat_ansi("\033[0m",4);
          }
          break;
     case YQ_STATUS:
          status(s);
          break;
     case YQ_CLOCK:
          drawclk(s,num,text);
          break;
     case YQ_COLUMN:
          if (s->ldisp) {
               plat_lpos(&row,&col);
               plat_lgoto(row,num);
          }
          break;
     }
}

/*--- the session -----------------------------------------------------------*/

static VOID
setup(                                 /* caller's data into the session     */
YTSES *s,
const YTDROP *d)
{
     FLOAT now;

     ytu_copy(s->bbsnam,sizeof(s->bbsnam),d->bbs);
     ytu_copy(s->sysfst,sizeof(s->sysfst),d->sysfst);
     ytu_copy(s->syslst,sizeof(s->syslst),d->syslst);
     ytu_copy(s->first,sizeof(s->first),d->first);
     ytu_copy(s->last,sizeof(s->last),d->last);
     ytu_copy(s->realnm,sizeof(s->realnm),yt_join("%s %s",d->first,d->last));
     ytu_trims(s->realnm);
     ytu_trims(s->first);
     ytu_trims(s->last);
     ytu_copy(s->tleft,sizeof(s->tleft),d->tleft);
     s->ansi = d->ansi != 0;
     now = sint(yt_timer(s));
     s->tmend = dtos(now + ytu_val(d->tleft) * 60.0 - 3.0);
     if (sadd(now,10800.0f) < s->tmend) {
          s->tmend = sadd(now,10800.0f);
     }
     s->ldisp = plat_screen();
     s->sndrem = TRUE;
}

static VOID
play(                                  /* run the game to its end            */
YTSES *s)
{
     SHORT ch,src;

     while (yt_run(s) != YT_EXIT) {
          if (!s->waiting) {
               carrier(s);
          }
          else if (s->kind == K_ANY) {
               waitkey(s,99.0f);
               yt_feed_key(s,0);
          }
          else if (s->kind == K_KEY) {
               do {
                    ch = getkey(s,KEYWAIT,&src);
                    sysop(s);
                    carrier(s);
               } while (ch < 0 && !s->exiting);
               yt_feed_key(s,ch);
          }
          else {
               askline(s);
               if (!s->exiting) {
                    yt_feed_line(s);
               }
          }
     }
}

static GBOOL
gamehere(VOID)                         /* is there a game in this folder?    */
{                                      /*     looks only, creates nothing    */
     FILE *fp;
     GBOOL ok;

     fp = plat_open("YTDATA.DAT",PLAT_READ);
     if (fp == NULL) {
          return FALSE;
     }
     ok = fseek(fp,0L,SEEK_END) == 0 && ftell(fp) >= 2L * YTRECLEN;
     fclose(fp);
     return ok;
}

INT
main(
INT argc,
CHAR **argv)
{
     static YTDROP drop;
     YTSES *s;
     GBOOL nolock;
     INT i,rc;

     rc = 0;
     nolock = FALSE;
     for (i = 2 ; i < argc ; i++) {
          if (strcmp(argv[i],"-nolock") == 0) {
               nolock = TRUE;
          }
          else {
               plat_option(argv[i]);
          }
     }
     if (argc < 2) {
          printf("\nCommand line missing! Aborting!\n\n"
               "BBS usage: %s\n",plat_usage());
          return 1;
     }
     if (!drop_read(argv[1],&drop)) {
          printf("\nCannot read the drop file %s\n",argv[1]);
          return 1;
     }
     s = (YTSES *)calloc(1,sizeof(YTSES));
     if (s == NULL) {
          printf("\nNot enough memory.\n");
          return 1;
     }
     yt_start(s);
     if (!plat_start(&drop,&s->local)) {
          return 1;
     }
     setup(s,&drop);
     s->sndloc = s->local;
     s->perform = perform;
     if (s->local) {
          ltext(s,"Local Console Mode\r\n");
     }
     else {
          ltext(s,yt_join("Opening COM port %s at%s baud\r\n",
               strs((FLOAT)drop.port),strs((FLOAT)drop.baud)));
          waitkey(s,1.0f);
          carrier(s);
     }
     if (!gamehere()) {
          yt_lines(s,"No Yankee Trader game here. Start the door in the game's "
               "folder, after YT-INIT.");
          rc = 1;
     }
     else if (!nolock && !plat_lock("YTDATA.LCK")) {
          yt_line(s,Y0741);
     }
     else {
          play(s);
     }
     plat_stop();
     free(s);
     return rc;
}
