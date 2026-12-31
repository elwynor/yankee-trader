/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTMAP.C - Path finder, star map, sensors and the computer.             *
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

/* ---- Path finder, star map, sensors, trade routes, hazards -------------- */

static VOID
stmap_enque(                           /* add a sector to the scan           */
YTSES *s)
{
     LONG qp;

     if (s->stmap_nbsec == 0 || s->path[IDX(s->stmap_nbsec)][1] != 0) {
          return;
     }
     s->path[IDX(s->stmap_nbsec)][1] = -1;
     if (s->stmap_nextq == 0) {
          s->stmap_nextq = s->stmap_nbsec;
          return;
     }
     if (s->stmap_nextq > s->stmap_nbsec) {
          s->path[IDX(s->stmap_nbsec)][0] = (SHORT)s->stmap_nextq;
          s->stmap_nextq = s->stmap_nbsec;
          return;
     }
     qp = s->stmap_nextq;
     while (s->path[IDX(qp)][0] < s->stmap_nbsec && s->path[IDX(qp)][0] > 0) {
          qp = s->path[IDX(qp)][0];
     }
     s->path[IDX(s->stmap_nbsec)][0] = s->path[IDX(qp)][0];
     s->path[IDX(qp)][0] = (SHORT)s->stmap_nbsec;
}

SHORT
st_map_start(                          /* YT-SUB.BAS 13                      */
YTSES *s)
{
     yt_blank(s);
     s->fg = 3;
     yt_hline(s,Y0033);
     yt_blank(s);
     s->fg = 7;
     yt_hline(s,Y0034);
     yt_blank(s);
     memset(s->path,0,sizeof(s->path));
     get_player(s,s->me);
     s->stmap_tm = (LONG)s->rec.plr.team;
     s->stmap_sect = (LONG)s->rec.plr.sector;
     s->path[IDX(s->stmap_sect)][0] = 0;
     s->path[IDX(s->stmap_sect)][1] = -1;
     s->stmap_nextq = 0;
     s->stmap_dist = 0;
     s->stmap_dshwn = FALSE;
     s->stmap_lines = 4;
     s->stmap_conts = 0;
     return go(s,S_MAP_SCAN);
}

SHORT
st_map_scan(                           /* YT-SUB.BAS 31                      */
YTSES *s)
{
     SHORT warps[6];
     LONG owner;
     LONG prodi;
     LONG ptype;
     LONG tmidx;
     GBOOL owntm;
     FLOAT cap[4];
     FLOAT elas[4];
     FLOAT minute;
     FLOAT price[4];
     FLOAT qty[4];
     DOUBLE sz;
     CHAR equst[LINSIZ];
     CHAR orest[LINSIZ];
     CHAR orgst[LINSIZ];
     CHAR pnam[LINSIZ];
     CHAR ss[LINSIZ];

     if (s->stmap_sect != 0) {
          get_sector(s,s->stmap_sect);
          memset(warps,0,sizeof(warps));
          warps[0] = scint(s->rec.sec.warp[0]);
          warps[1] = scint(s->rec.sec.warp[1]);
          warps[2] = scint(s->rec.sec.warp[2]);
          warps[3] = scint(s->rec.sec.warp[3]);
          warps[4] = scint(s->rec.sec.warp[4]);
          warps[5] = scint(s->rec.sec.warp[5]);
          s->stmap_nbsec = warps[0];
          stmap_enque(s);
          s->stmap_nbsec = warps[1];
          stmap_enque(s);
          s->stmap_nbsec = warps[2];
          stmap_enque(s);
          s->stmap_nbsec = warps[3];
          stmap_enque(s);
          s->stmap_nbsec = warps[4];
          stmap_enque(s);
          s->stmap_nbsec = warps[5];
          stmap_enque(s);
          if (s->rec.sec.port != 0.0f) {
               yt_daynm(s,&s->day,s->year);
               get_port(s,s->rec.sec.port);
               ptype = (LONG)s->rec.prt.cls;
               owner = (LONG)s->rec.prt.owner;
               owntm = FALSE;
               if (s->stmap_tm != 0) {
                    for (tmidx = 1 ; tmidx <= 4 ; tmidx++) {
                         if (s->member[IDX(tmidx)] == owner) {
                              owntm = TRUE;
                         }
                    }
               }
               if (((s->stmap_what == ptype && s->stmap_what < 4
                 && strcmp(s->stmap_sells,"S") == 0)
                 || (s->stmap_what < 4 && s->stmap_what != ptype
                 && strcmp(s->stmap_sells,"B") == 0) || s->stmap_what == 4
                 || (s->stmap_what == 5 && owner != s->me && owner > 0
                 && owntm) || (s->stmap_what == 6 && owner == s->me)
                 || (s->stmap_what == 7 && ((s->stmap_tm > 0 && !owntm)
                 || s->stmap_tm == 0) && owner != s->me && owner > 0)
                 || (s->stmap_what == 8 && owner == 0)) && ptype != 0) {
                    memset(qty,0,sizeof(qty));
                    memset(cap,0,sizeof(cap));
                    memset(elas,0,sizeof(elas));
                    memset(price,0,sizeof(price));
                    qty[1] = s->rec.prt.stock[0];
                    qty[2] = s->rec.prt.stock[1];
                    qty[3] = s->rec.prt.stock[2];
                    cap[1] = s->rec.prt.prod[0];
                    cap[2] = s->rec.prt.prod[1];
                    cap[3] = s->rec.prt.prod[2];
                    elas[1] = s->rec.prt.elas[0];
                    elas[2] = s->rec.prt.elas[1];
                    elas[3] = s->rec.prt.elas[2];
                    owner = (LONG)s->rec.prt.owner;
                    minute = sdiv(yt_timer(s),60.0f);
                    s->day = sadd(ssub(s->day,s->rec.prt.day),
                         sdiv(ssub(minute,s->rec.prt.time),1440.0f));
                    if (s->day > 10.0f || s->day < 0.0f) {
                         s->day = 10.0f;
                    }
                    for (prodi = 1 ; prodi <= 3 ; prodi++) {
                         qty[IDX(prodi)] = sadd(qty[IDX(prodi)],
                              smul(cap[IDX(prodi)],s->day));
                         if (sdiv(qty[IDX(prodi)],10.0f) > cap[IDX(prodi)]) {
                              cap[IDX(prodi)] = sdiv(qty[IDX(prodi)],10.0f);
                         }
                         price[IDX(prodi)] =
                              sint(sadd(smul(s->baspri[IDX(prodi)],
                              ssub(1.0f,
                                   sdiv(smul(elas[IDX(prodi)],qty[IDX(prodi)]),
                              smul(cap[IDX(prodi)],1000.0f)))),0.5f));
                         if (price[IDX(prodi)] < 1.0f) {
                              price[IDX(prodi)] = 1.0f;
                         }
                    }
                    if (!s->stmap_dshwn) {
                         s->fg = 1;
                         yt_hline(s,Y0035,strs((FLOAT)s->stmap_dist));
                         s->stmap_lines++;
                    }
                    ytu_copy(orest,sizeof(orest),yt_msg(s,Y0036));
                    ytu_copy(orgst,sizeof(orgst),yt_msg(s,Y0037));
                    ytu_copy(equst,sizeof(equst),yt_msg(s,Y0038));
                    if (s->rec.prt.cls == 3.0f) {
                         ytu_copy(orest,sizeof(orest),yt_text(s,Y0849,orest));
                    }
                    else {
                         ytu_copy(orest,sizeof(orest),yt_text(s,Y0850,orest));
                    }
                    if (s->rec.prt.cls == 2.0f) {
                         ytu_copy(orgst,sizeof(orgst),yt_text(s,Y0849,orgst));
                    }
                    else {
                         ytu_copy(orgst,sizeof(orgst),yt_text(s,Y0850,orgst));
                    }
                    if (s->rec.prt.cls == 1.0f) {
                         ytu_copy(equst,sizeof(equst),yt_text(s,Y0849,equst));
                    }
                    else {
                         ytu_copy(equst,sizeof(equst),yt_text(s,Y0850,equst));
                    }
                    ytu_cat(orest,sizeof(orest),
                         yt_join("%s  ",
                         yt_rights(yt_join(" %s",strs(price[1])),3)));
                    ytu_cat(orgst,sizeof(orgst),
                         yt_join("%s  ",
                         yt_rights(yt_join(" %s",strs(price[2])),3)));
                    ytu_cat(equst,sizeof(equst),
                         yt_rights(yt_join(" %s",strs(price[3])),3));
                    sz = sint(sadd(sdiv(sadd(sadd(cap[1],cap[2]),cap[3]),
                         10000.0f),0.5f));
                    ytu_copy(ss,sizeof(ss),yt_rights(
                         yt_text(s,Y0851,strd(sz)),7));
                    s->fg = 2;
                    ytu_copy(pnam,sizeof(pnam),recname(s));
                    if (owner != 0) {
                         s->hi = 1;
                    }
                    yt_put(s,Y0039,lefts(yt_join("%s      ",
                         strs((FLOAT)s->stmap_sect)),6));
                    if (s->stmap_sect == 1) {
                         orest[0] = '\0';
                         orgst[0] = '\0';
                         equst[0] = '\0';
                         ss[0] = '\0';
                         ytu_copy(pnam,sizeof(pnam),yt_msg(s,Y0040));
                    }
                    if (ptype == 3) {
                         s->fg = 7;
                    }
                    else {
                         s->fg = 6;
                    }
                    yt_puths(s,orest);
                    if (ptype == 2) {
                         s->fg = 7;
                    }
                    else {
                         s->fg = 6;
                    }
                    yt_puths(s,orgst);
                    if (ptype == 1) {
                         s->fg = 7;
                    }
                    else {
                         s->fg = 6;
                    }
                    yt_puths(s,equst);
                    s->fg = 2;
                    yt_puts(s,ss);
                    s->fg = 3;
                    if (s->stmap_sect != 1 && owner != 0) {
                         s->fg = 1;
                         get_player(s,owner);
                         ytu_copy(pnam,sizeof(pnam),
                              yt_join("> %s",s->rec.plr.name));
                         ytu_trims(pnam);
                    }
                    if (owner == s->me) {
                         s->fg = 5;
                    }
                    if (s->stmap_sect == 1) {
                         s->fg = 3;
                         s->blink = 1;
                    }
                    yt_hlines(s,lefts(pnam,26));
                    s->stmap_dshwn = TRUE;
                    s->stmap_lines++;
               }
          }
          if (s->stmap_conts != 0) {
               s->stmap_lines = 0;
          }
          s->stmap_sect = s->path[IDX(s->stmap_sect)][0];
          if (s->stmap_lines > 22) {
               s->stmap_lines = 0;
               s->fg = 3;
               yt_puth(s,Y0041);
               s->stmap_key[0] = '\0';
               return go(s,S_MAP_MORE);
          }
          return go(s,S_MAP_NEXT);
     }
     return go(s,S_MAP_NEXT);
}

