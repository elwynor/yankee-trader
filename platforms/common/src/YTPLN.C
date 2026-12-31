/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTPLN.C - Planets.                                                     *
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

/* ---- Planets: production, landing rights, invasion, moving -------------- */

VOID
yt_mvpln(                              /* move planet to another sector      */
YTSES *s,
LONG dest,
LONG from,
LONG *failed,
LONG show)
{
     LONG it;
     LONG plrec;
     FLOAT fr;
     FLOAT r1;
     CHAR lz[LINSIZ];
     CHAR plnam[LINSIZ];

     *failed = 0;
     get_sector(s,from);
     if (s->rec.sec.planet == s->plnend - s->prtend) {
          yt_blank(s);
          yt_line(s,Y0175,s->first);
          yt_line(s,Y0176);
          *failed = 1;
          return;
     }
     s->secrec = dest + s->plrend;
     get_record(s,s->secrec);
     if (s->rec.sec.planet > 0.0f) {
          yt_blank(s);
          yt_line(s,Y0177);
          *failed = 1;
     }
     get_sector(s,from);
     plrec = (LONG)sadd(s->rec.sec.planet,(FLOAT)s->prtend);
     s->rec.sec.planet = 0.0f;
     put_sector(s,from);
     get_record(s,plrec);
     ytu_copy(plnam,sizeof(plnam),recname(s));
     r1 = rnd(s);
     if (r1 > 0.995f || *failed == 1) {
          s->rec.pln.namlen = 0.0f;
          rec_noname(s);
          put_record(s,plrec);
          yt_blank(s);
          yt_blank(s);
          yt_hline(s,Y0178,plnam);
          yt_news(s,Y0179,plnam,s->alias);
          yt_sound(s,3);
          get_player(s,s->me);
          fr = s->rec.plr.figs;
          it = 2;
          yt_rndrp(s,&s->mvpln_rr,&fr,it);
          s->rec.plr.figs = ssub(s->rec.plr.figs,s->mvpln_rr);
          put_player(s,s->me);
          if (s->mvpln_rr > 0.0f) {
               yt_fmt(s,lz,sizeof(lz),Y0180,strs(s->mvpln_rr));
               yt_line(s,Y0181,lz);
               yt_news(s,Y0060,s->alias,lz);
               *failed = 1;
          }
          return;
     }
     if (plrec - s->prtend == 1) {
          yt_blank(s);
          yt_line(s,Y0182);
          fr = (FLOAT)(s->secend - s->plrend);
          *failed = 1;
wanderernewsector:
          yt_randn(s,&s->mvpln_rr,fr);
          s->secrec = (LONG)sadd(s->mvpln_rr,(FLOAT)s->plrend);
          get_record(s,s->secrec);
          if (s->rec.sec.planet > 0.0f) {
               goto wanderernewsector;
          }
          goto moved;
     }
     if (show != 0) {
          yt_blank(s);
          yt_blank(s);
          yt_line(s,Y0183,plnam);
          yt_sound(s,4);
     }
moved:
     get_record(s,s->secrec);
     if (s->rec.sec.mines != 0.0f) {
          *failed = 1;
     }
     if (s->rec.sec.figs != 0.0f) {
          s->target = (LONG)s->rec.sec.figown;
          yt_mates(s,(FLOAT)s->target);
          if (!s->tmate) {
               *failed = 1;
          }
          get_record(s,s->secrec);
     }
     s->rec.sec.planet = (FLOAT)(plrec - s->prtend);
     put_record(s,s->secrec);
     get_player(s,s->me);
     s->rec.plr.turns = ssub(s->rec.plr.turns,10.0f);
     s->rec.plr.sector = (FLOAT)dest;
     put_player(s,s->me);
}

VOID
yt_landp(                              /* planet landing permission check    */
YTSES *s,
LONG *denied)
{
     LONG deadg;
     FLOAT grndf;
     FLOAT ownr;
     FLOAT r1;
     FLOAT r2;
     CHAR pname[LINSIZ];

     *denied = 0;
     yt_ldpln(s,s->plnrec - s->prtend);
     get_record(s,s->plnrec);
     ownr = s->rec.pln.owner;
     grndf = s->rec.pln.forces;
     ytu_copy(pname,sizeof(pname),recname(s));
     deadg = 0;
     if (sint(grndf) <= 0.0f || ownr == s->me) {
          return;
     }
     yt_mates(s,ownr);
     if (s->tmate) {
          return;
     }
     if (ownr != s->me) {
          yt_blank(s);
          if (ownr > 1.0f && ownr <= s->plrend) {
               get_player(s,ownr);
               deadg = (LONG)s->rec.plr.killer;
          }
          if (deadg != 0 || ownr == 0.0f) {
               yt_line(s,Y0184);
               yt_sound(s,1);
               yt_pause(s,2.0f);
               get_record(s,s->plnrec);
               ownr = grndf;
               r1 = rnd(s);
               r2 = rnd(s);
               grndf = sint(smul(smul(r1,r2),grndf));
               yt_line(s,Y0185);
               yt_line(s,Y0186,strs(grndf),strs(ownr));
               s->rec.pln.forces = grndf;
               if (grndf > 0.0f) {
                    s->rec.pln.owner = (FLOAT)s->me;
               }
               else {
                    s->rec.pln.owner = 0.0f;
               }
               put_record(s,s->plnrec);
               yt_pause(s,5.0f);
               return;
          }
          yt_line(s,Y0187,pname);
          yt_put(s,Y0188);
          s->blink = 1;
          s->fg = 3;
          yt_hline(s,Y0189);
          *denied = 1;
          s->fg = 6;
     }
}

VOID
yt_invad(                              /* ground force planet attack         */
YTSES *s,
LONG *failed,
FLOAT *troops)
{
     LONG ocolr;
     FLOAT defnd;
     CHAR plant[LINSIZ];
     CHAR result[LINSIZ];

     yt_blank(s);
     ocolr = s->fg;
     *failed = 0;
     yt_ldpln(s,s->plnrec - s->prtend);
     get_record(s,s->plnrec);
     defnd = sint(s->rec.pln.forces);
     ytu_copy(plant,sizeof(plant),recname(s));
     get_player(s,s->me);
     s->rec.plr.forces = ssub(s->rec.plr.forces,*troops);
     put_player(s,s->me);
     yt_news(s,Y0190,s->alias,plant,strs(*troops));
     s->blink = 1;
     yt_hline(s,Y0191);
     yt_blank(s);
     yt_sound(s,2);
     while (defnd > 0.0f && *troops > 0.0f) {
          if (rnd(s) > 0.4f) {
               *troops = sint(ssub(*troops,smul(rnd(s),defnd)));
               if (*troops < 0.0f) {
                    *troops = 0.0f;
               }
               s->fg = 3;
               yt_line(s,Y0192,strs(*troops));
          }
          else {
               defnd = sint(ssub(defnd,smul(rnd(s),*troops)));
               if (defnd < 0.0f) {
                    defnd = 0.0f;
               }
               s->fg = 4;
               yt_line(s,Y0193,strs(defnd));
               yt_sound(s,2);
          }
     }
     s->fg = ocolr;
     yt_blank(s);
     if (defnd <= 0.0f) {
          ytu_copy(result,sizeof(result),yt_msg(s,Y0194));
          yt_hlines(s,result);
          yt_news(s,Y0195,result);
          yt_sound(s,1);
          if (*troops > 0.0f) {
               yt_blank(s);
               s->blink = 1;
               yt_hline(s,Y0196);
               yt_news(s,Y0197,s->alias,plant);
               yt_sound(s,1);
               defnd = (FLOAT)s->me;
          }
          else {
               defnd = 0.0f;
               *troops = 0.0f;
          }
          get_record(s,s->plnrec);
          s->rec.pln.owner = defnd;
          s->rec.pln.forces = sint(*troops);
          put_record(s,s->plnrec);
          *failed = 0;
     }
     else {
          get_record(s,s->plnrec);
          s->rec.pln.forces = sint(defnd);
          put_record(s,s->plnrec);
          s->blink = 1;
          yt_fmt(s,result,sizeof(result),Y0198,strs(sint(defnd)));
          yt_news(s,Y0195,result);
          yt_hlines(s,result);
          *failed = 1;
     }
}

