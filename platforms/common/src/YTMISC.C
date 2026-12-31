/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTMISC.C - Score list, lottery, spies, radio log, player status.       *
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

#include <string.h>
#include "YTENG.H"
#include "YTDATA.H"
#include "YTGAME.H"

VOID
yt_randn(                              /* random integer 1..N                */
YTSES *s,
FLOAT *result,
FLOAT maxval)
{
     *result = sadd(sint(smul(rnd(s),maxval)),1.0f);
}

VOID
yt_figms(                              /* send fighters-destroyed message    */
YTSES *s,
FLOAT count,
LONG target)
{
     LONG sx;
     CHAR fl[LINSIZ];

     yt_fmt(s,fl,sizeof(fl),Y0214,s->alias,strs(count));
     sx = -2;
     msg_add(s,target,sx,fl);
}

SHORT
st_rad_read(                           /* YT-SUB.BAS 560                     */
YTSES *s)
{
     s->radio_fd = 0;
     s->radio_ls = 0;
     s->radio_lr = 0;
     yt_blank(s);
     if (s->radio_log != 0) {
          yt_line(s,Y0215);
     }
     else {
          yt_line(s,Y0216);
     }
     msg_open(s);
     s->radio_lnc = 0;
     s->radio_msgrc = 1;
     return go(s,S_RAD_LOOP);
}

SHORT
st_rad_loop(                           /* YT-SUB.BAS 571                     */
YTSES *s)
{
     CHAR msgln[LINSIZ];

     if (s->radio_msgrc > msg_count(s) + 1) {
          return go(s,S_RAD_END);
     }
     msg_get(s,s->radio_msgrc);
     if (((s->msg.life == 1.0f || s->radio_log != 0)
       && (s->msg.to == s->radio_player
       || (s->radio_log != 0 && s->msg.from == s->radio_player)))
       || s->msg.life > 1.0f) {
          s->radio_fd = 1;
          if (s->msg.to > 0.0f) {
               get_player(s,s->msg.to);
          }
          ytu_copy(msgln,sizeof(msgln),yt_msg(s,Y0217));
          if (s->msg.to > 0.0f) {
               ytu_cat(msgln,sizeof(msgln),recname(s));
          }
          else {
               ytu_cat(msgln,sizeof(msgln),yt_msg(s,Y0854));
          }
          ytu_cat(msgln,sizeof(msgln),yt_msg(s,Y0218));
          if (s->msg.from > 0.0f) {
               get_player(s,s->msg.from);
               ytu_cat(msgln,sizeof(msgln),recname(s));
          }
          else if (s->msg.from == -1.0f) {
               ytu_cat(msgln,sizeof(msgln),yt_msg(s,Y0054));
          }
          else {
               ytu_cat(msgln,sizeof(msgln),yt_msg(s,Y0219));
          }
          if (s->msg.from != s->radio_ls || s->msg.to != s->radio_lr) {
               yt_blank(s);
               yt_lines(s,msgln);
               s->radio_lnc += 2;
          }
          s->radio_ls = (LONG)s->msg.from;
          s->radio_lr = (LONG)s->msg.to;
          ytu_copy(msgln,sizeof(msgln),s->msg.text);
          yt_lines(s,msgln);
          s->radio_lnc++;
          if (s->radio_lnc > 22) {
               yt_put(s,Y0220);
               return yt_ask(s,S_RAD_PAUSE);
          }
          return go(s,S_RAD_MARK);
     }
     return go(s,S_RAD_NEXT);
}

SHORT
st_rad_end(                            /* YT-SUB.BAS 571                     */
YTSES *s)
{
     if (s->radio_fd == 0) {
          yt_line(s,Y0221);
     }
     msg_close(s);
     return go(s,s->ret_radio);
}

SHORT
st_rad_pause(                          /* pause over: YT-SUB.BAS 603         */
YTSES *s)
{
     yt_blank(s);
     s->radio_lnc = 0;
     return go(s,S_RAD_MARK);
}