SHORT
st_map_more(                           /* YT-SUB.BAS 149                     */
YTSES *s)
{
     if (!(strcmp(s->stmap_key,"Y") != 0 && strcmp(s->stmap_key,"N") != 0
       && strcmp(s->stmap_key,"+") != 0)) {
          return go(s,S_MAP_MOREK);
     }
     return yt_ask(s,S_MAP_KEY);
}

SHORT
st_map_morek(                          /* YT-SUB.BAS 149                     */
YTSES *s)
{
     yt_lines(s,s->stmap_key);
     if (strcmp(s->stmap_key,"+") == 0) {
          s->stmap_conts = 1;
     }
     if (strcmp(s->stmap_key,"N") == 0) {
          return go(s,S_MAP_END);
     }
     return go(s,S_MAP_NEXT);
}

SHORT
st_map_key(                            /* key pressed: YT-SUB.BAS 150        */
YTSES *s)
{
     ytu_copy(s->stmap_key,sizeof(s->stmap_key),s->key);
     if (strcmp(s->stmap_key,"\015") == 0) {
          ytu_copy(s->stmap_key,sizeof(s->stmap_key),"Y");
     }
     ytu_upper(s->stmap_key);
     return go(s,S_MAP_MORE);
}

SHORT
st_map_next(                           /* YT-SUB.BAS 32                      */
YTSES *s)
{
     if (s->stmap_sect != 0) {
          return go(s,S_MAP_SCAN);
     }
     s->stmap_sect = s->stmap_nextq;
     s->stmap_nextq = 0;
     s->stmap_dshwn = FALSE;
     s->stmap_dist++;
     if (s->stmap_sect != 0) {
          return go(s,S_MAP_SCAN);
     }
     return go(s,S_MAP_END);
}

SHORT
st_map_end(                            /* YT-SUB.BAS 167                     */
YTSES *s)
{
     yt_blank(s);
     return go(s,s->ret_stmap);
}

VOID
yt_pathf(                              /* breadth-first path finder between  */
                                       /*     sectors                        */
YTSES *s,
LONG from,
LONG to,
LONG *useavd)
{
     SHORT cx;
     SHORT qe;
     SHORT qh;
     SHORT w1;
     SHORT w2;
     SHORT w3;
     SHORT w4;
     SHORT w5;
     SHORT w6;
     LONG ai;
#ifdef YT_BBS
     LONG loops;

     loops = 0;
#endif
     qh = 1;
     qe = 1;
     memset(s->path,0,sizeof(s->path));
     if (from == to) {
          s->path[0][0] = (SHORT)from;
          s->path[0][1] = 0;
          s->path[IDX(from)][1] = 0;
          return;
     }
     s->path[1][1] = (SHORT)from;
     s->path[IDX(from)][0] = -1;
     if (*useavd != 0) {
          for (ai = 1 ; ai <= 30 ; ai++) {
               s->path[sidx(s->avoid[IDX(ai)])][0] = scint(s->avoid[IDX(ai)]);
               if (s->avoid[IDX(ai)] == from || s->avoid[IDX(ai)] == to) {
                    qh = 2;
               }
          }
     }
     s->path[0][0] = -1;               /* warp 0 is no warp: not to be       */
                                       /*     searched as a sector           */
     while (s->path[IDX(to)][0] == 0 && qh <= qe) {
          cx = s->path[qh][1];
          get_sector(s,cx);
          w1 = scint(s->rec.sec.warp[0]);
          w2 = scint(s->rec.sec.warp[1]);
          w3 = scint(s->rec.sec.warp[2]);
          w4 = scint(s->rec.sec.warp[3]);
          w5 = scint(s->rec.sec.warp[4]);
          w6 = scint(s->rec.sec.warp[5]);
          if (s->path[w1][0] == 0) {
               s->path[w1][0] = cx;
               qe = (SHORT)(qe + 1);
               s->path[qe][1] = w1;
          }
          if (s->path[w2][0] == 0) {
               s->path[w2][0] = cx;
               qe = (SHORT)(qe + 1);
               s->path[qe][1] = w2;
          }
          if (s->path[w3][0] == 0) {
               s->path[w3][0] = cx;
               qe = (SHORT)(qe + 1);
               s->path[qe][1] = w3;
          }
          if (s->path[w4][0] == 0) {
               s->path[w4][0] = cx;
               qe = (SHORT)(qe + 1);
               s->path[qe][1] = w4;
          }
          if (s->path[w5][0] == 0) {
               s->path[w5][0] = cx;
               qe = (SHORT)(qe + 1);
               s->path[qe][1] = w5;
          }
          if (s->path[w6][0] == 0) {
               s->path[w6][0] = cx;
               qe = (SHORT)(qe + 1);
               s->path[qe][1] = w6;
          }
          qh = (SHORT)(qh + 1);
     }
     if (qh > qe) {
          yt_blank(s);
          yt_blank(s);
          s->blink = 1;
          yt_hline(s,Y0042);
          s->path[IDX(from)][1] = 0;
          *useavd = 1;
          return;
     }
     qh = (SHORT)to;
     while (s->path[qh][0] != -1) {
#ifdef YT_BBS
          if (++loops > YT_LOOPS) {
               yt_blank(s);
               yt_warn(s,Y0745);
               s->path[IDX(from)][1] = 0;
               *useavd = 1;
               return;
          }
#endif
          s->path[s->path[qh][0]][1] = qh;
          qh = s->path[qh][0];
     }
     s->path[IDX(to)][1] = 0;
     *useavd = 0;
}