VOID
yt_mypln(                              /* list player's planets              */
YTSES *s)
{
     LONG nonef;
     LONG sectn;

     s->fg = 2;
     yt_blank(s);
     yt_line(s,Y0199);
     yt_blank(s);
     nonef = 1;
     s->fg = 3;
     for (sectn = 1 ; sectn <= s->secend - s->plrend ; sectn++) {
          get_sector(s,sectn);
          if (s->rec.sec.planet != 0.0f) {
               get_planet(s,s->rec.sec.planet);
               if (s->rec.pln.owner == s->me) {
                    yt_hline(s,Y0200,s->rec.pln.name,strs((FLOAT)sectn));
                    nonef = 0;
               }
          }
     }
     if (nonef != 0) {
          s->blink = 1;
          yt_hline(s,Y0201);
     }
}

VOID
yt_prfit(                              /* two-way trade profit report for    */
                                       /*     adjacent sectors               */
YTSES *s)
{
     SHORT warps[6];
     LONG ai;
     LONG ap;
     LONG found;
     LONG icom;
     LONG ptype;
     LONG tt;
     FLOAT pfac[4];
     FLOAT pft;
     FLOAT pprd[4];
     FLOAT pqty[4];
     FLOAT prch[4];
     FLOAT tmin;
     FLOAT xp[4];
     CHAR adty[LINSIZ];
     CHAR ft[LINSIZ];
     CHAR msgl[LINSIZ];

     found = 0;
     s->fg = 7;
     yt_blank(s);
     yt_hline(s,Y0202);
     yt_blank(s);
     get_record(s,s->secrec);
     s->target = (LONG)s->rec.sec.port;
     if (s->target == 0 || s->target == 1) {
          yt_hline(s,Y0203);
          return;
     }
     memset(warps,0,sizeof(warps));
     warps[0] = scint(s->rec.sec.warp[0]);
     warps[1] = scint(s->rec.sec.warp[1]);
     warps[2] = scint(s->rec.sec.warp[2]);
     warps[3] = scint(s->rec.sec.warp[3]);
     warps[4] = scint(s->rec.sec.warp[4]);
     warps[5] = scint(s->rec.sec.warp[5]);
     get_port(s,s->target);
     ptype = (LONG)s->rec.prt.cls;
     memset(pqty,0,sizeof(pqty));
     memset(pprd,0,sizeof(pprd));
     memset(pfac,0,sizeof(pfac));
     memset(prch,0,sizeof(prch));
     pqty[1] = s->rec.prt.stock[0];
     pqty[2] = s->rec.prt.stock[1];
     pqty[3] = s->rec.prt.stock[2];
     pprd[1] = s->rec.prt.prod[0];
     pprd[2] = s->rec.prt.prod[1];
     pprd[3] = s->rec.prt.prod[2];
     pqty[1] = s->rec.prt.stock[0];
     pqty[2] = s->rec.prt.stock[1];
     pqty[3] = s->rec.prt.stock[2];
     pprd[1] = s->rec.prt.prod[0];
     pprd[2] = s->rec.prt.prod[1];
     pprd[3] = s->rec.prt.prod[2];
     pfac[1] = s->rec.prt.elas[0];
     pfac[2] = s->rec.prt.elas[1];
     pfac[3] = s->rec.prt.elas[2];
     yt_daynm(s,&s->day,s->year);
     tmin = sdiv(yt_timer(s),60.0f);
     s->day = sadd(ssub(s->day,s->rec.prt.day),
          sdiv(ssub(tmin,s->rec.prt.time),1440.0f));
     if (s->day > 10.0f || s->day < 0.0f) {
          s->day = 10.0f;
     }
     for (icom = 1 ; icom <= 3 ; icom++) {
          pqty[IDX(icom)] = sadd(pqty[IDX(icom)],smul(pprd[IDX(icom)],s->day));
          if (sdiv(pqty[IDX(icom)],10.0f) > pprd[IDX(icom)]) {
               pprd[IDX(icom)] = sdiv(pqty[IDX(icom)],10.0f);
          }
          prch[IDX(icom)] = sint(sadd(smul(s->baspri[IDX(icom)],
               ssub(1.0f,sdiv(smul(pfac[IDX(icom)],pqty[IDX(icom)]),
               smul(pprd[IDX(icom)],1000.0f)))),0.5f));
          if (prch[IDX(icom)] < 1.0f) {
               prch[IDX(icom)] = 1.0f;
          }
     }
     if (ptype == 1) {
          ytu_copy(ft,sizeof(ft),yt_msg(s,Y0070));
     }
     else if (ptype == 2) {
          ytu_copy(ft,sizeof(ft),yt_msg(s,Y0071));
     }
     else {
          ytu_copy(ft,sizeof(ft),yt_msg(s,Y0072));
     }
     for (ai = 0 ; ai <= 5 ; ai++) {
          if (warps[IDX(ai)] > 1) {
               get_sector(s,warps[IDX(ai)]);
               ap = (LONG)s->rec.sec.port;
               if (ap != 0) {
                    get_port(s,ap);
                    tt = (LONG)s->rec.prt.cls;
                    if (ptype != tt) {
                         memset(pqty,0,sizeof(pqty));
                         memset(pprd,0,sizeof(pprd));
                         memset(pfac,0,sizeof(pfac));
                         memset(xp,0,sizeof(xp));
                         pqty[1] = s->rec.prt.stock[0];
                         pqty[2] = s->rec.prt.stock[1];
                         pqty[3] = s->rec.prt.stock[2];
                         pprd[1] = s->rec.prt.prod[0];
                         pprd[2] = s->rec.prt.prod[1];
                         pprd[3] = s->rec.prt.prod[2];
                         pfac[1] = s->rec.prt.elas[0];
                         pfac[2] = s->rec.prt.elas[1];
                         pfac[3] = s->rec.prt.elas[2];
                         yt_daynm(s,&s->day,s->year);
                         tmin = sdiv(yt_timer(s),60.0f);
                         s->day = sadd(ssub(s->day,s->rec.prt.day),
                              sdiv(ssub(tmin,s->rec.prt.time),1440.0f));
                         if (s->day > 10.0f || s->day < 0.0f) {
                              s->day = 10.0f;
                         }
                         for (icom = 1 ; icom <= 3 ; icom++) {
                              pqty[IDX(icom)] = sadd(pqty[IDX(icom)],
                                   smul(pprd[IDX(icom)],s->day));
                              if (sdiv(pqty[IDX(icom)],
                                   10.0f) > pprd[IDX(icom)]) {
                                   pprd[IDX(icom)] =
                                        sdiv(pqty[IDX(icom)],10.0f);
                              }
                              xp[IDX(icom)] =
                                   sint(sadd(smul(s->baspri[IDX(icom)],
                                   ssub(1.0f,
                                        sdiv(smul(pfac[IDX(icom)],
                                        pqty[IDX(icom)]),
                                   smul(pprd[IDX(icom)],1000.0f)))),0.5f));
                              if (xp[IDX(icom)] < 1.0f) {
                                   xp[IDX(icom)] = 1.0f;
                              }
                         }
                         s->prfit_nr++;
                         pft =
                              sadd(sabs(ssub(prch[IDX(4 - ptype)],
                              xp[IDX(4 - ptype)])),
                              sabs(ssub(prch[IDX(4 - tt)],xp[IDX(4 - tt)])));
                         if (tt == 1) {
                              ytu_copy(adty,sizeof(adty),yt_msg(s,Y0852));
                         }
                         else if (tt == 2) {
                              ytu_copy(adty,sizeof(adty),yt_msg(s,Y0853));
                         }
                         else {
                              ytu_copy(adty,sizeof(adty),yt_msg(s,Y0778));
                         }
                         if ((ptype == 1 && tt == 2)
                           || (tt == 1 && ptype == 2)) {
                              s->fg = 3;
                         }
                         if ((ptype == 1 && tt == 3)
                           || (tt == 1 && ptype == 3)) {
                              s->fg = 2;
                         }
                         if ((ptype == 2 && tt == 3)
                           || (tt == 2 && ptype == 3)) {
                              s->fg = 1;
                         }
                         ytu_copy(msgl,sizeof(msgl),
                              yt_join("%s,%s %s%s @ ",
                              yt_rights(yt_join("  %s",
                              strs((FLOAT)(s->secrec - s->plrend))),4),
                              yt_rights(yt_join("  %s",strs(warps[IDX(ai)])),
                                   4),ft,
                              adty));
                         ytu_cat(msgl,sizeof(msgl),
                              yt_text(s,Y0074,lefts(yt_join("%s   ",
                              strs(pft)),4)));
                         yt_hlines(s,msgl);
                         found = 1;
                    }
               }
          }
     }
     if (found == 0) {
          yt_hline(s,Y0204);
     }
}