SHORT
st_rad_mark(                           /* YT-SUB.BAS 601                     */
YTSES *s)
{
     LONG nlife;

     if (s->radio_log == 0) {
          if (s->msg.life > 1.0f) {
               nlife = (LONG)ssub(s->msg.life,2.0f);
          }
          else {
               nlife = 0;
          }
          s->msg.life = (FLOAT)nlife;
          msg_put(s,s->radio_msgrc);
     }
     return go(s,S_RAD_NEXT);
}

SHORT
st_rad_next(                           /* YT-SUB.BAS 571                     */
YTSES *s)
{
     s->radio_msgrc++;
     return go(s,S_RAD_LOOP);
}

#define PLRSIZ (YTMAXPLR + 2)          /* score list: players                */
#define TEMSIZ (YTMAXPLR + 1)          /*     and teams                      */

VOID
yt_score(                              /* generate scoreboard file           */
YTSES *s,
const CHAR *file)
{
     LONG nteam;
     LONG plyr;
     LONG ports;
     LONG swapl;
     LONG tinit;
     LONG tiot;
     LONG tjin;
     FLOAT mrscr;
     FLOAT ptval;
     FLOAT xnscr;
     DOUBLE ptop;
     DOUBLE swapd;
     DOUBLE ttop;
     CHAR outfp[LINSIZ];
     CHAR tmstr[LINSIZ];
#ifdef YT_BBS
     LONG *rk;                         /* too many players for the stack     */
     LONG *tl;
     DOUBLE *ps;
     DOUBLE *ts;

     rk = (LONG *)yt_alloc(PLRSIZ * sizeof(LONG));
     tl = (LONG *)yt_alloc(TEMSIZ * sizeof(LONG));
     ps = (DOUBLE *)yt_alloc(PLRSIZ * sizeof(DOUBLE));
     ts = (DOUBLE *)yt_alloc(TEMSIZ * sizeof(DOUBLE));
     if (rk == NULL || tl == NULL || ps == NULL || ts == NULL) {
          if (rk != NULL) {
               yt_free(rk);
          }
          if (tl != NULL) {
               yt_free(tl);
          }
          if (ps != NULL) {
               yt_free(ps);
          }
          if (ts != NULL) {
               yt_free(ts);
          }
          log_error("No memory for the score list");
          return;
     }
#else
     LONG rk[PLRSIZ];
     LONG tl[TEMSIZ];
     DOUBLE ps[PLRSIZ];
     DOUBLE ts[TEMSIZ];
#endif

     memset(ts,0,TEMSIZ * sizeof(DOUBLE));
     memset(tl,0,TEMSIZ * sizeof(LONG));
     memset(rk,0,PLRSIZ * sizeof(LONG));
     memset(ps,0,PLRSIZ * sizeof(DOUBLE));
     yt_put(s,Y0222);
     nteam = yt_teams(s);
     ttop = 0.0;
     ptop = 0.0;
     for (tinit = 1 ; tinit <= nteam ; tinit++) {
          tl[IDX(tinit)] = tinit;
     }
     rk[IDX(s->plrend + 1)] = -1;
     for (plyr = 2 ; plyr <= s->plrend ; plyr++) {
          rk[IDX(plyr)] = plyr;
          get_player(s,plyr);
          if (s->rec.plr.namlen == 0.0f) {
               ps[IDX(plyr)] = -1.0;
               rk[IDX(plyr)] = -1;
               continue;
          }
          if (s->rec.plr.killer != 0.0f) {
               continue;
          }
          ps[IDX(plyr)] = sadd(sadd(sadd(sadd(
               sadd(sadd(sadd(sadd(sadd(sadd(smul(s->rec.plr.shields,50.0f),
               smul(s->rec.plr.figs,100.0f)),smul(s->rec.plr.holds,2500.0f)),
               smul(s->rec.plr.ore,20.0f)),smul(s->rec.plr.org,30.0f)),
               smul(s->rec.plr.equ,40.0f)),smul(s->rec.plr.ports,50000.0f)),
               smul(s->rec.plr.missiles,1000.0f)),
               smul(s->rec.plr.forces,750.0f)),
               smul(s->rec.plr.mines,2500.0f)),s->rec.plr.credits);
          ps[IDX(plyr)] = ps[IDX(plyr)] + smul(s->rec.plr.bolts,1000000.0f);
          if (s->rec.plr.scanner != 0.0f) {
               ps[IDX(plyr)] = ps[IDX(plyr)] + 250000.0f;
          }
     }
     yt_put(s,Y0222);
     xnscr = 0.0f;
     mrscr = 0.0f;
     for (plyr = s->plrend + 1 ; plyr <= s->secend ; plyr++) {
          get_record(s,plyr);
          ptval = smul(s->rec.sec.figs,100.0f);
          s->target = (LONG)s->rec.sec.figown;
          if (ptval == 0.0f) {
               continue;
          }
          if (s->target == -1) {
               xnscr = sadd(xnscr,ptval);
          }
          if (s->target == -2) {
               mrscr = sadd(mrscr,ptval);
          }
          if (s->target > 1) {
               ps[IDX(s->target)] = ps[IDX(s->target)] + ptval;
          }
     }
     for (plyr = 2 ; plyr <= s->plrend ; plyr++) {
          get_player(s,plyr);
          s->rec.plr.worth = dtos(ps[IDX(plyr)]);
          s->workn = s->rec.plr.team;
          if (s->workn != 0.0f) {
               ts[sidx(s->workn)] = ts[sidx(s->workn)] + ps[IDX(plyr)];
          }
          put_player(s,plyr);
     }
     yt_put(s,Y0222);
     for (plyr = 2 ; plyr <= s->plrend - 1 ; plyr++) {
l2565:
          if (ps[IDX(plyr)] < ps[IDX(plyr + 1)]) {
               swapd = ps[IDX(plyr)];
               ps[IDX(plyr)] = ps[IDX(plyr + 1)];
               ps[IDX(plyr + 1)] = swapd;
               swapl = rk[IDX(plyr)];
               rk[IDX(plyr)] = rk[IDX(plyr + 1)];
               rk[IDX(plyr + 1)] = swapl;
               if (plyr > 2) {
                    plyr--;
                    goto l2565;
               }
          }
          if (ps[IDX(plyr)] > ptop) {
               ptop = ps[IDX(plyr)];
          }
     }
     yt_put(s,Y0222);
     for (tiot = 1 ; tiot <= nteam ; tiot++) {
          for (tjin = 1 ; tjin <= nteam ; tjin++) {
               if (ts[IDX(tjin)] < ts[IDX(tiot)]) {
                    swapd = ts[IDX(tjin)];
                    ts[IDX(tjin)] = ts[IDX(tiot)];
                    ts[IDX(tiot)] = swapd;
                    swapl = tl[IDX(tjin)];
                    tl[IDX(tjin)] = tl[IDX(tiot)];
                    tl[IDX(tiot)] = swapl;
               }
               if (ts[IDX(tjin)] > ttop) {
                    ttop = ts[IDX(tjin)];
               }
          }
     }
     if (strcmp(file,"NUL") == 0) {
          ytu_copy(outfp,sizeof(outfp),"yttemp");
     }
     else {
          ytu_copy(outfp,sizeof(outfp),file);
     }
     if (ptop == 0.0) {
          if (mrscr > xnscr) {
               ptop = mrscr;
          }
          else {
               ptop = xnscr;
          }
     }
     sc_open(s,outfp);
     sc_lines(s,"");
     sc_line(s,Y0223);
     sc_lines(s,"");
     sc_line(s,Y0224,yt_date(s),yt_time(s));
     sc_lines(s,"");
     sc_line(s,Y0225);
     sc_line(s,Y0226);
     for (plyr = 2 ; plyr <= s->plrend + 1 ; plyr++) {
          if (rk[IDX(plyr)] == -1) {
               break;
          }
          get_player(s,rk[IDX(plyr)]);
          ports = (LONG)s->rec.plr.ports;
          if (s->rec.plr.team != 0.0f) {
               ytu_copy(tmstr,sizeof(tmstr),yt_join(" %s",
                    strs(s->rec.plr.team)));
          }
          else {
               ytu_copy(tmstr,sizeof(tmstr),yt_msg(s,Y0227));
          }
          sc_using(s,"###  ###.##%  ###,###,###,###   \\    \\ ####    &",
               "fpdsfs",(DOUBLE)(plyr - 1),ps[IDX(plyr)],ptop,ps[IDX(plyr)],
                    tmstr,
               (DOUBLE)ports,lefts(s->rec.plr.name,30));
     }
     sc_lines(s,"");
     sc_line(s,Y0228);
     sc_lines(s,"");
     sc_line(s,Y0229);
     sc_line(s,Y0230);
     for (tiot = 1 ; tiot <= nteam ; tiot++) {
          if (ts[IDX(tiot)] > 0.0) {
               get_sector(s,tl[IDX(tiot)]);
               sc_using(s,"###  ###.##%  ###,###,###,###   ###    &","fpdfs",
                    (DOUBLE)tiot,ts[IDX(tiot)],ttop,ts[IDX(tiot)],
                         (DOUBLE)tl[IDX(tiot)],
                    lefts(s->rec.sec.name,36));
          }
     }
     sc_lines(s,"");
     sc_line(s,Y0231);
     sc_lines(s,"");
     sc_line(s,Y0232);
     sc_line(s,Y0233);
     sc_using(s,"  ###,###,###,###  ####.##%    ###,###,###,###  ###.##%",
          "fpfp",(DOUBLE)xnscr,(DOUBLE)xnscr,ptop,(DOUBLE)mrscr,(DOUBLE)mrscr,
          ptop);
     sc_lines(s,"");
     sc_close(s);
#ifdef YT_BBS
     yt_free(rk);
     yt_free(tl);
     yt_free(ps);
     yt_free(ts);
#endif
}