VOID
yt_sensr(                              /* sector sensor display              */
YTSES *s,
const LONG *secs,
LONG *scan,
CHAR *ownnam)
{
     LONG clkdt;
     LONG firstshipflg;
     LONG lncnt;
     LONG oldfg;
     LONG plnt;
     LONG port;
     LONG prvfg;
     LONG scnix;
     LONG ship;
     LONG team;
     LONG warp[7];
     LONG widx;
     FLOAT r1;
     DOUBLE ftrs;
     CHAR sepr[LINSIZ];
     CHAR text[LINSIZ];

     oldfg = s->fg;
     memset(warp,0,sizeof(warp));
     for (widx = 1 ; widx <= 6 ; widx++) {
          warp[IDX(widx)] = secs[IDX(widx)];
     }
     scnix = 0;
     lncnt = 3;
     if (*scan != 0) {
          yt_blank(s);
          s->fg = 7;
          yt_hline(s,Y0043);
          yt_sound(s,4);
     }
     s->fg = 1;
nxtsec:
     scnix++;
     if (secs[IDX(scnix)] == 0 && *scan != 0) {
          goto pause;
     }
     if (*scan != 0) {
          s->cursec = secs[IDX(scnix)];
     }
     else {
          get_player(s,s->me);
          s->cursec = (LONG)s->rec.plr.sector;
     }
     s->secrec = s->cursec + s->plrend;
     get_record(s,s->secrec);
     warp[1] = (LONG)s->rec.sec.warp[0];
     warp[2] = (LONG)s->rec.sec.warp[1];
     warp[3] = (LONG)s->rec.sec.warp[2];
     warp[4] = (LONG)s->rec.sec.warp[3];
     warp[5] = (LONG)s->rec.sec.warp[4];
     warp[6] = (LONG)s->rec.sec.warp[5];
     yt_blank(s);
     yt_line(s,Y0039,strs((FLOAT)s->cursec));
     lncnt++;
     if (s->cursec == s->hole1 || s->cursec == s->hole2) {
          lncnt++;
          yt_alert(s,Y0044);
     }
     if (s->rec.sec.mines != 0.0f) {
          yt_alert(s,Y0045,strs(s->rec.sec.mines));
          lncnt++;
          yt_sound(s,4);
          yt_sound(s,4);
          yt_sound(s,4);
     }
     port = (LONG)s->rec.sec.port;
     if (port > 0) {
          lncnt++;
          get_port(s,port);
          if (s->rec.prt.cls == 1.0f) {
               ytu_copy(text,sizeof(text),yt_msg(s,Y0852));
          }
          else if (s->rec.prt.cls == 2.0f) {
               ytu_copy(text,sizeof(text),yt_msg(s,Y0853));
          }
          else {
               ytu_copy(text,sizeof(text),yt_msg(s,Y0778));
          }
          yt_line(s,Y0046,recname(s),text);
          s->rec.prt.sector = (FLOAT)s->cursec;
          put_port(s,port);
     }
     get_record(s,s->secrec);
     plnt = (LONG)s->rec.sec.planet;
     if (plnt > 0) {
          yt_ldpln(s,plnt);
          get_planet(s,plnt);
          prvfg = s->fg;
          s->fg = 3;
          lncnt++;
          yt_hline(s,Y0047,recname(s),strs(sint(s->rec.pln.forces)));
          s->fg = prvfg;
          get_record(s,s->secrec);
     }
     firstshipflg = 1;
     for (ship = 2 ; ship <= s->plrend ; ship++) {
          if (ship != s->me && s->shpsec[IDX(ship)] == s->cursec) {
               clkdt = 0;
               r1 = rnd(s);
               if (s->shpclk[IDX(ship)] < r1 && s->shpclk[IDX(ship)] != 0.0f) {
                    yt_hline(s,Y0048);
                    s->shpclk[IDX(ship)] = 0.0f;
                    lncnt++;
                    clkdt = 1;
                    yt_sound(s,4);
               }
               if (s->shpclk[IDX(ship)] == 0.0f || clkdt != 0) {
                    lncnt++;
                    if (firstshipflg != 0) {
                         yt_hline(s,Y0049);
                    }
                    firstshipflg = 0;
                    get_player(s,ship);
                    lncnt++;
                    ytu_copy(text,sizeof(text),yt_join("    %s",recname(s)));
                    if (s->rec.plr.team > 0.0f) {
                         ytu_cat(text,sizeof(text),
                              yt_text(s,Y0050,strs(s->rec.plr.team)));
                    }
                    ftrs = s->rec.plr.figs;
                    ytu_cat(text,sizeof(text),yt_text(s,Y0051,strd(ftrs),
                         strs(s->rec.plr.shields)));
                    s->hi = 1;
                    yt_lines(s,text);
               }
          }
     }
     get_record(s,s->secrec);
     if (s->rec.sec.figs == 0.0f) {
          goto wlist;
     }
     yt_puth(s,Y0052);
     lncnt += 2;
     ftrs = s->rec.sec.figs;
     yt_fmt(s,text,sizeof(text),Y0053,strd(ftrs));
     s->hi = 1;
     if (s->rec.sec.figown == -1.0f) {
          ytu_copy(ownnam,LINSIZ,yt_msg(s,Y0054));
          yt_line(s,Y0055,text,ownnam);
     }
     else if (s->rec.sec.figown == -2.0f) {
          ytu_copy(ownnam,LINSIZ,yt_msg(s,Y0056));
          yt_line(s,Y0055,text,ownnam);
     }
     else if (s->rec.sec.figown == s->me) {
          yt_line(s,Y0057,text);
     }
     else {
          get_player(s,s->rec.sec.figown);
          ytu_copy(ownnam,LINSIZ,recname(s));
          if (s->rec.plr.team != 0.0f) {
               team = (LONG)s->rec.plr.team;
               lncnt++;
               ytu_cat(ownnam,LINSIZ,yt_text(s,Y0058,
                    yt_rights(strs((FLOAT)team),
                         (ytu_len(strs((FLOAT)team)) - 1))));
               get_sector(s,team);
               if (s->rec.sec.tmnlen > 0.0f) {
                    ytu_cat(ownnam,LINSIZ,yt_join(" [%s]",
                         lefts(s->rec.sec.name,scint(s->rec.sec.tmnlen))));
               }
          }
          yt_line(s,Y0055,text,ownnam);
     }
wlist:
     yt_put(s,Y0059);
     sepr[0] = '\0';
     lncnt++;
     for (widx = 1 ; widx <= 6 ; widx++) {
          if (warp[IDX(widx)] != 0) {
               yt_put(s,Y0060,sepr,strs((FLOAT)warp[IDX(widx)]));
               ytu_copy(sepr,sizeof(sepr),",");
          }
     }
     yt_blank(s);
pause:
     if (lncnt > 15) {
          yt_blank(s);
          s->fg = 7;
          yt_hline(s,Y0061);
          yt_pause(s,15.0f);
          lncnt = 0;
          s->fg = 1;
     }
     if (scnix < 6 && *scan != 0) {
          goto nxtsec;
     }
     if (*scan != 0) {
          yt_blank(s);
          s->fg = 7;
          yt_hline(s,Y0062);
     }
     get_player(s,s->me);
     *scan = 0;
     s->fg = oldfg;
}