VOID
yt_ldpln(                              /* load planet record into            */
                                       /*     stock/production arrays        */
YTSES *s,
LONG planet)
{
     LONG i;
     FLOAT minute;
     FLOAT today;

     yt_daynm(s,&s->day,s->year);
     get_planet(s,planet);
     s->prod[1] = s->rec.pln.prod[0];
     s->prod[2] = s->rec.pln.prod[1];
     s->prod[3] = s->rec.pln.prod[2];
     s->amt[1] = s->rec.pln.stock[0];
     s->amt[2] = s->rec.pln.stock[1];
     s->amt[3] = s->rec.pln.stock[2];
     s->amt[4] = s->rec.pln.figs;
     s->amt[5] = s->rec.pln.missiles;
     s->amt[6] = s->rec.pln.mines;
     s->amt[7] = s->rec.pln.bank;
     s->amt[8] = s->rec.pln.forces;
     s->amt[9] = s->rec.pln.bolts;
     s->prod[4] = sint(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]));
     s->prod[5] = sint(sdiv(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]),
          2500.0f));
     s->prod[6] = sint(sdiv(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]),
          25000.0f));
     s->prod[9] = sint(smul(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]),
          0.00001f));
     today = s->day;
     minute = sdiv(yt_timer(s),60.0f);
     s->day = sadd(ssub(s->day,s->rec.pln.day),
          sdiv(ssub(minute,s->rec.pln.time),1440.0f));
     if (s->day > 10.0f || s->day < 0.0f) {
          s->day = 10.0f;
     }
     s->pinc[1] = dtos(s->amt[7] / 10000.0);
     s->pinc[2] = dtos(s->amt[7] / 20000.0);
     s->pinc[3] = dtos(s->amt[7] / 30000.0);
     s->pinc[4] = dtos(s->amt[7] / 500.0);
     s->pinc[5] = dtos(s->amt[7] * 0.00001);
     s->pinc[6] = dtos(s->amt[7] * 0.000004);
     s->pinc[8] = dtos(s->amt[7] / 10000.0);
     s->pinc[9] = dtos(s->amt[7] * 0.00000004);
     s->amt[7] = dint(s->amt[7] + s->amt[7] * smul(s->day,0.01f));
     s->amt[8] = dint(s->amt[8] + s->amt[8] * s->day * 0.01f
          + smul(s->pinc[8],s->day));
     for (i = 1 ; i <= 3 ; i++) {
          s->prod[IDX(i)] =
               sadd(s->prod[IDX(i)],smul(smul(s->prod[IDX(i)],s->day),0.01f));
     }
     for (i = 1 ; i <= 6 ; i++) {
          s->prod[IDX(i)] = sadd(s->prod[IDX(i)],s->pinc[IDX(i)]);
          s->amt[IDX(i)] = s->amt[IDX(i)] + smul(s->prod[IDX(i)],s->day);
          if (s->amt[IDX(i)] > smul(s->prod[IDX(i)],10.0f) && i < 4) {
               s->prod[IDX(i)] = dtos(s->amt[IDX(i)] / 10.0 + s->pinc[IDX(i)]);
          }
     }
     s->prod[9] = sadd(s->prod[9],s->pinc[9]);
     s->amt[9] = s->amt[9] + smul(s->prod[9],s->day);
     s->rec.pln.day = today;
     s->rec.pln.prod[0] = ssub(s->prod[1],s->pinc[1]);
     s->rec.pln.prod[1] = ssub(s->prod[2],s->pinc[2]);
     s->rec.pln.prod[2] = ssub(s->prod[3],s->pinc[3]);
     s->rec.pln.stock[0] = dtos(s->amt[1]);
     s->rec.pln.stock[1] = dtos(s->amt[2]);
     s->rec.pln.stock[2] = dtos(s->amt[3]);
     s->rec.pln.missiles = dtos(s->amt[5]);
     s->rec.pln.forces = dtos(s->amt[8]);
     s->rec.pln.time = minute;
     s->rec.pln.bolts = dtos(s->amt[9]);
     s->rec.pln.bank = dtos(s->amt[7]);
     s->rec.pln.mines = dtos(s->amt[6]);
     s->rec.pln.figs = dtos(s->amt[4]);
     put_planet(s,planet);
}