VOID
yt_rndrp(                              /* repeated random reduction          */
YTSES *s,
FLOAT *result,
FLOAT *maxval,
LONG rolls)
{
     LONG i;

     if (rolls == 0 || *maxval == 0.0f) {
          return;
     }
     for (i = 1 ; i <= rolls ; i++) {
          yt_randomize(s);
          *result = sadd(sint(smul(rnd(s),*maxval)),1.0f);
          *maxval = *result;
     }
}

VOID
yt_addcr(                              /* add credits to player              */
YTSES *s,
FLOAT amount)
{
     get_player(s,s->me);
     amount = sint(sadd(s->rec.plr.credits,amount));
     s->rec.plr.credits = amount;
     put_player(s,s->me);
}

VOID
yt_gambl(                              /* gambling allowed check             */
YTSES *s,
LONG *denied)
{
     LONG nplay;

     *denied = 0;
     yt_blank(s);
     if (s->plays == 0) {
          *denied = 1;
          yt_hline(s,Y0234);
          return;
     }
     yt_line(s,Y0235,strs((FLOAT)s->plays));
     get_player(s,s->me);
     nplay = (LONG)sadd(s->rec.plr.plays,1.0f);
     if (nplay > s->plays) {
          yt_hline(s,Y0236);
          *denied = 1;
          nplay = s->plays + 1;
          s->kbuff[0] = '\0';
     }
     else {
          s->rec.plr.plays = (FLOAT)nplay;
          put_player(s,s->me);
     }
     yt_line(s,Y0237,strs((FLOAT)(nplay - 1)));
}