static VOID
scwrn_warn(                            /* heading of a warning               */
YTSES *s,
FLOAT sector,
LONG hazard)
{
     if (hazard != 0) {
          return;
     }
     yt_sound(s,8);
     yt_blank(s);
     s->blink = 1;
     yt_puth(s,Y0063);
     yt_hline(s,Y0064,strs(sector));
     yt_blank(s);
}

VOID
yt_scwrn(                              /* warn of sector hazards (mines,     */
                                       /*     fighters, disruption)          */
YTSES *s,
FLOAT sector,
LONG *hazard)
{
     LONG ow;
     LONG scnc;
     LONG tn;
     DOUBLE nfig;

     *hazard = 0;
     if (sector < 1.0f || sector > s->secend - s->plrend) {
          return;
     }
     scnc = s->fg;
     s->fg = 3;
     s->bg = 4;
     get_sector(s,sector);
     if (sector == s->hole1 || sector == s->hole2) {
          scwrn_warn(s,sector,*hazard);
          yt_hline(s,Y0065);
          *hazard = 1;
     }
     if (s->rec.sec.mines != 0.0f) {
          scwrn_warn(s,sector,*hazard);
          yt_hline(s,Y0066,strs(s->rec.sec.mines));
          *hazard = 1;
     }
     if (s->rec.sec.figs > 0.0f) {
          nfig = s->rec.sec.figs;
          yt_fmt(s,s->scwrn_fmsg,sizeof(s->scwrn_fmsg),Y0067,strd(nfig));
          ow = (LONG)s->rec.sec.figown;
          if (ow == -1) {
               ytu_cat(s->scwrn_fmsg,sizeof(s->scwrn_fmsg),yt_msg(s,Y0054));
          }
          else if (ow == -2) {
               ytu_cat(s->scwrn_fmsg,sizeof(s->scwrn_fmsg),yt_msg(s,Y0056));
          }
          else {
               get_player(s,ow);
               ytu_cat(s->scwrn_fmsg,sizeof(s->scwrn_fmsg),recname(s));
               if (s->rec.plr.team != 0.0f) {
                    tn = (LONG)s->rec.plr.team;
                    if (tn != 0) {
                         yt_mates(s,(FLOAT)ow);
                    }
                    ytu_cat(s->scwrn_fmsg,sizeof(s->scwrn_fmsg),
                         yt_text(s,Y0068,yt_rights(strs((FLOAT)tn),
                         (ytu_len(strs((FLOAT)tn)) - 1))));
                    get_sector(s,tn);
                    if (s->rec.sec.tmnlen > 0.0f) {
                         ytu_cat(s->scwrn_fmsg,sizeof(s->scwrn_fmsg),
                              yt_join(" [%s]",lefts(s->rec.sec.name,
                              scint(s->rec.sec.tmnlen))));
                    }
               }
          }
          if (ow < 0 || (ow > 1 && ow <= s->plrend && ow != s->me
            && !s->tmate)) {
               scwrn_warn(s,sector,*hazard);
               *hazard = 1;
               yt_hlines(s,s->scwrn_fmsg);
          }
     }
     get_player(s,s->me);
     if (*hazard != 0) {
          yt_blank(s);
          s->blink = 1;
          yt_hline(s,Y0069);
     }
     s->fg = scnc;
     s->bg = 0;
}

SHORT
st_trd_start(                          /* YT-SUB2.BAS 444                    */
YTSES *s)
{
     s->trdsc_rc = 0;
     yt_blank(s);
     s->trdsc_sc = 2;
     return go(s,S_TRD_LOOP);
}

SHORT
st_trd_loop(                           /* YT-SUB2.BAS 446                    */
YTSES *s)
{
     LONG ci;
     FLOAT mn;
     FLOAT pf[4];
     FLOAT pq[4];
     FLOAT pr[4];

     if (s->trdsc_sc > s->secend - s->plrend) {
          return go(s,S_TRD_END);
     }
     get_sector(s,s->trdsc_sc);
     s->target = (LONG)s->rec.sec.port;
     memset(s->trdsc_ad,0,sizeof(s->trdsc_ad));
     s->trdsc_ad[0] = scint(s->rec.sec.warp[0]);
     s->trdsc_ad[1] = scint(s->rec.sec.warp[1]);
     s->trdsc_ad[2] = scint(s->rec.sec.warp[2]);
     s->trdsc_ad[3] = scint(s->rec.sec.warp[3]);
     s->trdsc_ad[4] = scint(s->rec.sec.warp[4]);
     s->trdsc_ad[5] = scint(s->rec.sec.warp[5]);
     if (s->target > 0) {
          get_port(s,s->target);
          s->trdsc_hp = (LONG)s->rec.prt.cls;
          memset(pq,0,sizeof(pq));
          memset(pr,0,sizeof(pr));
          memset(pf,0,sizeof(pf));
          memset(s->trdsc_pp,0,sizeof(s->trdsc_pp));
          pq[1] = s->rec.prt.stock[0];
          pq[2] = s->rec.prt.stock[1];
          pq[3] = s->rec.prt.stock[2];
          pr[1] = s->rec.prt.prod[0];
          pr[2] = s->rec.prt.prod[1];
          pr[3] = s->rec.prt.prod[2];
          pq[1] = s->rec.prt.stock[0];
          pq[2] = s->rec.prt.stock[1];
          pq[3] = s->rec.prt.stock[2];
          pr[1] = s->rec.prt.prod[0];
          pr[2] = s->rec.prt.prod[1];
          pr[3] = s->rec.prt.prod[2];
          pf[1] = s->rec.prt.elas[0];
          pf[2] = s->rec.prt.elas[1];
          pf[3] = s->rec.prt.elas[2];
          yt_daynm(s,&s->day,s->year);
          mn = sdiv(yt_timer(s),60.0f);
          s->day = sadd(ssub(s->day,s->rec.prt.day),
               sdiv(ssub(mn,s->rec.prt.time),1440.0f));
          if (s->day > 10.0f || s->day < 0.0f) {
               s->day = 10.0f;
          }
          for (ci = 1 ; ci <= 3 ; ci++) {
               pq[IDX(ci)] = sadd(pq[IDX(ci)],smul(pr[IDX(ci)],s->day));
               if (sdiv(pq[IDX(ci)],10.0f) > pr[IDX(ci)]) {
                    pr[IDX(ci)] = sdiv(pq[IDX(ci)],10.0f);
               }
               s->trdsc_pp[IDX(ci)] = sint(sadd(smul(s->baspri[IDX(ci)],
                    ssub(1.0f,sdiv(smul(pf[IDX(ci)],pq[IDX(ci)]),
                    smul(pr[IDX(ci)],1000.0f)))),0.5f));
               if (s->trdsc_pp[IDX(ci)] < 1.0f) {
                    s->trdsc_pp[IDX(ci)] = 1.0f;
               }
          }
          if (s->trdsc_hp == 1) {
               ytu_copy(s->trdsc_fl,sizeof(s->trdsc_fl),yt_msg(s,Y0070));
          }
          else if (s->trdsc_hp == 2) {
               ytu_copy(s->trdsc_fl,sizeof(s->trdsc_fl),yt_msg(s,Y0071));
          }
          else {
               ytu_copy(s->trdsc_fl,sizeof(s->trdsc_fl),yt_msg(s,Y0072));
          }
          s->trdsc_wi = 0;
          return go(s,S_TRD_NEAR);
     }
     return go(s,S_TRD_NEXT);
}