/* ---- Planets: landing, cargo, bank, naming, moving ---------------------- */

VOID
yt_shoplanet(                          /* planet stock and production        */
YTSES *s)
{
     LONG ix;

     yt_getme(s);
     yt_ldpln(s,s->plnrec - s->prtend);
     get_record(s,s->plnrec);
     ytu_copy(s->npname,sizeof(s->npname),recname(s));
     yt_blank(s);
     yt_say(s,Y0513,s->npname);
     yt_para(s,Y0514);
     ytu_copy(s->io,sizeof(s->io),
          yt_msg(s,Y0767));
     yt_says(s,s->io);
     for (ix = 1 ; ix <= 6 ; ix++) {
          yt_puts(s,s->itname[IDX(ix)]);
          yt_rjust(s,13,strs(sint(s->prod[IDX(ix)])));
          yt_rjust(s,11,strd(dint(s->amt[IDX(ix)])));
          yt_rjust(s,12,strd(s->hold[IDX(ix)]));
          yt_blank(s);
     }
     yt_puts(s,s->itname[7]);
     yt_rjust(s,13,strd(dfrac(s->amt[7],0.01f)));
     yt_rjust(s,11,strd(dint(s->amt[7])));
     yt_rjust(s,12,strd(s->credits));
     yt_blank(s);
     yt_puts(s,s->itname[8]);
     yt_rjust(s,13,strd(dint(s->pinc[8] + s->amt[8] * 0.01f)));
     yt_rjust(s,11,strd(dint(s->amt[8])));
     yt_rjust(s,12,strs(s->forces));
     yt_blank(s);
     yt_puts(s,s->itname[9]);
     yt_rjust(s,13,strs(sint(s->prod[9])));
     yt_rjust(s,11,strd(dint(s->amt[9])));
     yt_rjust(s,12,strs(s->bolts));
     yt_blank(s);
}

SHORT
st_pmv_ask(                            /* YT.BAS 985                         */
YTSES *s)
{
     yt_para(s,Y0515);
     s->flag = 0;
     yt_sensr(s,s->warp,&s->flag,s->fownam);
     yt_prompt(s,Y0516);
     return yt_ask(s,S_PMV_SECT);
}

SHORT
st_pmv_sect(                           /* number typed: YT.BAS 992           */
YTSES *s)
{
     s->tempb = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->tempb == s->cursec) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0517));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     if (s->tempb < 1.0f || s->tempb > s->secend - s->plrend) {
          yt_fmt(s,s->io,sizeof(s->io),Y0518,
               strs((FLOAT)(s->secend - s->plrend)));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     s->num = (FLOAT)s->cursec;
     s->tempb = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     yt_blank(s);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0758));
     yt_prompts(s,s->io);
     s->flag = 1;
     yt_pathf(s,(LONG)s->num,(LONG)s->tempb,&s->flag);
     if (s->flag != 0) {
          return go(s,S_PLN_ASK);
     }
     yt_say(s,Y0519,strs(s->num),strs(s->tempb));
     yt_blank(s);
     s->pathsc = (LONG)s->num;
     s->pathl = 0;
     yt_prompts(s,strs(s->num));
     return go(s,S_PMV_COST);
}

SHORT
st_pmv_cost(                           /* YT.BAS 1019                        */
YTSES *s)
{
     s->pathsc = s->path[IDX(s->pathsc)][1];
     s->lncnt = 0;
     if (s->pathsc != 0) {
          ytu_copy(s->io,sizeof(s->io),strs((FLOAT)s->pathsc));
          if (s->path[IDX(s->pathsc)][1] != 0) {
               ytu_cat(s->io,sizeof(s->io),",");
          }
          yt_prompts(s,s->io);
          if (yt_col(s) > 74) {
               yt_blank(s);
          }
          s->pathl += 10;
          return go(s,S_PMV_COST);
     }
     yt_blank(s);
     yt_fmt(s,s->io,sizeof(s->io),Y0520,strs(sdiv((FLOAT)s->pathl,10.0f)),
          strs((FLOAT)s->pathl));
     yt_paras(s,s->io);
     yt_getme(s);
     if (s->pathl > s->turns) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0521));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     yt_say(s,Y0522,strs(s->turns));
     return yt_askyn(s,S_PMV_YN,Y0523);
}

SHORT
st_pmv_yn(                             /* answer: YT.BAS 1041                */
YTSES *s)
{
     if (strcmp(s->io,"N") == 0 || s->io[0] == '\0'
       || strcmp(s->io,"Y") != 0) {
          return go(s,S_PLN_ASK);
     }
     s->hi = 1;
     s->blink = 1;
     yt_para(s,Y0524);
     s->pathsc = (LONG)s->num;
     s->lncnt = 0;
     s->flag = 0;
     s->mvlast = 0;
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0525));
     yt_prompts(s,s->io);
     return go(s,S_PMV_STEP);
}

SHORT
st_pmv_step(                           /* YT.BAS 1053                        */
YTSES *s)
{
     s->pathsc = s->path[IDX(s->pathsc)][1];
     if (s->pathsc != 0) {
          ytu_copy(s->io,sizeof(s->io),strs((FLOAT)s->pathsc));
          yt_prompts(s,s->io);
          if (s->pathsc == s->tempb) {
               s->mvlast = 1;
          }
          yt_mvpln(s,s->pathsc,(LONG)s->num,&s->flag,s->mvlast);
          s->num = (FLOAT)s->pathsc;
          if (s->flag != 0) {
               return go(s,S_SEC_ENTER);
          }
          else {
               return yt_yield(s,S_PMV_MOVED);
          }
     }
     yt_getme(s);
     return go(s,S_SEC_ENTER);
}

SHORT
st_pmv_moved(                          /* YT.BAS 1060                        */
YTSES *s)
{
     return go(s,S_PMV_STEP);
}

SHORT
st_grn_ask(                            /* YT.BAS 1064                        */
YTSES *s)
{
     get_record(s,s->plnrec);
     s->there = s->rec.pln.forces;
     yt_getme(s);
     s->fg = 6;
     yt_blank(s);
     yt_prompt(s,Y0526,strs(sadd(s->there,s->forces)));
     return yt_ask(s,S_GRN_COUNT);
}