VOID
yt_lotto(                              /* lottery game                       */
YTSES *s,
CHAR *answer,
LONG player,
LONG *badin)
{
     LONG compd[7];
     LONG found;
     LONG hits;
     LONG idig;
     LONG jdig;
     LONG loopi;
     LONG match[7];
     LONG playd[7];
     LONG svcol;
     FLOAT loopf;
     FLOAT prize;
     FLOAT spdly;
     DOUBLE wond;
     CHAR drawn[LINSIZ];

     *badin = 0;
     if (ytu_len(answer) != 6) {
          ytu_copy(answer,LINSIZ,yt_msg(s,Y0238));
          yt_lines(s,answer);
          *badin = 1;
          return;
     }
     for (loopi = 1 ; loopi <= 6 ; loopi++) {
          if (ytu_val(mids(answer,(SHORT)loopi,1)) == 0.0
            && strcmp(mids(answer,(SHORT)loopi,1),"0") != 0) {
               *badin = 1;
          }
     }
     if (*badin != 0) {
          ytu_copy(answer,LINSIZ,yt_msg(s,Y0239));
          yt_lines(s,answer);
          return;
     }
     memset(compd,0,sizeof(compd));
     memset(playd,0,sizeof(playd));
     memset(match,0,sizeof(match));
     hits = 0;
     svcol = s->fg;
     drawn[0] = '\0';
     for (jdig = 1 ; jdig <= 6 ; jdig++) {
          ytu_cat(drawn,sizeof(drawn),yt_rights(strs(sint(smul(rnd(s),10.0f))),
               1));
     }
     for (jdig = 1 ; jdig <= 6 ; jdig++) {
          compd[IDX(jdig)] = (LONG)ytu_val(mids(drawn,(SHORT)jdig,1));
          playd[IDX(jdig)] = (LONG)ytu_val(mids(answer,(SHORT)jdig,1));
     }
     for (idig = 1 ; idig <= 6 ; idig++) {
          found = 0;
          for (jdig = 1 ; jdig <= 6 ; jdig++) {
               if (compd[IDX(idig)] == playd[IDX(jdig)] &&
                    playd[IDX(jdig)] != -1
                 && compd[IDX(idig)] != -1) {
                    hits++;
                    found = -1;
                    compd[IDX(idig)] = -1;
                    playd[IDX(jdig)] = -1;
               }
          }
          if (found != 0) {
               match[IDX(idig)] = -1;
          }
     }
     yt_blank(s);
     yt_put(s,Y0240);
     for (jdig = 1 ; jdig <= 6 ; jdig++) {
          yt_pause(s,0.4f);
          s->fg = 6;
          for (loopf = 0.01f ; loopf <= 0.1f ; loopf = sadd(loopf,0.005f)) {
               yt_puts(s,yt_rights(strs(sint(smul(rnd(s),10.0f))),1));
               spdly = loopf;
               yt_pause(s,spdly);
               yt_back1(s);
          }
          if (match[IDX(jdig)] == -1) {
               s->fg = 3;
               s->hi = 1;
          }
          else {
               s->fg = 7;
          }
          yt_puts(s,mids(drawn,(SHORT)jdig,1));
     }
     yt_pause(s,0.4f);
     s->fg = svcol;
     yt_blank(s);
     yt_blank(s);
     if (hits == 0) {
          yt_line(s,Y0241);
          return;
     }
     prize = smul(spow(10.0f,(FLOAT)hits),10.0f);
     if (hits == 6) {
          prize = smul(prize,10.0f);
     }
     wond = prize;
     yt_put(s,Y0242);
     s->fg = 3;
     yt_puths(s,strs((FLOAT)hits));
     s->fg = svcol;
     yt_put(s,Y0243);
     s->fg = 3;
     yt_puths(s,strd(wond));
     s->fg = svcol;
     yt_line(s,Y0244);
     get_player(s,player);
     for (loopi = 1 ; loopi <= hits ; loopi++) {
          yt_sound(s,1);
     }
     if (hits > 3) {
          yt_news(s,Y0245,s->alias,strd(wond));
     }
     yt_addcr(s,prize);
     *badin = 0;
     yt_pause(s,3.0f);
}