SHORT
st_trd_end(                            /* YT-SUB2.BAS 446                    */
YTSES *s)
{
     s->fg = 7;
     yt_hline(s,Y0073);
     return go(s,s->ret_trdsc);
}

SHORT
st_trd_near(                           /* YT-SUB2.BAS 487                    */
YTSES *s)
{
     LONG adjp;
     LONG adjt;
     LONG ci;
     FLOAT mn;
     FLOAT pf[4];
     FLOAT pq[4];
     FLOAT pr[4];
     FLOAT prca[4];
     FLOAT proft;
     CHAR adlb[LINSIZ];
     CHAR rtxt[LINSIZ];

     if (s->trdsc_wi > 5) {
          return go(s,S_TRD_NEXT);
     }
     if (s->trdsc_ad[IDX(s->trdsc_wi)] > 1) {
          get_sector(s,s->trdsc_ad[IDX(s->trdsc_wi)]);
          adjp = (LONG)s->rec.sec.port;
          if (adjp != 0 && s->trdsc_ad[IDX(s->trdsc_wi)] > s->trdsc_sc) {
               get_port(s,adjp);
               adjt = (LONG)s->rec.prt.cls;
               if (s->trdsc_hp != adjt) {
                    memset(pq,0,sizeof(pq));
                    memset(pr,0,sizeof(pr));
                    memset(pf,0,sizeof(pf));
                    memset(prca,0,sizeof(prca));
                    pq[1] = s->rec.prt.stock[0];
                    pq[2] = s->rec.prt.stock[1];
                    pq[3] = s->rec.prt.stock[2];
                    pr[1] = s->rec.prt.prod[0];
                    pr[2] = s->rec.prt.prod[1];
                    pr[3] = s->rec.prt.prod[2];
                    pf[1] = s->rec.prt.elas[0];
                    pf[2] = s->rec.prt.elas[1];
                    pf[3] = s->rec.prt.elas[2];
                    yt_daynm(s,&s->day,s->year);
                    mn = sdiv(yt_timer(s),60.0f);
                    s->day = sadd(ssub(s->day,s->rec.prt.day),
                         sdiv(ssub(mn,s->rec.prt.time),1440.0f));
                    if (s->day > 10.0f || s->day < 0.0f) {
                         s->day = 10.0f;
                    }
                    for (ci = 1 ; ci <= 3 ; ci++) {
                         pq[IDX(ci)] =
                              sadd(pq[IDX(ci)],smul(pr[IDX(ci)],s->day));
                         if (sdiv(pq[IDX(ci)],10.0f) > pr[IDX(ci)]) {
                              pr[IDX(ci)] = sdiv(pq[IDX(ci)],10.0f);
                         }
                         prca[IDX(ci)] = sint(sadd(smul(s->baspri[IDX(ci)],
                              ssub(1.0f,sdiv(smul(pf[IDX(ci)],pq[IDX(ci)]),
                              smul(pr[IDX(ci)],1000.0f)))),0.5f));
                         if (prca[IDX(ci)] < 1.0f) {
                              prca[IDX(ci)] = 1.0f;
                         }
                    }
                    s->trdsc_rc++;
                    proft = sadd(sabs(ssub(s->trdsc_pp[IDX(4 - s->trdsc_hp)],
                         prca[IDX(4 - s->trdsc_hp)])),
                         sabs(ssub(s->trdsc_pp[IDX(4 - adjt)],
                              prca[IDX(4 - adjt)])));
                    if (adjt == 1) {
                         ytu_copy(adlb,sizeof(adlb),yt_msg(s,Y0852));
                    }
                    else if (adjt == 2) {
                         ytu_copy(adlb,sizeof(adlb),yt_msg(s,Y0853));
                    }
                    else {
                         ytu_copy(adlb,sizeof(adlb),yt_msg(s,Y0778));
                    }
                    if ((s->trdsc_hp == 1 && adjt == 2)
                      || (adjt == 1 && s->trdsc_hp == 2)) {
                         s->fg = 3;
                    }
                    if ((s->trdsc_hp == 1 && adjt == 3)
                      || (adjt == 1 && s->trdsc_hp == 3)) {
                         s->fg = 2;
                    }
                    if ((s->trdsc_hp == 2 && adjt == 3)
                      || (adjt == 2 && s->trdsc_hp == 3)) {
                         s->fg = 1;
                    }
                    ytu_copy(rtxt,sizeof(rtxt),yt_join("%s,%s %s%s @ ",
                         yt_rights(yt_join("  %s",strs((FLOAT)s->trdsc_sc)),4),
                         yt_rights(yt_join("  %s",strs(
                         s->trdsc_ad[IDX(s->trdsc_wi)])),4),s->trdsc_fl,adlb));
                    ytu_cat(rtxt,sizeof(rtxt),yt_text(s,Y0074,
                         lefts(yt_join("%s   ",strs(proft)),4)));
                    yt_puths(s,rtxt);
                    s->fg = 6;
                    if (s->trdsc_rc % 2 == 0) {
                         yt_blank(s);
                    }
                    else {
                         yt_puth(s,Y0075);
                    }
                    if (s->trdsc_rc % 44 == 0) {
                         s->trdsc_key[0] = '\0';
                         return go(s,S_TRD_MORE);
                    }
                    return go(s,S_TRD_NXTNR);
               }
               return go(s,S_TRD_NXTNR);
          }
          return go(s,S_TRD_NXTNR);
     }
     return go(s,S_TRD_NXTNR);
}

SHORT
st_trd_more(                           /* YT-SUB2.BAS 529                    */
YTSES *s)
{
     if (!(strcmp(s->trdsc_key,"Y") != 0 && strcmp(s->trdsc_key,"N") != 0)) {
          return go(s,S_TRD_MOREK);
     }
     s->trdsc_key[0] = '\0';
     yt_put(s,Y0076);
     return yt_ask(s,S_TRD_KEY);
}

SHORT
st_trd_morek(                          /* YT-SUB2.BAS 529                    */
YTSES *s)
{
     if (strcmp(s->trdsc_key,"N") == 0) {
          return go(s,s->ret_trdsc);
     }
     return go(s,S_TRD_NXTNR);
}

SHORT
st_trd_key(                            /* key pressed: YT-SUB2.BAS 532       */
YTSES *s)
{
     ytu_copy(s->trdsc_key,sizeof(s->trdsc_key),s->key);
     if (strcmp(s->trdsc_key,"\015") == 0) {
          ytu_copy(s->trdsc_key,sizeof(s->trdsc_key),"Y");
     }
     ytu_upper(s->trdsc_key);
     yt_lines(s,s->trdsc_key);
     return go(s,S_TRD_MORE);
}

SHORT
st_trd_nxtnr(                          /* YT-SUB2.BAS 487                    */
YTSES *s)
{
     s->trdsc_wi++;
     return go(s,S_TRD_NEAR);
}

SHORT
st_trd_next(                           /* YT-SUB2.BAS 446                    */
YTSES *s)
{
     s->trdsc_sc++;
     return go(s,S_TRD_LOOP);
}

/* ---- The ship's computer ------------------------------------------------ */