SHORT
st_grn_count(                          /* number typed: YT.BAS 1072          */
YTSES *s)
{
     FLOAT grnamt;

     if (s->io[0] == '\0') {
          return go(s,S_PLN_ASK);
     }
     grnamt = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     s->tempb = sadd(ssub(s->forces,grnamt),s->there);
     if (s->tempb < 0.0f || grnamt < 0.0f) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0527));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     get_record(s,s->plnrec);
     s->rec.pln.forces = grnamt;
     s->rec.pln.owner = 0.0f;
     if (grnamt >= 1.0f) {
          yt_blank(s);
          s->hi = 1;
          s->blink = 1;
          yt_fmt(s,s->io,sizeof(s->io),Y0528,strs(grnamt));
          yt_says(s,s->io);
          s->rec.pln.owner = (FLOAT)s->me;
          yt_sound(s,4);
     }
     put_record(s,s->plnrec);
     yt_getme(s);
     s->rec.plr.forces = sint(s->tempb);
     put_player(s,s->me);
     return go(s,S_PLN_ASK);
}

SHORT
st_lnd_start(                          /* YT.BAS 1098                        */
YTSES *s)
{
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0529));
     yt_paras(s,s->io);
     yt_getme(s);
     get_record(s,s->secrec);
     s->i = (LONG)s->rec.sec.planet;
     if (s->i != 0) {
          if (s->busy != NULL && s->busy(s,YT_BUSY_PLANET,s->i)) {
               yt_warn(s,Y0743);
               return go(s,S_CMD_ASK);
          }
          s->fg = 6;
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0768));
          yt_paras(s,s->io);
          s->plnrec = s->i + s->prtend;
          yt_landp(s,&s->flag);
          if (s->flag != 0) {
               get_record(s,s->plnrec);
               yt_fmt(s,s->io,sizeof(s->io),Y0530,
                    strs(sint(s->rec.pln.forces)),strs(s->forces));
               yt_paras(s,s->io);
               if (s->forces < 1.0f) {
                    return go(s,S_SEC_ENTER);
               }
               s->io[0] = '\0';
               return yt_askyn(s,S_LND_FORCE,Y0531);
          }
          return go(s,S_PLN_LAND);
     }
     yt_para(s,Y0532);
     s->plncst = 25000;
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0769));
     yt_says(s,s->io);
     yt_getme(s);
     yt_say(s,Y0533,strd(s->credits));
     if (s->plncst > s->credits) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0770));
          yt_warns(s,s->io);
          return go(s,S_SEC_ENTER);
     }
     return yt_askyn(s,S_LND_BUY,Y0534);
}

SHORT
st_lnd_force(                          /* answer: YT.BAS 1116                */
YTSES *s)
{
     if (strcmp(s->io,"Y") == 0) {
          yt_prompt(s,Y0535,strs(s->forces));
          return yt_ask(s,S_LND_TROOP);
     }
     else {
          return go(s,S_SEC_ENTER);
     }
}

SHORT
st_lnd_buy(                            /* answer: YT.BAS 1145                */
YTSES *s)
{
     if (strcmp(s->io,"Y") != 0) {
          return go(s,S_SEC_ENTER);
     }
     for (s->i = s->prtend + 2 ; s->i <= s->plnend ; s->i++) {
          get_player(s,s->i);
          if (s->rec.plr.namlen == 0.0f) {
               s->plnrec = s->i;
               break;
          }
          if (s->i >= s->plnend) {
               yt_warn(s,Y0536);
               ytu_copy(s->io,sizeof(s->io),
                    yt_msg(s,Y0771));
               yt_says(s,s->io);
               return go(s,S_SEC_ENTER);
          }
     }
     s->ret_plname = S_LND_MADE;
     return go(s,S_PNM_ASK);
}

SHORT
st_lnd_troop(                          /* number typed: YT.BAS 1120          */
YTSES *s)
{
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f || s->num > s->forces) {
          return go(s,S_SEC_ENTER);
     }
     yt_invad(s,&s->flag,&s->num);
     if (s->flag != 0) {
          return go(s,S_SEC_ENTER);
     }
     return go(s,S_PLN_LAND);
}

SHORT
st_lnd_made(                           /* YT.BAS 1161                        */
YTSES *s)
{
     if (s->plnam[0] == '\0') {
          return go(s,S_SEC_ENTER);
     }
     get_record(s,s->plnrec);
     s->rec.pln.prod[0] = 1.0f;
     s->rec.pln.prod[1] = 1.0f;
     s->rec.pln.prod[2] = 1.0f;
     s->rec.pln.stock[0] = 10.0f;
     s->rec.pln.stock[1] = 10.0f;
     s->rec.pln.stock[2] = 10.0f;
     s->rec.pln.mines = 0.0f;
     s->rec.pln.missiles = 0.0f;
     s->rec.pln.owner = (FLOAT)s->me;
     s->rec.pln.forces = 1.0f;
     s->rec.pln.bolts = 0.0f;
     s->rec.pln.bank = 0.0f;
     s->rec.pln.figs = 30.0f;
     put_record(s,s->plnrec);
     get_record(s,s->secrec);
     s->rec.sec.planet = (FLOAT)(s->plnrec - s->prtend);
     put_record(s,s->secrec);
     yt_daynm(s,&s->day,s->year);
     s->tmqty = sint(sdiv(yt_timer(s),60.0f));
     get_record(s,s->plnrec);
     s->rec.pln.day = s->day;
     s->rec.pln.time = s->tmqty;
     put_record(s,s->plnrec);
     yt_addcr(s,(FLOAT)(-s->plncst));
     yt_news(s,Y0537,s->alias,s->plnam);
     yt_para(s,Y0538,s->plnam);
     yt_sound(s,4);
     ytu_copy(s->io,sizeof(s->io),
          yt_msg(s,Y0772));
     yt_paras(s,s->io);
     return go(s,S_SEC_ENTER);
}

SHORT
st_pln_land(                           /* YT.BAS 1195                        */
YTSES *s)
{
     yt_shoplanet(s);
     return go(s,S_PLN_ASK);
}

SHORT
st_pln_ask(                            /* YT.BAS 1231                        */
YTSES *s)
{
     s->lncnt = 0;
     yt_getme(s);
     yt_para(s,Y0539,strd(s->hold[0] - s->hold[1] - s->hold[2] - s->hold[3]));
     yt_blank(s);
     s->fg = 6;
     s->flag = 0;
     yt_fmt(s,s->io,sizeof(s->io),Y0540,s->tleft);
     yt_getme(s);
     yt_ldpln(s,s->plnrec - s->prtend);
     yt_prompts(s,s->io);
     return yt_ask(s,S_PLN_CMD);
}