VOID
yt_prtcr(                              /* collect/check port credits         */
YTSES *s,
LONG collect)
{
     LONG ip;
     LONG np;
     LONG wc;
     FLOAT pc;
     DOUBLE tc;

     yt_blank(s);
     get_player(s,s->me);
     if (s->rec.plr.ports < 1.0f) {
          s->blink = 1;
          yt_hline(s,Y0246);
          return;
     }
     if (collect != 0) {
          yt_put(s,Y0247);
     }
     else {
          yt_put(s,Y0248);
     }
     yt_line(s,Y0249);
     yt_blank(s);
     tc = 0.0;
     np = 0;
     wc = 0;
     for (ip = 1 ; ip <= s->prtend - s->secend ; ip++) {
          get_port(s,ip);
          if (s->rec.prt.owner == s->me) {
               pc = s->rec.prt.treas;
               np++;
               if (pc != 0.0f) {
                    wc++;
                    tc = pc + tc;
                    yt_pad(s,14,Y0039,strs(s->rec.prt.sector));
                    yt_pads(s,25,recname(s));
                    yt_pad(s,20,Y0250,strs(pc));
                    yt_line(s,Y0251,strd(tc));
                    if (collect != 0) {
                         s->rec.prt.treas = 0.0f;
                         put_port(s,ip);
                    }
               }
          }
     }
     if (tc != 0.0) {
          yt_blank(s);
     }
     yt_line(s,Y0252,strs((FLOAT)np));
     yt_line(s,Y0253,strs((FLOAT)wc));
     yt_line(s,Y0254,strs((FLOAT)(np - wc)));
     yt_line(s,Y0255,strd(tc));
     yt_blank(s);
     if (collect != 0) {
          yt_line(s,Y0256,strd(tc));
          get_player(s,s->me);
          s->rec.plr.ports = (FLOAT)np;
          s->rec.plr.credits = dtos(s->rec.plr.credits + tc);
          put_player(s,s->me);
     }
     else {
          yt_line(s,Y0257,strd(tc));
     }
}

