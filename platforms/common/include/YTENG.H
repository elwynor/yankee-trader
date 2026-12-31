/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTENG.H - The engine: states, input, output, text.                     *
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

#ifndef YTENG_H
#define YTENG_H

#include "YTDATA.H"

/* The game is a set of states.  A state function runs from one input to     */
/* the next and never waits by itself: it returns the number of the next     */
/* state, or one of the codes below, which hands control to the host.        */

#define YT_WAIT     -1                 /* input wanted, see s->kind          */
#define YT_YIELD    -2                 /* nothing wanted, call yt_run again  */
#define YT_EXIT     -3                 /* the session is over                */

/* Kinds of input, s->kind and the state table                               */

#define K_STATE     0                  /* not an input                       */
#define K_LINE      1                  /* a line as typed                    */
#define K_UPPER     2                  /* a line in upper case               */
#define K_NOE       3                  /* same, empty when it has an E       */
#define K_YN        4                  /* Y, N or empty; asks again          */
#define K_KEY       5                  /* one key                            */
#define K_ANY       6                  /* any key, or 99 seconds             */
#define K_NONE      7                  /* yield                              */

/* What the game asks of the caller's screen and the local screen            */

#define YQ_TEXT     1                  /* text on both                       */
#define YQ_REMOTE   2                  /* text for the caller only           */
#define YQ_LOCAL    3                  /* text for the local screen only     */
#define YQ_COLOR    4                  /* local colour: num = text + 256 *   */
                                       /*     background                     */
#define YQ_LINE     5                  /* new line, caller gets CR LF        */
#define YQ_EMIT     6                  /* new line, caller gets LF CR        */
#define YQ_PAUSE    7                  /* wait secs, or until a key          */
#define YQ_PLAY     8                  /* tune on the local speaker          */
#define YQ_GATE     9                  /* page is full: ask, then            */
                                       /*     yt_feed_more                   */
#define YQ_BELL     10                 /* bell at the caller, or here        */
#define YQ_BACK     11                 /* cursor one back                    */
#define YQ_FLUSH    12                 /* drop typed-ahead keys              */
#define YQ_POLL     13                 /* look for a typed-ahead key         */
#define YQ_ANSI     14                 /* line of the opening screen, a key  */
                                       /*     skips the rest                 */
#define YQ_ANSEND   15                 /* end of it                          */
#define YQ_STATUS   16                 /* draw the local status line         */
#define YQ_CLOCK    17                 /* time left on the status line       */
#define YQ_COLUMN   18                 /* local cursor to column num         */

#define YT_LOOPS    10000              /* a loop that may never end stops    */
                                       /*     here: it would hang the door,  */
                                       /*     or stop everybody on a BBS     */

/* Running the game                                                          */

VOID yt_start(YTSES *s);               /* fresh session, before yt_run       */
SHORT yt_run(YTSES *s);                /* returns YT_WAIT, YT_YIELD, YT_EXIT */
SHORT go(YTSES *s,SHORT st);           /* next state                         */
SHORT yt_ask(YTSES *s,SHORT st);       /* wait for input, then st            */
SHORT yt_askyn(YTSES *s,SHORT st,SHORT id,...);
SHORT yt_yield(YTSES *s,SHORT st);
SHORT yt_exit(YTSES *s);
SHORT yt_trap(YTSES *s);               /* typed number too large etc.        */
SHORT yt_abort(YTSES *s);              /* a host with several callers: back  */
                                       /*     to the sector display          */
VOID yt_fatal(YTSES *s,SHORT err);     /* no way to go on                    */
GBOOL yt_more(YTSES *s);               /* page question open, or queue full  */

/* Input from the host.  yt_line_begin starts a line with what was typed     */
/* ahead and is TRUE if that completes it.  Then the host adds keys with     */
/* yt_line_key until that is TRUE.  yt_feed_line hands the line in.  A host   */
/* that reads and echoes whole lines itself uses yt_line_set for the keys.   */

GBOOL yt_line_begin(YTSES *s);
GBOOL yt_line_ahead(YTSES *s);         /* again, if more was put in kbuff    */
GBOOL yt_line_key(YTSES *s,SHORT ch);
VOID yt_line_set(YTSES *s,const CHAR *text);
VOID yt_feed_line(YTSES *s);
VOID yt_feed_key(YTSES *s,SHORT ch);   /* K_KEY and K_ANY                    */
VOID yt_feed_more(YTSES *s);           /* answer at a YQ_GATE                */
VOID yt_typed(YTSES *s,SHORT ch);      /* key found at a YQ_POLL             */