SHORT
st_pln_cmd(                            /* line typed: YT.BAS 1242            */
YTSES *s)
{
     if (s->io[0] == '\0') {
          return go(s,S_TAK_ALL);
     }
     if (strcmp(s->io,"I") == 0) {
          yt_infos(s);
          return go(s,S_PLN_ASK);
     }
     if (strcmp(s->io,"N") == 0) {
          s->ret_plname = S_PLN_ASK;
          return go(s,S_PNM_ASK);
     }
     if (strcmp(s->io,"S") == 0) {
          s->flag = 1;
          yt_sensr(s,s->warp,&s->flag,s->fownam);
          return go(s,S_PLN_ASK);
     }
     if (strcmp(s->io,"Q") == 0) {
          s->ret_quit = S_PLN_ASK;
          return go(s,S_QUI_ASK);
     }
     if (strcmp(s->io,"D") == 0) {
          yt_shoplanet(s);
          return go(s,S_PLN_ASK);
     }
     ytu_copy(s->io,sizeof(s->io),lefts(s->io,1));
     switch ((SHORT)ytu_instr(1,"F!MPC1234569LTAB$",s->io)) {
     case 1:
          return go(s,S_GRN_ASK);
     case 2:
          return go(s,S_PMV_ASK);
     case 3:
          return go(s,S_MOV_SHOW);
     case 4:
          return go(s,S_DOC_START);
     case 5:
          return go(s,S_COM_START);
     case 6:
     case 7:
     case 8:
     case 9:
     case 10:
     case 11:
     case 12:
          return go(s,S_TAK_ASK);
     case 13:
          return go(s,S_SEC_ENTER);
     case 14:
          return go(s,S_GIV_ASK);
     case 15:
          return go(s,S_TAK_ALL);
     case 16:
          return go(s,S_BNK_ASK);
     case 17:
          return go(s,S_RAI_ASK);
     }
     if (strcmp(s->io,"?") != 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0762));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     yt_para(s,Y0306);
     yt_para(s,Y0541);
     yt_say(s,Y0542);
     yt_say(s,Y0543);
     yt_say(s,Y0544);
     yt_say(s,Y0545);
     yt_say(s,Y0546);
     yt_say(s,Y0547);
     yt_say(s,Y0548);
     yt_say(s,Y0549);
     yt_say(s,Y0550);
     yt_say(s,Y0551);
     yt_say(s,Y0552);
     yt_say(s,Y0553);
     yt_say(s,Y0554);
     yt_say(s,Y0555);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0556));
     yt_says(s,s->io);
     return go(s,S_PLN_ASK);
}

SHORT
st_tak_ask(                            /* YT.BAS 1294                        */
YTSES *s)
{
     s->itcost = dtos(ytu_val(s->io));
     if (yterr != 0) {
          return yt_trap(s);
     }
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0557));
     if (s->itcost == 1.0f) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0558));
     }
     else if (s->itcost == 2.0f) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0559));
     }
     else if (s->itcost == 3.0f) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0560));
     }
     else if (s->itcost == 4.0f) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0561));
     }
     else if (s->itcost == 5.0f) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0562));
     }
     else if (s->itcost == 6.0f) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0563));
     }
     else {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0564));
     }
     yt_paras(s,s->io);
     s->tempa = dtos(s->hold[0] - s->hold[1] - s->hold[2] - s->hold[3]);
     if (s->tempa > dint(s->amt[sidx(s->itcost)]) || s->itcost > 3.0f) {
          s->tempa = dtos(dint(s->amt[sidx(s->itcost)]));
     }
     yt_blank(s);
     yt_prompt(s,Y0565,strs(s->tempa));
     return yt_ask(s,S_TAK_COUNT);
}

SHORT
st_tak_count(                          /* number typed: YT.BAS 1306          */
YTSES *s)
{
     if (s->io[0] == '\0') {
          s->num = s->tempa;
     }
     else {
          s->num = dtos(dint(ytu_val(s->io)));
          if (yterr != 0) {
               return yt_trap(s);
          }
     }
     if (s->num > dint(s->amt[sidx(s->itcost)]) || s->num < 0.0f) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0773));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     if (s->tempa < s->num) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0566));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     yt_getme(s);
     if (s->itcost == 1.0f) {
          s->rec.plr.ore = dtos(s->hold[sidx(s->itcost)] + s->num);
     }
     if (s->itcost == 2.0f) {
          s->rec.plr.org = dtos(s->hold[sidx(s->itcost)] + s->num);
     }
     if (s->itcost == 3.0f) {
          s->rec.plr.equ = dtos(s->hold[sidx(s->itcost)] + s->num);
     }
     if (s->itcost == 4.0f) {
          s->rec.plr.figs = dtos(s->hold[sidx(s->itcost)] + s->num);
     }
     if (s->itcost == 5.0f) {
          s->rec.plr.missiles = dtos(s->hold[sidx(s->itcost)] + s->num);
     }
     if (s->itcost == 6.0f) {
          s->rec.plr.mines = dtos(s->hold[sidx(s->itcost)] + s->num);
     }
     if (s->itcost == 9.0f) {
          s->rec.plr.bolts = sadd(s->bolts,s->num);
     }
     put_player(s,s->me);
     get_record(s,s->plnrec);
     if (s->itcost == 1.0f) {
          s->rec.pln.stock[0] = dtos(s->amt[sidx(s->itcost)] - s->num);
     }
     if (s->itcost == 2.0f) {
          s->rec.pln.stock[1] = dtos(s->amt[sidx(s->itcost)] - s->num);
     }
     if (s->itcost == 3.0f) {
          s->rec.pln.stock[2] = dtos(s->amt[sidx(s->itcost)] - s->num);
     }
     if (s->itcost == 4.0f) {
          s->rec.pln.figs = dtos(s->amt[sidx(s->itcost)] - s->num);
     }
     if (s->itcost == 5.0f) {
          s->rec.pln.missiles = dtos(s->amt[sidx(s->itcost)] - s->num);
     }
     if (s->itcost == 6.0f) {
          s->rec.pln.mines = dtos(s->amt[sidx(s->itcost)] - s->num);
     }
     if (s->itcost == 9.0f) {
          s->rec.pln.bolts = dtos(s->amt[sidx(s->itcost)] - s->num);
     }
     put_record(s,s->plnrec);
     s->amt[sidx(s->itcost)] = s->amt[sidx(s->itcost)] - s->num;
     yt_getme(s);
     return go(s,S_PLN_ASK);
}