SHORT
st_com_start(                          /* YT.BAS 2458                        */
YTSES *s)
{
     s->fg = 1;
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0645));
     yt_paras(s,s->io);
     yt_sound(s,4);
     return go(s,S_COM_ASK);
}

SHORT
st_com_help(                           /* YT.BAS 2463                        */
YTSES *s)
{
     s->lncnt = 0;
     yt_para(s,Y0646);
     yt_blank(s);
     yt_pad(s,40,Y0647);
     yt_say(s,Y0648);
     yt_pad(s,40,Y0649);
     yt_say(s,Y0650);
     yt_pad(s,40,Y0651);
     yt_say(s,Y0652);
     yt_pad(s,40,Y0653);
     yt_say(s,Y0654);
     yt_pad(s,40,Y0655);
     yt_say(s,Y0656);
     yt_pad(s,40,Y0657);
     yt_say(s,Y0658);
     yt_pad(s,40,Y0659);
     yt_say(s,Y0660);
     yt_pad(s,40,Y0661);
     yt_say(s,Y0662);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0663));
     yt_says(s,s->io);
     return go(s,S_COM_ASK);
}

SHORT
st_com_ask(                            /* YT.BAS 2493                        */
YTSES *s)
{
     yt_getme(s);
     s->flag = 0;
     yt_blank(s);
     s->fg = 1;
     yt_prompt(s,Y0664,s->tleft);
     return yt_ask(s,S_COM_CMD);
}

SHORT
st_com_cmd(                            /* line typed: YT.BAS 2499            */
YTSES *s)
{
     if (s->io[0] == '\0') {
          ytu_copy(s->io,sizeof(s->io),"?");
     }
     ytu_copy(s->io,sizeof(s->io),lefts(s->io,2));
     if (strcmp(s->io,"I") == 0) {
          yt_infos(s);
          return go(s,S_COM_ASK);
     }
     if (strcmp(s->io,"17") == 0) {
          yt_prfit(s);
          return go(s,S_COM_ASK);
     }
     if (strcmp(s->io,"$") == 0) {
          yt_prtcr(s,1);
          return go(s,S_COM_ASK);
     }
     if (strcmp(s->io,"S") == 0) {
          s->flag = 1;
          yt_sensr(s,s->warp,&s->flag,s->fownam);
          return go(s,S_COM_ASK);
     }
     if (strcmp(s->io,"Q") == 0) {
          s->ret_quit = S_COM_ASK;
          return go(s,S_QUI_ASK);
     }
     if (strcmp(s->io,"10") == 0) {
          return go(s,S_PTH_ASK);
     }
     if (strcmp(s->io,"11") == 0) {
          return go(s,S_COM_FINDP);
     }
     if (strcmp(s->io,"12") == 0) {
          yt_prtcr(s,0);
          return go(s,S_COM_ASK);
     }
     if (strcmp(s->io,"13") == 0) {
          yt_mypln(s);
          return go(s,S_COM_ASK);
     }
     if (strcmp(s->io,"15") == 0) {
          yt_shospy(s);
          return go(s,S_COM_ASK);
     }
     if (strcmp(s->io,"16") == 0) {
          s->ret_trdsc = S_COM_ASK;
          return go(s,S_TRD_START);
     }
     if (strcmp(s->io,"14") == 0) {
          yt_getme(s);
          yt_para(s,Y0665);
          yt_say(s,Y0666);
          yt_prompt(s,Y0667);
          return yt_ask(s,S_COM_PORTS);
     }
     if (strcmp(s->io,"7") == 0) {
          s->oname[0] = '\0';
          return go(s,S_AVO_LOOP);
     }
     return go(s,S_AVO_END);
}

SHORT
st_com_ports(                          /* line typed: YT.BAS 2543            */
YTSES *s)
{
     s->num = ytu_instr(1,"123ATYEU",s->io);
     if (s->io[0] == '\0') {
          s->num = 4.0f;
     }
     if (s->num < 1.0f) {
          return go(s,S_COM_ASK);
     }
     if (s->num == 5.0f && s->team == 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0668));
          yt_warns(s,s->io);
          return go(s,S_COM_ASK);
     }
     if (s->num == 6.0f && s->ports == 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0669));
          yt_warns(s,s->io);
          return go(s,S_COM_ASK);
     }
     if (s->num < 4.0f) {
          yt_blank(s);
          yt_prompt(s,Y0670,s->itname[sidx(ssub(4.0f,s->num))]);
          return yt_ask(s,S_COM_BUYS);
     }
     return go(s,S_COM_MAP);
}

SHORT
st_avo_loop(                           /* YT.BAS 2569                        */
YTSES *s)
{
     if (!(s->oname[0] == '\0')) {
          return go(s,S_AVO_END);
     }
     yt_para(s,Y0671);
     yt_para(s,Y0672);
     yt_blank(s);
     for (s->j = 1 ; s->j <= 10 ; s->j++) {
          ytu_copy(s->phrase,sizeof(s->phrase),
               yt_join("%s ]  -=> %s",strs((FLOAT)s->j),
                    strs(s->avoid[IDX(s->j)])));
          if (s->j < 10) {
               ytu_copy(s->phrase,sizeof(s->phrase),yt_join("[ %s",s->phrase));
          }
          else {
               ytu_copy(s->phrase,sizeof(s->phrase),yt_join("[%s",s->phrase));
          }
          ytu_copy(s->io,sizeof(s->io),
               yt_join("[%s ]  -=> %s",strs((FLOAT)(s->j + 20)),
               strs(s->avoid[IDX(s->j + 20)])));
          yt_pads(s,20,s->phrase);
          yt_pad(s,20,Y0673,strs((FLOAT)(s->j + 10)),
               strs(s->avoid[IDX(s->j + 10)]));
          yt_says(s,s->io);
     }
     yt_blank(s);
     yt_prompt(s,Y0674);
     return yt_ask(s,S_AVO_SLOT);
}

SHORT
st_avo_slot(                           /* number typed: YT.BAS 2586          */
YTSES *s)
{
     s->num = dtos(ytu_val(s->io));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f || s->num > 30.0f) {
          return go(s,S_COM_ASK);
     }
     yt_blank(s);
     yt_prompt(s,Y0675,strs((FLOAT)(s->secend - s->plrend)));
     return yt_ask(s,S_AVO_SECT);
}

SHORT
st_avo_end(                            /* YT.BAS 2567                        */
YTSES *s)
{
     switch ((SHORT)ytu_instr(1,"+!LMP?123459",s->io)) {
     case 1:
          return go(s,S_WPN_PLASM);
     case 2:
          return go(s,S_WPN_MISSL);
     case 3:
          return go(s,S_LND_START);
     case 4:
          return go(s,S_MOV_SHOW);
     case 5:
          return go(s,S_DOC_START);
     case 6:
          return go(s,S_COM_HELP);
     case 7:
          return go(s,S_COM_END);
     case 8:
          return go(s,S_REP_ASK);
     case 9:
          return go(s,S_PTH_ASKTO);
     case 10:
          return go(s,S_SCO_ASK);
     case 11:
          return go(s,S_MSG_ASK);
     case 12:
          return go(s,S_PRE_ASK);
     }
     if (strcmp(s->io,"6") == 0) {
          s->flag = 1;
          s->radio_player = s->me;
          s->radio_log = s->flag;
          s->ret_radio = S_COM_ASK;
          return go(s,S_RAD_READ);
     }
     if (strcmp(s->io,"8") == 0) {
          s->oname[0] = '\0';
          yt_blank(s);
          return go(s,S_NEW_LOOP);
     }
     if (strcmp(s->io,"C") == 0) {
          yt_para(s,Y0676);
          return go(s,S_COM_START);
     }
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0677));
     yt_warns(s,s->io);
     return go(s,S_COM_ASK);
}