VOID
yt_sndtg(                              /* toggle remote sound                */
YTSES *s)
{
     CHAR sndlb[LINSIZ];

     ytu_copy(sndlb,sizeof(sndlb),yt_msg(s,Y0258));
     s->sndrem = !s->sndrem;
     if (s->local) {
          s->sndloc = s->sndrem;
     }
     if (s->sndrem) {
          yt_line(s,Y0259,sndlb);
          yt_sound(s,1);
     }
     else {
          yt_line(s,Y0260,sndlb);
     }
}

VOID
yt_infos(                              /* player info/status screen          */
YTSES *s)
{
     LONG infc;
     FLOAT cargo;
     DOUBLE vnum;
     CHAR ck[LINSIZ];
     CHAR sn[LINSIZ];

     yt_clock(s);
     infc = s->fg;
     s->fg = 2;
     yt_blank(s);
     yt_pads(s,20,"");
     yt_line(s,Y0261);
     yt_blank(s);
     yt_line(s,Y0262,s->alias);
     yt_line(s,Y0263,s->tleft);
     yt_tminf(s);
     get_player(s,s->me);
     vnum = s->rec.plr.credits;
     yt_line(s,Y0264);
     yt_pad(s,26,Y0265,strd(vnum));
     yt_pad(s,23,Y0266,strs(s->rec.plr.sector));
     yt_line(s,Y0267);
     yt_pad(s,26,Y0268,strs(s->rec.plr.turns));
     yt_pad(s,23,Y0269,strs(s->rec.plr.holds));
     yt_line(s,Y0267);
     vnum = s->rec.plr.figs;
     yt_pad(s,26,Y0270,strd(vnum));
     cargo = s->rec.plr.ore;
     yt_pad(s,17,Y0271);
     if (cargo != 0.0f) {
          s->hi = 1;
          s->fg = 7;
          s->bg = 4;
     }
     yt_pads(s,6,strs(cargo));
     s->fg = 2;
     s->bg = 0;
     yt_line(s,Y0267);
     yt_pad(s,26,Y0272,strs(s->rec.plr.mines));
     cargo = s->rec.plr.org;
     yt_pad(s,17,Y0273);
     if (cargo != 0.0f) {
          s->hi = 1;
          s->fg = 7;
          s->bg = 4;
     }
     yt_pads(s,6,strs(cargo));
     s->fg = 2;
     s->bg = 0;
     yt_line(s,Y0267);
     yt_pad(s,26,Y0274,strs(s->rec.plr.missiles));
     cargo = s->rec.plr.equ;
     yt_pad(s,17,Y0275);
     if (cargo != 0.0f) {
          s->hi = 1;
          s->fg = 7;
          s->bg = 4;
     }
     yt_pads(s,6,strs(cargo));
     s->fg = 2;
     s->bg = 0;
     yt_line(s,Y0267);
     if (s->rec.plr.scanner == 0.0f) {
          ytu_copy(sn,sizeof(sn),yt_msg(s,Y0276));
     }
     else {
          ytu_copy(sn,sizeof(sn),yt_msg(s,Y0277));
     }
     yt_pad(s,26,Y0278,sn);
     yt_pad(s,23,Y0279,strs(s->rec.plr.ports));
     yt_line(s,Y0267);
     vnum = s->rec.plr.shields;
     yt_pad(s,26,Y0280,strd(vnum));
     if (s->nocloak) {
          ytu_copy(ck,sizeof(ck),yt_msg(s,Y0281));
     }
     else {
          ytu_copy(ck,sizeof(ck),yt_join("%s%%",
               strs(sint(smul(s->rec.plr.cloak,100.0f)))));
     }
     yt_pad(s,23,Y0282,ck);
     yt_line(s,Y0267);
     yt_pad(s,26,Y0283,strs(s->rec.plr.forces));
     yt_pad(s,23,Y0284,strs(s->rec.plr.bolts));
     yt_line(s,Y0267);
     yt_line(s,Y0285);
     s->fg = infc;
}