SHORT
st_tak_all(                            /* YT.BAS 1335                        */
YTSES *s)
{
     FLOAT freeh;
     FLOAT tbolt;
     FLOAT tmine;
     FLOAT tmisl;
     DOUBLE tfigs;

     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0567));
     yt_paras(s,s->io);
     yt_getme(s);
     tfigs = dint(s->amt[4]);
     tmisl = dtos(dint(s->amt[5]));
     tmine = dtos(dint(s->amt[6]));
     tbolt = dtos(dint(s->amt[9]));
     s->rec.plr.figs = dtos(s->figs + tfigs);
     s->rec.plr.missiles = sadd(s->missiles,tmisl);
     s->rec.plr.mines = sadd(s->mines,tmine);
     s->rec.plr.bolts = sadd(s->bolts,tbolt);
     put_player(s,s->me);
     yt_para(s,Y0568);
     yt_para(s,Y0060,s->itname[4],strd(tfigs));
     yt_say(s,Y0060,s->itname[5],strs(tmisl));
     yt_say(s,Y0060,s->itname[6],strs(tmine));
     ytu_copy(s->io,sizeof(s->io),yt_join("%s%s",s->itname[9],strs(tbolt)));
     yt_says(s,s->io);
     get_record(s,s->plnrec);
     s->rec.pln.figs = dtos(s->amt[4] - tfigs);
     s->rec.pln.missiles = dtos(s->amt[5] - tmisl);
     s->rec.pln.mines = dtos(s->amt[6] - tmine);
     s->rec.pln.bolts = dtos(s->amt[9] - tbolt);
     put_record(s,s->plnrec);
     s->flag = 0;
     for (s->itcost = 3.0f ; s->itcost >= 1.0f ; s->itcost =
       ssub(s->itcost,1.0f)) {
          yt_getme(s);
          freeh = dtos(s->hold[0] - s->hold[1] - s->hold[2] - s->hold[3]);
          s->num = dtos(dint(s->amt[sidx(s->itcost)]));
          if (freeh < s->num) {
               s->num = freeh;
          }
          if (s->itcost == 3.0f) {
               s->rec.plr.equ = dtos(s->hold[sidx(s->itcost)] + s->num);
          }
          if (s->itcost == 2.0f) {
               s->rec.plr.org = dtos(s->hold[sidx(s->itcost)] + s->num);
          }
          if (s->itcost == 1.0f) {
               s->rec.plr.ore = dtos(s->hold[sidx(s->itcost)] + s->num);
          }
          put_player(s,s->me);
          get_record(s,s->plnrec);
          if (s->itcost == 3.0f) {
               s->rec.pln.stock[2] = dtos(s->amt[sidx(s->itcost)] - s->num);
          }
          if (s->itcost == 2.0f) {
               s->rec.pln.stock[1] = dtos(s->amt[sidx(s->itcost)] - s->num);
          }
          if (s->itcost == 1.0f) {
               s->rec.pln.stock[0] = dtos(s->amt[sidx(s->itcost)] - s->num);
          }
          put_record(s,s->plnrec);
          ytu_copy(s->io,sizeof(s->io),yt_join("%s%s",
               s->itname[sidx(s->itcost)],strs(s->num)));
          yt_says(s,s->io);
     }
     return go(s,S_PLN_ASK);
}

SHORT
st_giv_ask(                            /* YT.BAS 1382                        */
YTSES *s)
{
     yt_para(s,Y0569);
     yt_para(s,Y0570);
     yt_para(s,Y0571);
     yt_say(s,Y0572);
     yt_say(s,Y0573);
     yt_say(s,Y0574);
     yt_say(s,Y0575);
     yt_blank(s);
     yt_prompt(s,Y0576);
     return yt_ask(s,S_GIV_ITEM);
}

SHORT
st_giv_item(                           /* line typed: YT.BAS 1399            */
YTSES *s)
{
     if (s->io[0] == '\0' || ytu_instr(1,"CSFMB",s->io) == 0) {
          return go(s,S_PLN_ASK);
     }
     s->flag = 0;
     if (strcmp(s->io,"C") == 0) {
          yt_getme(s);
          yt_ldpln(s,s->plnrec - s->prtend);
          if (s->hold[1] == 0.0 && s->hold[2] == 0.0 && s->hold[3] == 0.0) {
               ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0577));
               yt_warns(s,s->io);
               return go(s,S_PLN_ASK);
          }
          yt_blank(s);
          for (s->tempa = 1.0f ; s->tempa <= 3.0f ; s->tempa =
            sadd(s->tempa,1.0f)) {
               if (smul(s->prod[sidx(s->tempa)],10.0f)
                 < s->hold[sidx(s->tempa)] + s->amt[sidx(s->tempa)]) {
                    s->num = dtos(dint(s->hold[sidx(s->tempa)]
                         + s->amt[sidx(s->tempa)]) / 10.0 + 1.0);
                    s->prod[sidx(s->tempa)] = s->num;
               }
               s->amt[sidx(s->tempa)] = s->amt[sidx(s->tempa)]
                    + s->hold[sidx(s->tempa)];
               s->hold[sidx(s->tempa)] = 0.0;
          }
          get_player(s,s->me);
          s->rec.plr.equ = 0.0f;
          s->rec.plr.org = 0.0f;
          s->rec.plr.ore = 0.0f;
          put_player(s,s->me);
          get_record(s,s->plnrec);
          s->rec.pln.prod[0] = ssub(s->prod[1],s->pinc[1]);
          s->rec.pln.prod[1] = ssub(s->prod[2],s->pinc[2]);
          s->rec.pln.prod[2] = ssub(s->prod[3],s->pinc[3]);
          s->rec.pln.stock[0] = dtos(s->amt[1]);
          s->rec.pln.stock[1] = dtos(s->amt[2]);
          s->rec.pln.stock[2] = dtos(s->amt[3]);
          put_record(s,s->plnrec);
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0578));
          yt_says(s,s->io);
     }
     if (strcmp(s->io,"B") == 0) {
          get_player(s,s->me);
          s->rec.plr.bolts = 0.0f;
          put_player(s,s->me);
          get_record(s,s->plnrec);
          s->rec.pln.bolts = dtos(s->amt[9] + s->bolts);
          put_record(s,s->plnrec);
          yt_blank(s);
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0579));
          s->blink = 1;
          yt_says(s,s->io);
     }
     if (strcmp(s->io,"S") == 0) {
          get_player(s,s->me);
          s->rec.plr.missiles = 0.0f;
          put_player(s,s->me);
          get_record(s,s->plnrec);
          s->rec.pln.missiles = dtos(s->amt[5] + s->missiles);
          put_record(s,s->plnrec);
          yt_blank(s);
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0580));
          s->blink = 1;
          yt_says(s,s->io);
     }
     if (strcmp(s->io,"F") == 0) {
          yt_blank(s);
          yt_prompt(s,Y0581,strd(s->figs));
          return yt_ask(s,S_GIV_COUNT);
     }
     return go(s,S_GIV_MINES);
}

SHORT
st_giv_count(                          /* number typed: YT.BAS 1463          */
YTSES *s)
{
     if (s->io[0] == '\0') {
          return go(s,S_PLN_ASK);
     }
     s->num = dtos(ytu_val(s->io));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 0.0f || s->num > s->figs) {
          return go(s,S_PLN_ASK);
     }
     get_player(s,s->me);
     s->rec.plr.figs = dtos(s->figs - s->num);
     put_player(s,s->me);
     get_record(s,s->plnrec);
     s->rec.pln.figs = dtos(s->amt[4] + s->num);
     put_record(s,s->plnrec);
     yt_blank(s);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0582));
     s->blink = 1;
     yt_says(s,s->io);
     return go(s,S_GIV_MINES);
}