SHORT
st_com_buys(                           /* line typed: YT.BAS 2561            */
YTSES *s)
{
     if (strcmp(s->io,"B") != 0 && strcmp(s->io,"S") != 0) {
          return go(s,S_COM_ASK);
     }
     return go(s,S_COM_MAP);
}

SHORT
st_com_map(                            /* YT.BAS 2557                        */
YTSES *s)
{
     s->stmap_what = (LONG)s->num;
     ytu_copy(s->stmap_sells,sizeof(s->stmap_sells),s->io);
     s->ret_stmap = S_COM_ASK;
     return go(s,S_MAP_START);
}

SHORT
st_avo_sect(                           /* number typed: YT.BAS 2592          */
YTSES *s)
{
     s->tempb = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->tempb < 0.0f || s->tempb > s->secend - s->plrend) {
          return go(s,S_COM_ASK);
     }
     s->tempc = s->avoid[sidx(s->num)];
     s->avoid[sidx(s->num)] = s->tempb;
     yt_fmt(s,s->io,sizeof(s->io),Y0678,strs(s->tempc));
     s->fg = 2;
     if (s->tempb != 0.0f) {
          yt_fmt(s,s->io,sizeof(s->io),Y0679,strs(s->tempb));
          yt_paras(s,s->io);
     }
     if (s->tempc != 0.0f && s->tempc != s->tempb) {
          yt_fmt(s,s->io,sizeof(s->io),Y0680,strs(s->tempc));
          yt_paras(s,s->io);
     }
     s->fg = 1;
     return go(s,S_COM_ASK);
}

SHORT
st_new_loop(                           /* YT.BAS 2620                        */
YTSES *s)
{
     if (!(strcmp(s->oname,"T") != 0 && strcmp(s->oname,"Y") != 0)) {
          return go(s,S_NEW_SHOW);
     }
     yt_prompt(s,Y0681);
     return yt_ask(s,S_NEW_DAY);
}

SHORT
st_new_show(                           /* YT.BAS 2620                        */
YTSES *s)
{
     if (strcmp(s->io,"T") == 0) {
          ytu_copy(s->shfile,sizeof(s->shfile),"ytnews.dat");
     }
     else {
          ytu_copy(s->shfile,sizeof(s->shfile),"YTYNEWS.DAT");
     }
     s->ret_showf = S_COM_ASK;
     return go(s,S_FIL_START);
}

SHORT
st_new_day(                            /* line typed: YT.BAS 2623            */
YTSES *s)
{
     ytu_copy(s->oname,sizeof(s->oname),s->io);
     return go(s,S_NEW_LOOP);
}

SHORT
st_rep_ask(                            /* YT.BAS 2638                        */
YTSES *s)
{
     yt_blank(s);
     yt_prompt(s,Y0682);
     return yt_ask(s,S_REP_SECT);
}

SHORT
st_rep_sect(                           /* line typed: YT.BAS 2641            */
YTSES *s)
{
     LONG rptnum;

     if (s->io[0] == '\0') {
          return go(s,S_COM_ASK);
     }
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num > s->secend - s->plrend || s->num < 1.0f) {
          yt_warn(s,Y0683,strs((FLOAT)(s->secend - s->plrend)));
          return go(s,S_REP_ASK);
     }
     s->secrec = (LONG)sadd(s->num,(FLOAT)s->plrend);
     get_sector(s,s->num);
     rptnum = (LONG)s->rec.sec.port;
     s->dfigs = s->rec.sec.figs;
     s->target = (LONG)s->rec.sec.figown;
     s->tempa = 0.0f;
     yt_mates(s,(FLOAT)s->target);
     if (rptnum == 0 || (s->dfigs > 0.0 && s->team > 0 && !s->tmate)
       || (s->dfigs > 0.0 && s->team == 0 && s->target != s->me)) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0757));
          yt_paras(s,s->io);
          return go(s,S_COM_ASK);
     }
     if (rptnum != 1) {
          yt_restock(s);
          yt_portrep(s);
          return go(s,S_COM_ASK);
     }
     yt_earthrep(s);
     s->emenu = 0;
     return go(s,S_COM_ASK);
}

SHORT
st_pth_ask(                            /* YT.BAS 2670                        */
YTSES *s)
{
     s->tempa = 9999.0f;
     yt_blank(s);
     yt_prompt(s,Y0684);
     return yt_ask(s,S_PTH_FROM);
}

SHORT
st_pth_from(                           /* number typed: YT.BAS 2674          */
YTSES *s)
{
     if (s->io[0] == '\0') {
          return go(s,S_COM_ASK);
     }
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     return go(s,S_PTH_ASKTO);
}

SHORT
st_pth_askto(                          /* YT.BAS 2677                        */
YTSES *s)
{
     if (s->tempa != 9999.0f) {
          s->num = (FLOAT)s->cursec;
     }
     yt_blank(s);
     yt_prompt(s,Y0685);
     return yt_ask(s,S_PTH_TO);
}

SHORT
st_pth_to(                             /* number typed: YT.BAS 2681          */
YTSES *s)
{
     if (s->io[0] == '\0') {
          return go(s,S_COM_ASK);
     }
     s->tempb = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->tempb < 1.0f || s->tempb > s->secend - s->plrend || s->num < 1.0f
       || s->num > s->secend - s->plrend) {
          yt_fmt(s,s->io,sizeof(s->io),Y0518,
               strs((FLOAT)(s->secend - s->plrend)));
          yt_warns(s,s->io);
          return go(s,S_COM_ASK);
     }
     if (s->num == s->tempb) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0517));
          yt_warns(s,s->io);
          return go(s,S_COM_ASK);
     }
     yt_blank(s);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0758));
     yt_prompts(s,s->io);
     s->flag = 1;
     yt_pathf(s,(LONG)s->num,(LONG)s->tempb,&s->flag);
     if (s->flag != 0) {
          return go(s,S_COM_ASK);
     }
     yt_say(s,Y0519,strs(s->num),strs(s->tempb));
     yt_blank(s);
     s->pathsc = (LONG)s->num;
     ytu_copy(s->apcmd,sizeof(s->apcmd),"1");
     s->pathl = 0;
     yt_prompts(s,strs(s->num));
     return go(s,S_PTH_COST);
}

SHORT
st_pth_cost(                           /* YT.BAS 2708                        */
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
          ytu_cat(s->apcmd,sizeof(s->apcmd),
               yt_join("\015M\015%s",strs((FLOAT)s->pathsc)));
          s->pathl++;
          return go(s,S_PTH_COST);
     }
     yt_blank(s);
     yt_fmt(s,s->io,sizeof(s->io),Y0686,strs((FLOAT)s->pathl));
     yt_paras(s,s->io);
     if (s->tempa == 9999.0f) {
          s->tempa = 0.0f;
          return go(s,S_COM_ASK);
     }
     yt_getme(s);
     if (s->pathl > s->turns) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0687));
          yt_warns(s,s->io);
          return go(s,S_PTH_DONE);
     }
     yt_say(s,Y0522,strs(s->turns));
     return go(s,S_PTH_ASKAP);
}

SHORT
st_pth_askap(                          /* YT.BAS 2731                        */
YTSES *s)
{
     return yt_askyn(s,S_PTH_YN,Y0688);
}

SHORT
st_pth_yn(                             /* answer: YT.BAS 2732                */
YTSES *s)
{
     if (strcmp(s->io,"N") == 0 || s->io[0] == '\0') {
          return go(s,S_PTH_DONE);
     }
     if (strcmp(s->io,"Y") != 0) {
          s->kbuff[0] = '\0';
          return go(s,S_PTH_ASKAP);
     }
     yt_para(s,Y0689);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0004));
     yt_paras(s,s->io);
     if (s->kbuff[0] == '\0') {
          ytu_copy(s->kbuff,sizeof(s->kbuff),"\015");
     }
     else {
          ytu_copy(s->kbuff,sizeof(s->kbuff),yt_join("\015%s",s->kbuff));
     }
     ytu_copy(s->kbuff,sizeof(s->kbuff),yt_join("%s%s",s->apcmd,s->kbuff));
     return go(s,S_PTH_DONE);
}