static VOID
spies_spy(                             /* heading of a report                */
YTSES *s)
{
     CHAR spyn[LINSIZ];

     yt_blank(s);
     if (s->spies_rpted != 0) {
          return;
     }
     s->spies_rpted = 1;
     s->spy[IDX(s->spies_i)][1] = (SHORT)s->spies_spys;
     yt_sound(s,9);
     ytu_copy(spyn,sizeof(spyn),strs((FLOAT)s->spies_i));
     spyn[0] = '#';
     yt_hline(s,Y0286,spyn,strs((FLOAT)s->spies_spys));
     yt_blank(s);
}

VOID
yt_spies(                              /* spy hunting reports                */
YTSES *s,
LONG nspies)
{
     SHORT adjw[6];
     LONG otem;
     LONG pnum;
     LONG uncl;
     FLOAT r1;
     DOUBLE nfgt;
     CHAR onam[LINSIZ];
     CHAR stxt[LINSIZ];
     LONG loops;

     if (nspies == 0) {
          return;
     }
     for (s->spies_i = 1 ; s->spies_i <= nspies ; s->spies_i++) {
          s->fg = 7;
          s->spies_spys = s->spy[IDX(s->spies_i)][0];
          if (s->spy[IDX(s->spies_i)][1] == s->spies_spys
            && s->spy[IDX(s->spies_i)][1] != 0) {
               goto nxt;
          }
          s->spies_rpted = 0;
          get_sector(s,s->spies_spys);
          if (s->spies_spys == s->hole1 || s->spies_spys == s->hole2) {
               spies_spy(s);
               yt_alert(s,Y0044);
          }
          if (s->rec.sec.mines != 0.0f) {
               spies_spy(s);
               yt_alert(s,Y0045,strs(s->rec.sec.mines));
          }
          pnum = (LONG)s->rec.sec.planet;
          if (pnum > 0) {
               yt_ldpln(s,pnum);
               get_planet(s,pnum);
               spies_spy(s);
               yt_hline(s,Y0047,recname(s),strs(sint(s->rec.pln.forces)));
               get_sector(s,s->spies_spys);
          }
          s->spies_fs = -1;
          for (s->spies_si = 2 ; s->spies_si <= s->plrend ; s->spies_si++) {
               if (s->spies_si != s->me && s->shpsec[IDX(s->spies_si)]
                 == s->spies_spys) {
                    uncl = 0;
                    r1 = rnd(s);
                    if (s->shpclk[IDX(s->spies_si)] < r1
                      && s->shpclk[IDX(s->spies_si)] != 0.0f) {
                         spies_spy(s);
                         yt_hline(s,Y0287);
                         s->shpclk[IDX(s->spies_si)] = 0.0f;
                         uncl = 1;
                         yt_sound(s,4);
                    }
                    if (s->shpclk[IDX(s->spies_si)] == 0.0f || uncl != 0) {
                         spies_spy(s);
                         if (s->spies_fs != 0) {
                              yt_hline(s,Y0049);
                         }
                         s->spies_fs = 0;
                         get_player(s,s->spies_si);
                         s->spies_nshp++;
                         ytu_copy(stxt,sizeof(stxt),
                              yt_join("    %s",recname(s)));
                         if (s->rec.plr.team > 0.0f) {
                              ytu_cat(stxt,sizeof(stxt),
                                   yt_text(s,Y0050,strs(s->rec.plr.team)));
                         }
                         nfgt = s->rec.plr.figs;
                         ytu_cat(stxt,sizeof(stxt),
                              yt_text(s,Y0051,strd(nfgt),
                              strs(s->rec.plr.shields)));
                         s->hi = 1;
                         yt_lines(s,stxt);
                    }
               }
          }
          get_sector(s,s->spies_spys);
          if (s->rec.sec.figs == 0.0f || s->rec.sec.figown == s->me) {
               goto nxt;
          }
          s->spies_fown = (LONG)s->rec.sec.figown;
          get_sector(s,s->spies_spys);
          spies_spy(s);
          yt_puth(s,Y0052);
          nfgt = s->rec.sec.figs;
          yt_fmt(s,stxt,sizeof(stxt),Y0053,strd(nfgt));
          s->hi = 1;
          if (s->spies_fown == -1) {
               ytu_copy(onam,sizeof(onam),yt_msg(s,Y0054));
               yt_line(s,Y0055,stxt,onam);
          }
          else if (s->spies_fown == -2) {
               ytu_copy(onam,sizeof(onam),yt_msg(s,Y0056));
               yt_line(s,Y0055,stxt,onam);
          }
          else {
               get_player(s,s->spies_fown);
               ytu_copy(onam,sizeof(onam),recname(s));
               if (s->rec.plr.team != 0.0f) {
                    otem = (LONG)s->rec.plr.team;
                    s->spies_nshp++;
                    ytu_cat(onam,sizeof(onam),yt_text(s,Y0058,
                         yt_rights(strs((FLOAT)otem),
                              (ytu_len(strs((FLOAT)otem)) - 1))));
                    get_sector(s,otem);
                    if (s->rec.sec.tmnlen > 0.0f) {
                         ytu_cat(onam,sizeof(onam),
                              yt_join(" [%s]",lefts(s->rec.sec.name,
                              scint(s->rec.sec.tmnlen))));
                    }
               }
               yt_line(s,Y0055,stxt,onam);
          }
nxt:
          if (s->spies_rpted != 0) {
               yt_blank(s);
               yt_flush(s);
               yt_anyky(s);
          }
          get_sector(s,s->spies_spys);
          s->spies_spys = 0;
          memset(adjw,0,sizeof(adjw));
          adjw[0] = scint(s->rec.sec.warp[0]);
          adjw[1] = scint(s->rec.sec.warp[1]);
          adjw[2] = scint(s->rec.sec.warp[2]);
          adjw[3] = scint(s->rec.sec.warp[3]);
          adjw[4] = scint(s->rec.sec.warp[4]);
          adjw[5] = scint(s->rec.sec.warp[5]);
          loops = 0;
          while (s->spies_spys == 0) {
               if (++loops > YT_LOOPS) {
                    s->spies_spys = s->spy[IDX(s->spies_i)][0];
                    break;             /* no way out: stays where it is      */
               }
               s->spies_spys = adjw[sidx(sint(smul(rnd(s),6.0f)))];
          }
          s->spy[IDX(s->spies_i)][0] = (SHORT)s->spies_spys;
     }
     s->fg = 0;
}