SHORT
st_giv_mines(                          /* YT.BAS 1459                        */
YTSES *s)
{
     if (strcmp(s->io,"M") == 0) {
          get_player(s,s->me);
          s->rec.plr.mines = 0.0f;
          put_player(s,s->me);
          get_record(s,s->plnrec);
          s->rec.pln.mines = dtos(s->amt[6] + s->mines);
          put_record(s,s->plnrec);
          yt_blank(s);
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0583));
          s->blink = 1;
          yt_says(s,s->io);
     }
     yt_getme(s);
     yt_ldpln(s,s->plnrec - s->prtend);
     if (s->flag == 1) {
          yt_sound(s,1);
     }
     else {
          yt_sound(s,4);
     }
     return go(s,S_PLN_ASK);
}

SHORT
st_bnk_ask(                            /* YT.BAS 1494                        */
YTSES *s)
{
     get_record(s,s->plnrec);
     s->bankb = s->rec.pln.bank;
     s->fg = 6;
     yt_para(s,Y0584,s->npname);
     yt_blank(s);
     yt_prompt(s,Y0585,strd(s->bankb + s->credits));
     return yt_ask(s,S_BNK_SUM);
}

SHORT
st_bnk_sum(                            /* number typed: YT.BAS 1503          */
YTSES *s)
{
     DOUBLE newcr;

     if (s->io[0] == '\0') {
          return go(s,S_PLN_ASK);
     }
     s->lost = dint(ytu_val(s->io));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->lost < 0.0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0586));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     newcr = s->credits - s->lost + s->bankb;
     if (newcr < 0.0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0587));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     get_record(s,s->plnrec);
     s->rec.pln.bank = dtos(s->lost);
     put_record(s,s->plnrec);
     s->credits = newcr;
     s->io[0] = '\0';
     if (s->lost > 0.0) {
          yt_fmt(s,s->io,sizeof(s->io),Y0588,strd(s->lost));
     }
     ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0589));
     yt_paras(s,s->io);
     yt_sound(s,4);
     s->tempc = dtos(s->bankb - s->lost);
     yt_addcr(s,s->tempc);
     return go(s,S_PLN_ASK);
}

SHORT
st_rai_ask(                            /* YT.BAS 1529                        */
YTSES *s)
{
     yt_getme(s);
     yt_ldpln(s,s->plnrec - s->prtend);
     s->flag = 0;
     yt_para(s,Y0590);
     yt_para(s,Y0591,strd(s->credits));
     yt_blank(s);
     yt_prompt(s,Y0592);
     return yt_ask(s,S_RAI_SUM);
}

SHORT
st_rai_sum(                            /* number typed: YT.BAS 1540          */
YTSES *s)
{
     DOUBLE spend;

     spend = dint(ytu_val(s->io));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (spend < 1.0) {
          return go(s,S_PLN_ASK);
     }
     if (spend > s->credits) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0593));
          yt_warns(s,s->io);
          return go(s,S_PLN_ASK);
     }
     spend = spend / 250.0;
     yt_fmt(s,s->io,sizeof(s->io),Y0594,strd(spend));
     yt_paras(s,s->io);
     s->itcost = sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]);
     for (s->tempa = 1.0f ; s->tempa <= 3.0f ; s->tempa =
       sadd(s->tempa,1.0f)) {
          s->prod[sidx(s->tempa)] = dtos(s->prod[sidx(s->tempa)] + spend);
     }
     s->tempa = ssub(sint(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3])),
          sint(s->itcost));
     if (s->tempa != 0.0f) {
          yt_fmt(s,s->io,sizeof(s->io),Y0595,strs(s->tempa));
          s->flag = 1;
          yt_prompts(s,s->io);
     }
     s->tempa = ssub(sint(sdiv(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]),
          2500.0f)),sint(sdiv(s->itcost,2500.0f)));
     if (s->tempa != 0.0f) {
          yt_fmt(s,s->io,sizeof(s->io),Y0596,strs(s->tempa));
          yt_prompts(s,s->io);
     }
     s->tempa = ssub(sint(sdiv(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]),
          25000.0f)),sint(sdiv(s->itcost,25000.0f)));
     if (s->tempa != 0.0f) {
          yt_fmt(s,s->io,sizeof(s->io),Y0597,strs(s->tempa));
          yt_prompts(s,s->io);
     }
     s->tempa = ssub(sint(smul(sadd(sadd(s->prod[1],s->prod[2]),s->prod[3]),
          0.000004f)),sint(smul(s->itcost,0.000004f)));
     if (s->tempa != 0.0f) {
          yt_fmt(s,s->io,sizeof(s->io),Y0598,strs(s->tempa));
          yt_prompts(s,s->io);
     }
     if (s->flag != 0) {
          yt_blank(s);
     }
     s->tempc = dtos(spend * 250.0);
     yt_addcr(s,-s->tempc);
     get_record(s,s->plnrec);
     s->rec.pln.prod[0] = ssub(s->prod[1],s->pinc[1]);
     s->rec.pln.prod[1] = ssub(s->prod[2],s->pinc[2]);
     s->rec.pln.prod[2] = ssub(s->prod[3],s->pinc[3]);
     s->rec.pln.stock[0] = dtos(s->amt[1]);
     s->rec.pln.stock[1] = dtos(s->amt[2]);
     s->rec.pln.stock[2] = dtos(s->amt[3]);
     put_record(s,s->plnrec);
     yt_getme(s);
     return go(s,S_PLN_ASK);
}

SHORT
st_pnm_ask(                            /* YT.BAS 1589                        */
YTSES *s)
{
     s->plnam[0] = '\0';
     if (s->plnrec - s->prtend == 1 || s->plnrec == s->plnend
       || s->plnrec == s->plnend - 1) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0599));
          yt_warns(s,s->io);
          return go(s,s->ret_plname);
     }
     yt_blank(s);
     yt_prompt(s,Y0600);
     return yt_ask(s,S_PNM_NAME);
}

SHORT
st_pnm_name(                           /* line typed: YT.BAS 1599            */
YTSES *s)
{
     ytu_trims(s->io);
     if (s->io[0] == '\0') {
          return go(s,s->ret_plname);
     }
     if (strcmp(s->io,"The Wanderer") == 0 || strcmp(s->io,"Xannoron") == 0
       || strcmp(s->io,"Mercenary Base") == 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0601));
          yt_warns(s,s->io);
          return go(s,s->ret_plname);
     }
     ytu_copy(s->io,sizeof(s->io),lefts(s->io,41));
     yt_blank(s);
     ytu_copy(s->plnam,sizeof(s->plnam),s->io);
     return yt_askyn(s,S_PNM_YN,Y0602,s->plnam);
}

SHORT
st_pnm_yn(                             /* answer: YT.BAS 1611                */
YTSES *s)
{
     if (strcmp(s->io,"N") == 0) {
          return go(s,S_PNM_ASK);
     }
     get_record(s,s->plnrec);
     rec_setname(s,s->plnam);
     s->rec.pln.namlen = (FLOAT)ytu_len(s->plnam);
     put_record(s,s->plnrec);
     return go(s,s->ret_plname);
}