SHORT
st_pth_done(                           /* YT.BAS 2741                        */
YTSES *s)
{
     get_sector(s,s->cursec);
     s->warp[1] = (LONG)s->rec.sec.warp[0];
     s->warp[2] = (LONG)s->rec.sec.warp[1];
     s->warp[3] = (LONG)s->rec.sec.warp[2];
     s->warp[4] = (LONG)s->rec.sec.warp[3];
     s->warp[5] = (LONG)s->rec.sec.warp[4];
     s->warp[6] = (LONG)s->rec.sec.warp[5];
     return go(s,S_COM_ASK);
}

SHORT
st_sco_ask(                            /* YT.BAS 2749                        */
YTSES *s)
{
     s->stopq = FALSE;
     yt_blank(s);
     yt_prompt(s,Y0690);
     return yt_ask(s,S_SCO_WHICH);
}

SHORT
st_sco_which(                          /* line typed: YT.BAS 2753            */
YTSES *s)
{
     s->lncnt = 0;
     yt_blank(s);
     if (strcmp(s->io,"O") != 0) {
          yt_prompt(s,Y0691);
          yt_score(s,s->scrfil);
          yt_blank(s);
     }
     ytu_copy(s->shfile,sizeof(s->shfile),s->scrfil);
     s->ret_showf = S_COM_ASK;
     return go(s,S_FIL_START);
}

SHORT
st_fnd_start(                          /* YT.BAS 2967                        */
YTSES *s)
{
     ytu_copy(s->phrase,sizeof(s->phrase),s->io);
     s->target = 0;
     if (s->io[0] == '\0') {
          return go(s,s->ret_find);
     }
     s->i = 2;
     return go(s,S_FND_LOOP);
}

SHORT
st_fnd_loop(                           /* YT.BAS 2971                        */
YTSES *s)
{
     if (s->i > s->plrend) {
          return go(s,S_FND_NONE);
     }
     get_player(s,s->i);
     s->tempa = s->rec.plr.namlen;
     if (ytu_instr(1,s->rec.plr.name,s->phrase) == 0 || s->tempa == 0.0f) {
          return go(s,S_FND_NEXT);
     }
     return yt_askyn(s,S_FND_YN,Y0692,lefts(s->rec.plr.name,scint(s->tempa)));
}

SHORT
st_fnd_none(                           /* YT.BAS 2971                        */
YTSES *s)
{
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0759));
     yt_says(s,s->io);
     return go(s,s->ret_find);
}

SHORT
st_fnd_yn(                             /* answer: YT.BAS 2976                */
YTSES *s)
{
     if (s->io[0] == '\0' || strcmp(s->io,"Y") == 0) {
          s->target = s->i;
          return go(s,s->ret_find);
     }
     return go(s,S_FND_NEXT);
}

SHORT
st_fnd_next(                           /* YT.BAS 2971                        */
YTSES *s)
{
     s->i++;
     return go(s,S_FND_LOOP);
}

SHORT
st_pre_ask(                            /* YT.BAS 2985                        */
YTSES *s)
{
     yt_chkturn(s);
     if (s->flag != 0) {
          return go(s,S_COM_ASK);
     }
     yt_prompt(s,Y0693);
     return yt_ask(s,S_PRE_SECT);
}

SHORT
st_pre_sect(                           /* number typed: YT.BAS 2989          */
YTSES *s)
{
     LONG plrec;
     CHAR plnam2[LINSIZ];

     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f) {
          return go(s,S_COM_ASK);
     }
     if (s->num > s->secend - s->plrend) {
          yt_fmt(s,s->io,sizeof(s->io),Y0694,
               strs((FLOAT)(s->secend - s->plrend)));
          yt_warns(s,s->io);
          return go(s,S_PRE_ASK);
     }
     s->secrec = (LONG)sadd(s->num,(FLOAT)s->plrend);
     get_record(s,s->secrec);
     plrec = (LONG)s->rec.sec.planet;
     if (plrec > 0 && plrec <= s->plnend - s->prtend) {
          s->dfigs = s->rec.sec.figs;
          s->target = (LONG)s->rec.sec.figown;
          yt_mates(s,(FLOAT)s->target);
          plrec += s->prtend;
          s->plnrec = plrec;
          get_record(s,plrec);
          s->tempa = s->rec.pln.owner;
          s->itcost = s->rec.pln.forces;
          ytu_copy(plnam2,sizeof(plnam2),recname(s));
          if (s->tempa != s->me && s->tempa != 0.0f && s->itcost != 0.0f
            && (s->dfigs == 0.0 || (s->dfigs > 0.0 && s->tmate))) {
               yt_mates(s,s->tempa);
               if (!s->tmate) {
                    yt_fmt(s,s->io,sizeof(s->io),Y0695,plnam2,
                         strs(s->itcost));
                    yt_paras(s,s->io);
                    return go(s,S_COM_ASK);
               }
          }
     }
     if (plrec == 0 || (s->dfigs > 0.0 && s->team > 0 && !s->tmate)
       || (s->dfigs > 0.0 && s->team == 0 && s->target != s->me)) {
          s->ret_usetn = S_PRE_AGAIN;
          return go(s,S_USE_TURN);
     }
     yt_shoplanet(s);
     return go(s,S_COM_ASK);
}

SHORT
st_pre_again(                          /* YT.BAS 3020                        */
YTSES *s)
{
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0757));
     yt_paras(s,s->io);
     return go(s,S_COM_ASK);
}

SHORT
st_com_findp(                          /* YT.BAS 3027                        */
YTSES *s)
{
     yt_blank(s);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0696));
     yt_prompts(s,s->io);
     s->flag = 1;
     s->j = 1;
     return go(s,S_FGS_LOOP);
}

static SHORT
fgsend(                                /* end of the list of fighters        */
YTSES *s)
{
     if (s->flag != 0) {
          yt_line(s,Y0700);
     }
     else {
          yt_blank(s);
     }
     return go(s,S_COM_ASK);
}

SHORT
st_fgs_loop(                           /* YT.BAS 3031                        */
YTSES *s)
{
     for ( ; s->j <= s->secend - s->plrend ; s->j++) {
          get_sector(s,s->j);
          if (s->rec.sec.figs > 0.0f && s->rec.sec.figown == s->me) {
               if (s->flag != 0) {
                    yt_blank(s);
                    yt_blank(s);
                    yt_pad(s,10,Y0697);
                    yt_say(s,Y0698);
                    yt_say(s,Y0699);
               }
               s->flag = 0;
               yt_pads(s,9,strs((FLOAT)s->j));
               ytu_copy(s->io,sizeof(s->io),strs(s->rec.sec.figs));
               yt_says(s,s->io);
               if (yt_more(s)) {
                    return yt_yield(s,S_FGS_NEXT);
               }
               return go(s,S_FGS_NEXT);
          }
     }
     return fgsend(s);
}

SHORT
st_fgs_next(                           /* YT.BAS 3041                        */
YTSES *s)
{
     if (s->stopq) {
          return fgsend(s);
     }
     s->j++;
     return go(s,S_FGS_LOOP);
}

SHORT
st_com_end(                            /* YT.BAS 3053                        */
YTSES *s)
{
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0701));
     yt_paras(s,s->io);
     return go(s,S_SEC_ENTER);
}