/* Output queue, for a host without s->perform                               */

VOID yt_emit(YTSES *s,SHORT what,SHORT num,FLOAT secs,const CHAR *text);
GBOOL yt_next(YTSES *s,YTITEM *q);

/* Text output.  Those that take an id build the text from the message       */
/* table; the same name with an s takes the text itself.                     */

VOID yt_blank(YTSES *s);
VOID yt_line(YTSES *s,SHORT id,...);   /* text and new line                  */
VOID yt_lines(YTSES *s,const CHAR *text);
VOID yt_hline(YTSES *s,SHORT id,...);  /* the same, bright                   */
VOID yt_hlines(YTSES *s,const CHAR *text);
VOID yt_put(YTSES *s,SHORT id,...);    /* text, no new line                  */
VOID yt_puts(YTSES *s,const CHAR *text);
VOID yt_puth(YTSES *s,SHORT id,...);
VOID yt_puths(YTSES *s,const CHAR *text);
VOID yt_pad(YTSES *s,SHORT width,SHORT id,...);
VOID yt_pads(YTSES *s,SHORT width,const CHAR *text);
VOID yt_rjust(YTSES *s,SHORT width,const CHAR *text);
VOID yt_centr(YTSES *s,SHORT id,...);
VOID yt_centrs(YTSES *s,const CHAR *text);
VOID yt_alert(YTSES *s,SHORT id,...);
VOID yt_say(YTSES *s,SHORT id,...);    /* counts lines for the page prompt   */
VOID yt_says(YTSES *s,const CHAR *text);
VOID yt_para(YTSES *s,SHORT id,...);   /* the same after an empty line       */
VOID yt_paras(YTSES *s,const CHAR *text);
VOID yt_warn(YTSES *s,SHORT id,...);   /* bright, blinking, drops typeahead  */
VOID yt_warns(YTSES *s,const CHAR *text);
VOID yt_prompt(YTSES *s,SHORT id,...); /* no new line, warns about the time  */
VOID yt_prompts(YTSES *s,const CHAR *text);
VOID yt_news(YTSES *s,SHORT id,...);   /* line for the news file             */
VOID yt_newss(YTSES *s,const CHAR *text);

VOID yt_pause(YTSES *s,FLOAT secs);
VOID yt_sound(YTSES *s,SHORT n);
VOID yt_bell(YTSES *s);
VOID yt_back1(YTSES *s);
VOID yt_flush(YTSES *s);
VOID yt_anyky(YTSES *s);
VOID yt_status(YTSES *s);
VOID yt_clock(YTSES *s);
VOID yt_edback(YTSES *s,SHORT line);
VOID yt_edwrap(YTSES *s,SHORT line,SHORT col);
SHORT yt_col(YTSES *s);

/* Text.  The results without a destination live in a ring of buffers and    */
/* are good for the next couple of dozen calls.                              */

const CHAR *yt_msg(YTSES *s,SHORT id);
CHAR *yt_text(YTSES *s,SHORT id,...);
CHAR *yt_fmt(YTSES *s,CHAR *dst,USHORT size,SHORT id,...);
CHAR *yt_join(const CHAR *fmt,...);
CHAR *strs(FLOAT f);
CHAR *strd(DOUBLE d);
CHAR *lefts(const CHAR *text,SHORT n);
CHAR *yt_rights(const CHAR *text,SHORT n);
CHAR *mids(const CHAR *text,SHORT pos,SHORT n);
CHAR *spaces(SHORT n);
CHAR *recname(YTSES *s);               /* name in the current record         */

/* Clock and numbers                                                         */

FLOAT yt_timer(YTSES *s);              /* seconds since midnight             */
CHAR *yt_date(YTSES *s);               /* mm-dd-yyyy                         */
CHAR *yt_time(YTSES *s);               /* hh:mm:ss                           */
FLOAT rnd(YTSES *s);
VOID yt_randomize(YTSES *s);
SHORT ytu_asc(const CHAR *text);
FLOAT spow(FLOAT a,FLOAT b);
FLOAT sabs(FLOAT f);
SHORT ssgn(FLOAT f);
DOUBLE dintq(DOUBLE d,LONG n);         /* INT(d * 1/n), 1/n rounded          */
FLOAT dlow(DOUBLE d);                  /* low half of it read as a single    */

#endif                                 /* YTENG_H                            */
