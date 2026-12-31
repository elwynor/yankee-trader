/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTMAINT.C - Daily maintenance.                                         *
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
#include "YTPLAT.H"
#include "YTDATA.H"
#include "YTGAME.H"
#include "YTGAME.H"

#define VERTXT   "(Revision 03/14/94)"
#define GROUPS   20                    /* groups of Xannor fighters          */
#define HUNTER   20                    /* the one after the top player       */
#define REVSEC   21                    /* sector record with who beat them   */
#define SAFESEC  7                     /* no base in sectors up to this      */

typedef struct {                       /* one run of the maintenance         */
     LONG nsec;                        /* sectors                            */
     LONG nprt;                        /* ports                              */
     LONG npln;                        /* planets                            */
     FLOAT pick;                       /* last random pick                   */
     DOUBLE riot;                      /* credits lost in a civil war        */
     SHORT best;                       /* what the last port has most of     */
     FLOAT gsec[GROUPS + 1];           /* where each group is                */
     FLOAT gfig[GROUPS + 1];           /* its fighters                       */
     LONG target;                      /* sector somebody was seen in        */
     SHORT (*warp)[6];                 /* map, read when first wanted        */
} MAINT;

/*--- report and chance -----------------------------------------------------*/

static VOID
report(                                /* on the screen and in the news      */
YTSES *s,
const CHAR *text)
{
     CHAR line[LINSIZ];

     ytu_copy(line,sizeof(line),text);
     yt_utline(s,line);
     news_add(s,line);
}

static VOID
pickn(                                 /* 1 to n                             */
YTSES *s,
MAINT *m,
FLOAT n)
{
     ytu_randomize(&s->seed,yt_timer(s));
     m->pick = sadd(sint(smul(rnd(s),n)),1.0f);
}

static VOID
picklow(                               /* several times, each time up to the */
YTSES *s,                              /*     last one: small numbers mostly */
MAINT *m,
FLOAT n,
SHORT times)
{
     ytu_randomize(&s->seed,yt_timer(s));
     if (n == 0.0f) {
          return;
     }
     while (times-- > 0) {
          n = sadd(sint(smul(rnd(s),n)),1.0f);
          m->pick = n;
     }
}

static FLOAT
elapsed(                               /* days since the last update, 0-10   */
YTSES *s,
FLOAT day,
FLOAT time,
FLOAT *today,
FLOAT *now)
{
     FLOAT days;

     yt_daynm(s,today,s->year);
     *now = sdiv(yt_timer(s),60.0f);
     days = sadd(ssub(*today,day),sdiv(ssub(*now,time),1440.0f));
     if (days > 10.0f || days < 0.0f) {
          days = 10.0f;
     }
     return days;
}

/*--- players ---------------------------------------------------------------*/

static VOID
offteam(                               /* take a player off a team's list    */
YTSES *s,
LONG team,
LONG plr)
{
     YTSEC *t;

     t = &s->rec.sec;
     get_sector(s,team);
     if (t->mem1 == (FLOAT)plr) {
          t->mem1 = 0.0f;
     }
     if (t->mem2 == (FLOAT)plr) {
          t->mem2 = 0.0f;
     }
     if (t->mem3 == (FLOAT)plr) {
          t->mem3 = 0.0f;
     }
     if (t->mem4 == (FLOAT)plr) {
          t->mem4 = 0.0f;
     }
     put_sector(s,team);
}

static VOID
killplr(                               /* the Xannor destroyed the ship      */
YTSES *s,
MAINT *m,
LONG plr)
{
     LONG i,team;

     s->shpsec[IDX(plr)] = 0;
     s->shpclk[IDX(plr)] = 0.0f;
     get_player(s,plr);
     s->rec.plr.killer = -1.0f;
     s->rec.plr.sector = 0.0f;
     s->rec.plr.ports = 0.0f;
     put_player(s,plr);
     for (i = 1 ; i <= m->nprt ; i++) {
          get_port(s,i);
          if (s->rec.prt.owner == (FLOAT)plr) {
               s->rec.prt.owner = 0.0f;
               s->rec.prt.treas = 0.0f;
               put_port(s,i);
          }
     }
     for (i = 1 ; i <= m->nsec ; i++) {
          get_sector(s,i);
          if (s->rec.sec.figown == (FLOAT)plr) {
               s->rec.sec.figown = -2.0f;
               put_sector(s,i);
          }
     }
     get_player(s,plr);
     team = (LONG)s->rec.plr.team;
     if (team != 0) {
          offteam(s,team,plr);
          get_player(s,plr);
          s->rec.plr.team = 0.0f;
          put_player(s,plr);
     }
}

static VOID
dropplr(                               /* delete a player                    */
YTSES *s,
MAINT *m,
LONG plr)
{
     LONG i,n,team;

     s->shpsec[IDX(plr)] = 0;
     s->shpclk[IDX(plr)] = 0.0f;
     get_player(s,plr);
     team = (LONG)s->rec.plr.team;
     s->rec.plr.plays = 0.0f;
     put_player(s,plr);
     if (team != 0) {
          offteam(s,team,plr);
     }
     for (i = 1 ; i <= m->npln ; i++) {
          get_planet(s,i);
          if (s->rec.pln.owner == (FLOAT)plr) {
               s->rec.pln.owner = 0.0f;
               s->rec.pln.forces = 0.0f;
               put_planet(s,i);
          }
     }
     get_player(s,plr);
     s->rec.plr.namlen = 0.0f;
     s->rec.plr.team = 0.0f;
     put_player(s,plr);
     for (i = 1 ; i <= m->nsec ; i++) {
          get_sector(s,i);
          if (s->rec.sec.figown == (FLOAT)plr) {
               s->rec.sec.figown = 0.0f;
               s->rec.sec.figs = 0.0f;
               put_sector(s,i);
          }
     }
     msg_open(s);
     n = msg_count(s);
     for (i = 1 ; i <= n ; i++) {
          msg_get(s,i);
          if (s->msg.to == (FLOAT)plr || s->msg.from == (FLOAT)plr) {
               s->msg.life = 0.0f;
               msg_put(s,i);
          }
     }
     msg_close(s);
     for (i = 2 ; i <= s->plrend ; i++) {
          get_player(s,i);
          if (s->rec.plr.killer == (FLOAT)plr) {
               s->rec.plr.killer = -98.0f;
               put_player(s,i);
          }
     }
}

static VOID
players(                               /* cloaks, and who stays away too long*/
YTSES *s,
MAINT *m,
FLOAT oldest)
{
     YTPLR *p;
     CHAR name[LINSIZ];
     CHAR line[LINSIZ];
     LONG i;
     FLOAT cloak;

     p = &s->rec.plr;
     for (i = 2 ; i <= s->plrend ; i++) {
          get_player(s,i);
          if (p->namlen == 0.0f) {
               continue;
          }
          ytu_copy(name,sizeof(name),recname(s));
          cloak = p->cloak;
          if (cloak < 0.0f) {
               cloak = 1.0f;
          }
          s->shpsec[IDX(i)] = (LONG)p->sector;
          s->shpclk[IDX(i)] = cloak;
          if (cloak > 0.0f) {
               cloak = ssub(cloak,0.05f);
               if (cloak < 0.0f) {
                    cloak = 0.0f;
               }
               s->shpclk[IDX(i)] = cloak;
               p->cloak = cloak;
               put_player(s,i);
               if (cloak == 0.0f) {
                    report(s,yt_text(s,Y0789,name));
                    ytu_copy(line,sizeof(line),yt_text(s,Y0790,
                         yt_time(s),yt_date(s)));
                    msg_short(s,1,i,-2,line);
                    continue;
               }
          }
          if (p->lastday > oldest || p->killer == 0.0f) {
               continue;
          }
          report(s,yt_text(s,Y0791,name));
          dropplr(s,m,i);
          name_drop(s,name);
     }
}

/*--- ports and planets -----------------------------------------------------*/

static VOID
ports(
YTSES *s,
MAINT *m)
{
     YTPRT *p;
     LONG i,sick;
     SHORT k;
     DOUBLE amt[4];
     DOUBLE most;
     FLOAT prod[4];
     FLOAT elas[4];
     FLOAT days,today,now;

     p = &s->rec.prt;
     sick = 0;
     for (i = 1 ; i <= m->nprt ; i++) {
          get_port(s,i);
          elas[0] = 0.0f;
          for (k = 1 ; k <= 3 ; k++) {
               amt[k] = p->stock[k - 1];
               prod[k] = p->prod[k - 1];
               elas[k] = -sabs(p->elas[k - 1]);
          }
          days = elapsed(s,p->day,p->time,&today,&now);
          for (k = 1 ; k <= 3 ; k++) {
               amt[k] = amt[k] + smul(prod[k],days);
               if (amt[k] / 10.0 > prod[k]) {
                    prod[k] = dtos(amt[k] / 10.0);
               }
          }
          if (sadd(sadd(prod[1],prod[2]),prod[3]) > 1000000.0f) {
               sick++;
               for (k = 1 ; k <= 3 ; k++) {
                    if (prod[k] > 500.0f) {
                         prod[k] = sadd(smul(rnd(s),prod[k]),500.0f);
                    }
               }
               for (k = 1 ; k <= 3 ; k++) {
                    if (amt[k] > smul(prod[k],10.0f)) {
                         amt[k] = smul(prod[k],10.0f);
                    }
               }
          }
          p->day = today;
          p->time = now;
          most = 0.0;
          for (k = 1 ; k <= 3 ; k++) {
               p->stock[k - 1] = dtos(amt[k]);
               p->prod[k - 1] = prod[k];
               if (amt[k] > most) {
                    most = dtos(amt[k]);
                    m->best = k;
               }
          }
          p->cls = (FLOAT)(4 - m->best);
          elas[m->best] = sabs(elas[m->best]);
          for (k = 1 ; k <= 3 ; k++) {
               p->elas[k - 1] = elas[k];
          }
          put_port(s,i);
     }
     if (sick != 0) {
          yt_utline(s,"");
          report(s,yt_text(s,Y0792,strs((FLOAT)sick)));
     }
}

static VOID
trouble(                               /* plague or civil war on a planet    */
YTSES *s,
MAINT *m,
GBOOL war,
FLOAT units,                           /* production before it               */
FLOAT *amt,
FLOAT *prod)
{
     FLOAT r1,r2,forces;
     SHORT k;

     forces = amt[8];
     for (k = 1 ; k <= 3 ; k++) {
          prod[k] = smul(rnd(s),prod[k]);
     }
     if (amt[8] > 0.0f) {
          r1 = rnd(s);
          r2 = rnd(s);
          amt[8] = ssub(amt[8],smul(smul(amt[8],r1),r2));
     }
     for (k = 1 ; k <= 3 ; k++) {
          if (amt[k] > smul(prod[k],10.0f)) {
               amt[k] = smul(prod[k],10.0f);
          }
     }
     yt_utline(s,"");
     if (war) {
          m->riot = sint(smul(rnd(s),amt[7]));
          amt[7] = dtos(amt[7] - m->riot);
     }
     report(s,yt_text(s,Y0793,yt_msg(s,war ? Y0794 : Y0795),recname(s)));
     report(s,yt_text(s,Y0796,strs(units),
          strs(sadd(sadd(prod[1],prod[2]),prod[3]))));
     if (sint(amt[8]) != sint(forces) && sint(forces) > 0.0f) {
          report(s,yt_text(s,Y0797,strs(sint(forces)),strs(sint(amt[8]))));
     }
     if (m->riot != 0.0) {
          report(s,yt_text(s,Y0798,strd(m->riot)));
     }
}

static VOID
planets(
YTSES *s,
MAINT *m)
{
     static const FLOAT rate[] = {     /* what the bank adds to each         */
          0.0f,10000.0f,20000.0f,30000.0f,500.0f
     };
     YTPLN *p;
     LONG i;
     SHORT k;
     FLOAT amt[10];
     FLOAT prod[10];
     FLOAT more[10];
     FLOAT days,today,now,units,r1,r2;
     GBOOL plague,war;

     p = &s->rec.pln;
     memset(prod,0,sizeof(prod));
     for (i = 1 ; i <= m->npln ; i++) {
          get_planet(s,i);
          if (p->namlen <= 0.0f) {
               continue;
          }
          for (k = 1 ; k <= 3 ; k++) {
               amt[k] = p->stock[k - 1];
               prod[k] = p->prod[k - 1];
          }
          amt[4] = p->figs;
          amt[5] = p->missiles;
          amt[6] = p->mines;
          amt[7] = p->bank;
          amt[8] = p->forces;
          amt[9] = p->bolts;
          units = sadd(sadd(prod[1],prod[2]),prod[3]);
          prod[4] = sint(units);
          prod[5] = sint(sdiv(units,2500.0f));
          prod[6] = sint(sdiv(units,25000.0f));
          prod[9] = sint(smul(units,0.00001f));
          days = elapsed(s,p->day,p->time,&today,&now);
          for (k = 1 ; k <= 4 ; k++) {
               more[k] = sdiv(amt[7],rate[k]);
          }
          more[5] = smul(amt[7],0.00001f);
          more[6] = smul(amt[7],0.000004f);
          more[8] = sdiv(amt[7],10000.0f);
          more[9] = dtos(amt[7] * 0.00000004);
          amt[7] = sint(sadd(amt[7],smul(smul(amt[7],days),0.01f)));
          amt[8] = sint(sadd(sadd(amt[8],smul(smul(amt[8],days),0.01f)),
               smul(more[8],days)));
          for (k = 1 ; k <= 6 ; k++) {
               amt[k] = sadd(amt[k],smul(sadd(prod[k],more[k]),days));
               if (amt[k] > smul(prod[k],10.0f) && k < 4) {
                    prod[k] = sdiv(amt[k],10.0f);
               }
          }
          amt[9] = sadd(amt[9],smul(sadd(prod[9],more[9]),days));
          for (k = 1 ; k <= 3 ; k++) {
               prod[k] = sadd(prod[k],smul(smul(prod[k],days),0.01f));
          }
          for (k = 1 ; k <= 3 ; k++) {
               if (prod[k] < 1.0f) {
                    prod[k] = 1.0f;
               }
          }
          units = sadd(sadd(prod[1],prod[2]),prod[3]);
          r1 = smul(rnd(s),units);
          r2 = sadd(smul(rnd(s),1000000.0f),100000.0f);
          plague = r1 > r2;
          war = smul(rnd(s),amt[8]) > 1000000.0f;
          if (plague || war) {
               trouble(s,m,war,units,amt,prod);
               get_planet(s,i);
          }
          p->day = today;
          for (k = 1 ; k <= 3 ; k++) {
               p->prod[k - 1] = prod[k];
               p->stock[k - 1] = amt[k];
          }
          p->figs = amt[4];
          p->missiles = amt[5];
          p->mines = amt[6];
          p->bank = amt[7];
          p->forces = amt[8];
          p->bolts = amt[9];
          p->time = now;
          put_planet(s,i);
     }
}

static VOID
newplanet(                             /* settle the planet in the record    */
YTSES *s,
const CHAR *name,
FLOAT prod,
FLOAT owner)
{
     YTPLN *p;
     SHORT k;

     p = &s->rec.pln;
     rec_setname(s,name);
     p->namlen = (FLOAT)ytu_len(name);
     for (k = 0 ; k < 3 ; k++) {
          p->prod[k] = prod;
          p->stock[k] = 0.0f;
     }
     p->missiles = 0.0f;
     p->owner = owner;
     p->mines = 0.0f;
}

static LONG
findpln(                               /* sector of a planet, 0 none         */
YTSES *s,
MAINT *m,
LONG pln)
{
     LONG sec;

     for (sec = 1 ; sec <= m->nsec ; sec++) {
          get_sector(s,sec);
          if (s->rec.sec.planet == (FLOAT)pln) {
               return sec;
          }
     }
     return 0;
}

static VOID
wanderer(                              /* planet 1 moves about               */
YTSES *s,
MAINT *m)
{
     YTPLN *p;
     LONG sec;
     FLOAT today;

     p = &s->rec.pln;
     sec = findpln(s,m,1L);
     if (sec != 0) {
          s->rec.sec.planet = 0.0f;
          put_sector(s,sec);
     }
     else {
          yt_daynm(s,&today,s->year);
          report(s,yt_msg(s,Y0799));
          get_planet(s,1);
          newplanet(s,"The Wanderer",5000.0f,0.0f);
          p->day = ssub(today,10.0f);
          p->forces = 0.0f;
          p->bank = 250000.0f;
          put_planet(s,1);
          report(s,yt_msg(s,Y0800));
     }
     yt_utline(s,"");
     do {
          pickn(s,m,(FLOAT)m->nsec);
          yt_utline(s,"Wanderer has successfully warped!");
          get_sector(s,m->pick);
     } while (s->rec.sec.planet > 0.0f);
     s->rec.sec.planet = 1.0f;
     put_sector(s,m->pick);
     get_planet(s,1);
     p->owner = 0.0f;
     if (p->bank == 0.0f) {
          p->bank = 250000.0f;
     }
     put_planet(s,1);
}

static VOID
xannoron(                              /* the planet at the Xannor base      */
YTSES *s,
MAINT *m)
{
     YTPLN *p;
     FLOAT today;

     p = &s->rec.pln;
     get_sector(s,s->xansec);
     if (s->rec.sec.planet != (FLOAT)m->npln && s->rec.sec.planet == 0.0f) {
          yt_daynm(s,&today,s->year);
          yt_utline(s,"");
          report(s,yt_msg(s,Y0801));
          get_planet(s,m->npln);
          newplanet(s,"Xannoron",100000.0f,-1.0f);
          p->day = today;
          p->time = sint(sdiv(yt_timer(s),60.0f));
          p->forces = sint(smul(rnd(s),250.0f));
          p->bank = sadd(smul(rnd(s),10000000.0f),100000.0f);
          put_planet(s,m->npln);
          report(s,yt_msg(s,Y0802));
          get_sector(s,s->xansec);
          s->rec.sec.planet = (FLOAT)m->npln;
          put_sector(s,s->xansec);
     }
     get_planet(s,m->npln);
     p->forces = sadd(p->forces,sint(smul(rnd(s),25.0f)));
     p->owner = -1.0f;
     if (p->bank == 0.0f) {
          p->bank = 1000000.0f;
     }
     put_planet(s,m->npln);
}

/*--- the way from sector to sector -----------------------------------------*/

static GBOOL
getmap(                                /* all warps into memory              */
YTSES *s,
MAINT *m)
{
     LONG sec;
     SHORT way;

     m->warp = (SHORT (*)[6])yt_alloc(((size_t)m->nsec + 1)
          * sizeof(m->warp[0]));
     if (m->warp == NULL) {
          return FALSE;
     }
     for (sec = 1 ; sec <= m->nsec ; sec++) {
          get_sector(s,sec);
          for (way = 0 ; way < 6 ; way++) {
               m->warp[IDX(sec)][way] = sidx(s->rec.sec.warp[way]);
          }
     }
     return TRUE;
}

static VOID
findway(                               /* s->path[sector][1] = next sector   */
YTSES *s,
MAINT *m,
LONG from,
LONG to)
{
     LONG head,tail;
     SHORT here,next,way;

     if (from == to) {
          s->path[0][0] = (SHORT)from;
          s->path[0][1] = 0;
          s->path[IDX(from)][1] = 0;
          return;
     }
     memset(s->path,0,sizeof(s->path));
     head = 1;
     tail = 1;
     s->path[1][1] = (SHORT)from;
     s->path[IDX(from)][0] = -1;
     do {
          here = s->path[IDX(head)][1];
          for (way = 0 ; way < 6 ; way++) {
               next = m->warp[here][way];
               if (next != 0 && s->path[next][0] == 0) {
                    s->path[next][0] = here;
                    tail++;
                    s->path[IDX(tail)][1] = next;
               }
          }
          head++;
     } while (s->path[IDX(to)][0] == 0 && head <= tail);
     if (head > tail) {
          report(s,yt_text(s,Y0803,strs((FLOAT)from),strs((FLOAT)to)));
          s->path[IDX(from)][1] = 0;
          return;
     }
     here = (SHORT)to;
     do {
          next = here;
          here = s->path[next][0];
          s->path[here][1] = next;
     } while (s->path[here][0] != -1);
     s->path[IDX(to)][1] = 0;
}

/*--- fights of the Xannor --------------------------------------------------*/

static FLOAT
rounds(                                /* fighters in one round of a fight   */
DOUBLE left1,
DOUBLE left2)
{
     if (left1 < 500.0 || left2 < 500.0) {
          return 1.0f;
     }
     return left1 > 5000.0 && left2 > 5000.0 ? 5000.0f : 500.0f;
}

static VOID
hitship(                               /* group g attacks a player's ship    */
YTSES *s,
MAINT *m,
LONG plr,
SHORT g)
{
     DOUBLE figs,mine,shld,lost,hit;
     CHAR line[LINSIZ];
     FLOAT n;

     if (plr < 2 || plr > s->plrend || m->gfig[g] < 1.0f
       || m->gsec[g] < 1.0f || m->gsec[g] > (FLOAT)m->nsec) {
          return;
     }
     get_player(s,plr);
     figs = s->rec.plr.figs;
     mine = m->gfig[g];
     shld = s->rec.plr.shields;
     if (s->rec.plr.sector != m->gsec[g]) {
          return;
     }
     lost = 0.0;
     hit = 0.0;
     while (hit < figs && lost < mine) {
          n = rounds(figs - hit,mine - lost);
          if (rnd(s) > 0.5f) {
               lost = n + lost;
          }
          else {
               hit = n + hit;
          }
     }
     figs = figs - hit;
     if (hit > 0.0) {
          msg_short(s,1,plr,-1,yt_text(s,Y0804,strd(hit)));
     }
     get_player(s,plr);
     s->rec.plr.figs = dtos(figs);
     put_player(s,plr);
     if (figs < 1.0 && mine - lost > 0.0 && shld > 0.0) {
          while (lost < mine && shld > 0.0) {
               n = rounds(mine - lost,shld);
               if (rnd(s) >= 0.5f) {
                    shld = shld - n;
               }
               else {
                    lost = n + lost;
               }
          }
          msg_short(s,1,plr,-1,yt_text(s,Y0805,strd(shld)));
          if (shld > 0.0) {
               get_player(s,plr);
               s->rec.plr.shields = dtos(shld);
               put_player(s,plr);
          }
     }
     if (figs < 1.0 && shld < 1.0) {
          killplr(s,m,plr);
     }
     m->gfig[g] = dtos(m->gfig[g] - lost);
     get_player(s,plr);
     ytu_copy(line,sizeof(line),yt_text(s,Y0806,recname(s),
          strd(lost),strd(hit)));
     if (m->gfig[g] < 1.0f) {
          ytu_cat(line,sizeof(line),yt_text(s,Y0807,strd(shld)));
          m->target = (LONG)m->gsec[g];
          m->gsec[g] = 0.0f;
          m->gfig[g] = 0.0f;
     }
     else {
          if (s->rec.plr.killer == -1.0f) {
               ytu_cat(line,sizeof(line),yt_msg(s,Y0808));
          }
          s->shpsec[IDX(plr)] = 0;
          s->shpclk[IDX(plr)] = 0.0f;
          m->target = 0;
     }
     report(s,line);
     if (s->rec.plr.killer == -1.0f) {
          msg_short(s,1,plr,-1,yt_msg(s,Y0809));
     }
}

static VOID
hitplanet(                             /* group g attacks the planet there   */
YTSES *s,
MAINT *m,
SHORT g)
{
     YTPLN *p;
     LONG sec,pln;
     CHAR name[LINSIZ];
     CHAR line[LINSIZ];
     FLOAT prod[3];
     FLOAT stock[3];
     FLOAT forces,n;
     SHORT k;

     p = &s->rec.pln;
     sec = (LONG)m->gsec[g];
     get_sector(s,sec);
     pln = (LONG)s->rec.sec.planet;
     if (pln == 0 || (s->rec.sec.figs != -1.0f && s->rec.sec.figs != 0.0f)
       || m->gfig[g] < 1.0f) {
          return;
     }
     get_planet(s,pln);
     if (p->namlen == 0.0f || p->owner == -1.0f) {
          return;
     }
     ytu_copy(name,sizeof(name),recname(s));
     for (k = 0 ; k < 3 ; k++) {
          prod[k] = p->prod[k];
          stock[k] = p->stock[k];
     }
     forces = p->forces;
     ytu_copy(line,sizeof(line),yt_text(s,Y0810,strs(m->gfig[g]),name));
     report(s,line);
     while (forces > 0.0f && m->gfig[g] > 0.0f) {
          forces = ssub(forces,1.0f);
          m->gfig[g] = ssub(ssub(m->gfig[g],
               sint(smul(rnd(s),1000.0f))),1.0f);
     }
     if (forces < 0.0f) {
          forces = 0.0f;
     }
     while (m->gfig[g] > 0.0f
       && (prod[0] > 0.0f || prod[1] > 0.0f || prod[2] > 0.0f)) {
          n = prod[0] > 500.0f || prod[1] > 500.0f || prod[2] > 500.0f
               ? 450.0f : 1.0f;
          if (rnd(s) < 0.5f) {
               for (k = 0 ; k < 3 ; k++) {
                    prod[k] = ssub(prod[k],sdiv(smul(rnd(s),n),3.0f));
               }
          }
          else {
               m->gfig[g] = ssub(m->gfig[g],n);
          }
     }
     for (k = 0 ; k < 3 ; k++) {
          if (prod[k] < 0.0f) {
               prod[k] = 0.0f;
          }
          if (stock[k] > smul(prod[k],10.0f)) {
               stock[k] = smul(prod[k],10.0f);
          }
     }
     get_planet(s,pln);
     for (k = 0 ; k < 3 ; k++) {
          p->prod[k] = prod[k];
          p->stock[k] = stock[k];
     }
     p->forces = forces;
     if (forces == 0.0f) {
          p->owner = 0.0f;
     }
     put_planet(s,pln);
     if (prod[0] == 0.0f && prod[1] == 0.0f && prod[2] == 0.0f) {
          m->target = 0;
          get_sector(s,sec);
          s->rec.sec.planet = 0.0f;
          put_sector(s,sec);
          get_planet(s,pln);
          ytu_copy(line,sizeof(line),yt_text(s,Y0811,name));
          p->namlen = 0.0f;
          put_planet(s,pln);
     }
     if (m->gfig[g] < 1.0f) {
          ytu_copy(line,sizeof(line),yt_msg(s,Y0812));
          m->target = (LONG)m->gsec[g];
          m->gfig[g] = 0.0f;
          m->gsec[g] = 0.0f;
     }
     report(s,yt_text(s,Y0813,line));
}

static VOID
xanmove(                               /* group g goes one sector on         */
YTSES *s,
MAINT *m,
SHORT g,
LONG from,
LONG to)
{
     YTSEC *p;
     CHAR line[LINSIZ];
     LONG own,i,mines;
     DOUBLE figs,lost,hit;
     FLOAT left,start,gone,n;

     if (from < 1 || to < 1 || from > m->nsec || to > m->nsec
       || from == to) {
          return;
     }
     p = &s->rec.sec;
     left = m->gfig[g];
     m->gsec[g] = (FLOAT)to;
     get_sector(s,to);
     figs = p->figs;
     own = (LONG)p->figown;
     mines = (LONG)p->mines;
     if (mines != 0) {
          start = left;
          gone = 0.0f;
          for (i = mines ; i > 0 ; i--) {
               pickn(s,m,1000.0f);
               n = m->pick > left ? left : m->pick;
               if (n > 0.0f && left > 0.0f) {
                    left = ssub(left,n);
                    gone = sadd(gone,n);
                    get_sector(s,to);
                    mines--;
                    p->mines = (FLOAT)mines;
                    put_sector(s,to);
               }
          }
          if (gone != 0.0f) {
               report(s,yt_text(s,Y0814,strs(start),strs((FLOAT)to)));
               if (left < 1.0f) {
                    report(s,yt_msg(s,Y0815));
                    m->gfig[g] = 0.0f;
                    m->gsec[g] = 0.0f;
                    left = 0.0f;
               }
               else {
                    report(s,yt_text(s,Y0816,strs(gone)));
                    m->gfig[g] = left;
               }
          }
     }
     if (own == -1 || own == 0 || figs < 1.0 || left < 1.0f) {
          return;
     }
     lost = 0.0;
     hit = 0.0;
     while (hit < figs && left > lost) {
          n = rounds(figs - hit,left - lost);
          if (rnd(s) > 0.5f) {
               lost = n + lost;
          }
          else {
               hit = n + hit;
          }
     }
     if (own == -2) {
          ytu_copy(line,sizeof(line),yt_msg(s,Y0817));
     }
     else {
          get_record(s,own);
          ytu_copy(line,sizeof(line),yt_join(" *** %s",recname(s)));
     }
     ytu_cat(line,sizeof(line),yt_text(s,Y0818,strd(lost),
          strd(hit)));
     get_sector(s,to);
     if (hit > figs) {
          hit = figs;
     }
     left = dtos(left - lost);
     if (left < 1.0f) {
          left = 0.0f;
     }
     m->gfig[g] = left;
     if (hit >= figs) {
          p->figs = 0.0f;
          p->figown = 0.0f;
          ytu_cat(line,sizeof(line),yt_msg(s,Y0819));
          m->target = 0;
     }
     if (m->gfig[g] < 1.0f) {
          p->figs = dtos(figs - hit);
          ytu_cat(line,sizeof(line),yt_msg(s,Y0820));
          m->target = (LONG)m->gsec[g];
          m->gfig[g] = 0.0f;
          m->gsec[g] = 0.0f;
     }
     put_sector(s,to);
     report(s,line);
}

/*--- the Xannor ------------------------------------------------------------*/

static VOID
gather(                                /* the groups, where they were left   */
YTSES *s,
MAINT *m)
{
     SHORT g,i;

     for (g = 1 ; g <= GROUPS ; g++) {
          get_sector(s,g);
          m->gsec[g] = s->rec.sec.xanwin;
          s->rec.sec.xanwin = 0.0f;
          put_sector(s,g);
          m->gfig[g] = 0.0f;
     }
     for (g = 1 ; g <= GROUPS ; g++) {
          if (m->gsec[g] > 0.0f) {
               get_sector(s,m->gsec[g]);
               if (s->rec.sec.figown == -1.0f) {
                    m->gfig[g] = s->rec.sec.figs;
                    s->rec.sec.figs = 0.0f;
                    s->rec.sec.figown = 0.0f;
                    put_sector(s,m->gsec[g]);
               }
          }
     }
     for (g = 1 ; g < GROUPS ; g++) {
          for (i = (SHORT)(g + 1) ; i <= GROUPS ; i++) {
               if (m->gsec[g] == m->gsec[i]) {
                    m->gsec[i] = 0.0f;
                    m->gfig[g] = sadd(m->gfig[g],m->gfig[i]);
                    m->gfig[i] = 0.0f;
               }
          }
     }
     for (g = 1 ; g <= GROUPS ; g++) {
          if (m->gfig[g] < 1.0f || m->gsec[g] < 1.0f) {
               m->gsec[g] = 0.0f;
               m->gfig[g] = 0.0f;
          }
     }
}

static GBOOL
reclaim(                               /* fight for the base if it was taken */
YTSES *s,
MAINT *m)
{
     DOUBLE figs;
     LONG own;
     FLOAT n;
     CHAR name[LINSIZ];
     const CHAR *how;

     m->gsec[1] = (FLOAT)s->xansec;
     get_sector(s,s->xansec);
     figs = s->rec.sec.figs;
     own = (LONG)s->rec.sec.figown;
     if ((own >= -1 && own <= 1) || figs <= 0.0) {
          return FALSE;
     }
     ytu_copy(name,sizeof(name),yt_msg(s,Y0821));
     if (own > 1) {
          get_record(s,own);
          ytu_copy(name,sizeof(name),recname(s));
     }
     report(s,yt_text(s,Y0822,name));
     while (figs > 0.0 && m->gfig[1] > 0.0f) {
          n = m->gfig[1] > 250.0f && figs > 250.0 ? 250.0f : 1.0f;
          if (rnd(s) <= 0.5f) {
               figs = figs - n;
          }
          else {
               m->gfig[1] = ssub(m->gfig[1],n);
          }
     }
     get_sector(s,s->xansec);
     if (figs <= 0.0) {
          how = yt_msg(s,Y0823);
          s->rec.sec.figs = 0.0f;
          s->rec.sec.figown = 0.0f;
     }
     else {
          how = yt_msg(s,Y0824);
          s->rec.sec.figs = dtos(figs);
     }
     put_sector(s,s->xansec);
     report(s,how);
     return TRUE;
}

static VOID
movebase(
YTSES *s,
MAINT *m)
{
     YTSEC *p;
     LONG old;
#ifdef YT_BBS
     LONG loops;

     loops = 0;
#endif
     p = &s->rec.sec;
     old = s->xansec;
     do {
#ifdef YT_BBS
          if (++loops > YT_LOOPS) {
               return;                 /* no room: the base stays            */
          }
#endif
          pickn(s,m,(FLOAT)(m->nsec - SAFESEC));
          m->pick = sadd(m->pick,(FLOAT)SAFESEC);
          get_sector(s,m->pick);
     } while ((p->figs > 1.0f && p->figown != -1.0f) || p->planet > 1.0f);
     s->xansec = (LONG)m->pick;
     m->gsec[1] = m->pick;
     get_config(s);
     s->rec.cfg.xansec = m->pick;
     put_config(s);
     get_sector(s,old);
     if (p->planet == (FLOAT)m->npln) {
          p->planet = 0.0f;
          put_sector(s,old);
     }
     get_sector(s,s->xansec);
     p->planet = (FLOAT)m->npln;
     put_sector(s,s->xansec);
     report(s,yt_msg(s,Y0825));
     yt_utline(s,"");
}

#ifdef YT_BBS
static VOID
lostway(                               /* the group would go on for ever     */
YTSES *s,
SHORT g)
{
     report(s,yt_text(s,Y0746,strs((FLOAT)g)));
}
#endif

static VOID
march(                                 /* group g goes to a sector, attacks  */
YTSES *s,                              /*     what it finds on the way       */
MAINT *m,
SHORT g,
LONG goal,
LONG hunted)                           /* the top player, or 0               */
{
     LONG i,from;
     FLOAT r;
     GBOOL seen;
#ifdef YT_BBS
     LONG loops;

     loops = 0;
#endif
     do {
#ifdef YT_BBS
          if (++loops > YT_LOOPS) {
               lostway(s,g);
               return;
          }
#endif
          if (m->gfig[g] < 1.0f || m->gsec[g] < 1.0f) {
               m->gsec[g] = 0.0f;
               m->gfig[g] = 0.0f;
               return;
          }
          from = (LONG)m->gsec[g];
          xanmove(s,m,g,from,(LONG)s->path[IDX(from)][1]);
          hitplanet(s,m,g);
          if (m->gfig[g] < 1.0f || m->gsec[g] == 0.0f) {
               m->gsec[g] = 0.0f;
               m->gfig[g] = 0.0f;
               return;
          }
          for (i = 2 ; i <= s->plrend ; i++) {
               r = rnd(s);
               seen = ssub(s->shpclk[IDX(i)],0.33f) <= r;
               if ((FLOAT)s->shpsec[IDX(i)] == m->gsec[g] && g != HUNTER
                 && seen) {
                    hitship(s,m,i,g);
               }
          }
     } while (m->gsec[g] != (FLOAT)goal);
     if (hunted != 0 && g == HUNTER) {
          hitship(s,m,hunted,g);
     }
     if (g == HUNTER && m->gfig[g] > 0.0f && m->gsec[g] > 0.0f) {
          get_sector(s,m->gsec[g]);
          s->rec.sec.mines = sadd(s->rec.sec.mines,1.0f);
          put_sector(s,m->gsec[g]);
     }
}

static VOID
prowl(                                 /* one trip of group g                */
YTSES *s,
MAINT *m,
SHORT g,
GBOOL revenge,
FLOAT worth,                           /* of the top player                  */
LONG huntsec,
LONG hunted)
{
     LONG i,k,goal;
     GBOOL seen;

     do {
          pickn(s,m,(FLOAT)m->nsec);
     } while (m->gsec[g] == m->pick);
     goal = (LONG)m->pick;
     for (i = revenge ? 25 : 1 ; i > 0 ; i--) {
          pickn(s,m,(FLOAT)m->nsec);
          get_sector(s,m->pick);
          if ((s->rec.sec.figs > 1.0f && s->rec.sec.figown != -1.0f)
            || s->rec.sec.planet > 1.0f) {
               m->target = (LONG)m->pick;
          }
          for (k = 2 ; k <= s->plrend && m->target == 0 ; k++) {
               seen = rnd(s) > s->shpclk[IDX(k)];
               if ((FLOAT)s->shpsec[IDX(k)] == m->pick && (seen || revenge)) {
                    m->target = (LONG)m->pick;
               }
          }
          if (m->target != 0) {
               break;
          }
     }
     if (m->target > SAFESEC) {
          goal = m->target;
     }
     if ((revenge && g > 15 && huntsec != 0) || g == HUNTER) {
          goal = huntsec;
     }
     if (m->gfig[1] < sdiv(worth,2000.0f)) {
          goal = s->xansec;
     }
     yt_utline(s,yt_join("%sSize:%s ",lefts(yt_join(
          "  -  Group:%s                ",strs((FLOAT)g)),28),
          strs(m->gfig[g])));
     findway(s,m,(LONG)m->gsec[g],goal);
     if (s->path[IDX((LONG)m->gsec[g])][1] != 0) {
          march(s,m,g,goal,hunted);
     }
}

static VOID
xannor(
YTSES *s,
MAINT *m)
{
     LONG i,top,hunted,huntsec;
     SHORT g;
     DOUBLE grow;
     FLOAT worth,total,r;
     GBOOL fought,revenge;
#ifdef YT_BBS
     LONG loops;
#endif

     yt_utline(s,"Locating Top Player... (For Groups 16 - 20 to Pick on!)");
     top = 0;
     worth = 0.0f;
     for (i = 2 ; i <= s->plrend ; i++) {
          get_player(s,i);
          if (s->rec.plr.namlen != 0.0f && s->rec.plr.worth > worth) {
               top = i;
               worth = s->rec.plr.worth;
          }
     }
     grow = sint(sdiv(worth,500.0f));
     news_add(s,yt_msg(s,Y0826));
     hunted = 0;
     huntsec = 0;
     if (top > 0) {
          get_player(s,top);
          r = rnd(s);
          if (s->rec.plr.worth >= 2500000.0f
            && ssub(s->shpclk[IDX(top)],0.33f) <= r) {
               hunted = top;
               huntsec = (LONG)s->rec.plr.sector;
               yt_utline(s,"");
               yt_utline(s,yt_join("Group 20 will hunt for %s",recname(s)));
               if (rnd(s) > 0.25f) {
                    huntsec = s->shpsec[IDX(top)];
               }
          }
     }
     if (huntsec <= SAFESEC || huntsec > m->nsec || hunted == 0) {
          pickn(s,m,(FLOAT)(m->nsec - SAFESEC));
          huntsec = (LONG)m->pick + SAFESEC;
          hunted = 0;
     }
     gather(s,m);
     total = 0.0f;
     for (g = 1 ; g <= GROUPS ; g++) {
          total = sadd(m->gfig[g],total);
     }
     if (total > sint(sdiv(worth,100.0f))) {
          grow = 0.0;
     }
     yt_utline(s,"");
     report(s,yt_text(s,Y0827,strd(grow)));
     yt_utline(s,"");
     m->gfig[1] = dtos(m->gfig[1] + grow);
     fought = reclaim(s,m);
     if (fought ? m->gfig[1] > 0.0f : (DOUBLE)m->gfig[1] == grow) {
          movebase(s,m);
     }
     revenge = FALSE;
     m->target = 0;
     get_sector(s,REVSEC);
     i = (LONG)s->rec.sec.xanwin;
     if (i > 0) {
          get_record(s,i);
          if (s->rec.plr.sector > (FLOAT)SAFESEC) {
               revenge = TRUE;
               m->target = s->shpsec[IDX(i)];
               yt_utline(s,"");
               report(s,yt_msg(s,Y0828));
               yt_utline(s,"");
          }
          get_sector(s,REVSEC);
          s->rec.sec.xanwin = 0.0f;
          put_sector(s,REVSEC);
     }
     yt_utline(s,"The Xannor are on the prowl...");
     yt_utline(s,"");
     for (g = 2 ; g <= GROUPS ; g++) {
          if (m->gfig[g] < 1.0f || m->gsec[g] < 1.0f) {
               if (m->gfig[1] < sdiv(worth,2000.0f)) {
                    continue;
               }
               picklow(s,m,m->gfig[1],4);
               m->gfig[g] = m->pick;
               m->gfig[1] = ssub(m->gfig[1],m->pick);
               m->gsec[g] = (FLOAT)s->xansec;
          }
#ifdef YT_BBS
          loops = 0;
#endif
          do {
#ifdef YT_BBS
               if (++loops > YT_LOOPS) {
                    lostway(s,g);
                    break;
               }
#endif
               prowl(s,m,g,revenge,worth,huntsec,hunted);
          } while (m->gsec[g] > 0.0f && m->gsec[g] <= (FLOAT)SAFESEC
            && m->gfig[g] > 0.0f);
     }
     for (g = 1 ; g <= GROUPS ; g++) {
          get_sector(s,g);
          s->rec.sec.xanwin = m->gsec[g];
          put_sector(s,g);
          if (m->gsec[g] > 0.0f && m->gsec[g] <= (FLOAT)m->nsec
            && m->gfig[g] > 0.0f) {
               get_sector(s,m->gsec[g]);
               s->rec.sec.figown = -1.0f;
               s->rec.sec.figs = sadd(m->gfig[g],s->rec.sec.figs);
               put_sector(s,m->gsec[g]);
          }
     }
}

/*--- the Mercenaries -------------------------------------------------------*/

static FLOAT
portax(                                /* a tenth of what the ports took     */
YTSES *s,
MAINT *m)
{
     LONG i;
     FLOAT tax,cut;

     tax = 0.0f;
     yt_utline(s,"");
     yt_utline(s,"");
     for (i = 2 ; i <= m->nprt ; i++) {
          get_port(s,i);
          if (s->rec.prt.treas != 0.0f) {
               cut = sint(sdiv(s->rec.prt.treas,10.0f));
               tax = sadd(cut,tax);
               s->rec.prt.treas = ssub(s->rec.prt.treas,cut);
               put_port(s,i);
          }
     }
     if (tax != 0.0f) {
          report(s,yt_text(s,Y0829,strs(tax)));
     }
     return tax;
}

static VOID
mercbase(                              /* their planet                       */
YTSES *s,
MAINT *m)
{
     YTPLN *p;
     LONG pln;
     FLOAT today;

     p = &s->rec.pln;
     pln = m->npln - 1;
     if (findpln(s,m,pln) == 0) {
          yt_daynm(s,&today,s->year);
          yt_utline(s,"");
          report(s,yt_msg(s,Y0830));
          get_planet(s,pln);
          newplanet(s,"Mercenary Base",100000.0f,-2.0f);
          p->day = ssub(today,10.0f);
          p->forces = 150000.0f;
          p->bank = 25000000.0f;
          put_planet(s,pln);
          do {
               pickn(s,m,(FLOAT)m->nsec);
               get_sector(s,m->pick);
          } while (s->rec.sec.planet > 0.0f);
          s->rec.sec.planet = (FLOAT)pln;
          put_sector(s,m->pick);
     }
     get_planet(s,pln);
     p->owner = -2.0f;
     if (p->forces < 1.0f) {
          p->forces = 150000.0f;
     }
     if (p->bank == 0.0f) {
          p->bank = 25000000.0f;
     }
     put_planet(s,pln);
}

static VOID
hiremercs(                             /* the tax pays for some more         */
YTSES *s,
MAINT *m,
FLOAT count)
{
     FLOAT each,sum;
     SHORT i;
#ifdef YT_BBS
     LONG loops;
#endif

     if (count < 1.0f) {
          return;
     }
     i = 1;
     each = sint(sdiv(count,10.0f));
     if (each < 1.0f) {
          each = count;
          i = 10;
     }
     sum = 0.0f;
     for ( ; i <= 10 ; i++) {
#ifdef YT_BBS
          loops = 0;
#endif
          do {
#ifdef YT_BBS
               if (++loops > YT_LOOPS) {
                    return;            /* fighters in every sector           */
               }
#endif
               pickn(s,m,(FLOAT)(m->nsec - 1));
               get_sector(s,m->pick + 1.0f);
          } while (s->rec.sec.figs > 0.0f);
          s->rec.sec.figown = -2.0f;
          s->rec.sec.figs = each;
          sum = sadd(sum,each);
          put_sector(s,m->pick + 1.0f);
     }
     if (sum != 0.0f) {
          report(s,yt_text(s,Y0831,strs(sum)));
     }
}

static VOID
deserters(                             /* small forces may join them         */
YTSES *s,
MAINT *m)
{
     LONG sec,own;
     FLOAT figs,r;

     for (sec = 1 ; sec <= m->nsec ; sec++) {
          get_sector(s,sec);
          if (s->rec.sec.figs <= 0.0f) {
               continue;
          }
          figs = s->rec.sec.figs;
          r = smul(rnd(s),100.0f);
          if (s->rec.sec.figown > 1.0f && r > figs) {
               own = (LONG)s->rec.sec.figown;
               s->rec.sec.figown = -2.0f;
               put_sector(s,sec);
               get_record(s,own);
               report(s,yt_text(s,Y0832,strs(figs),strs((FLOAT)sec),
                    recname(s)));
          }
     }
}

static GBOOL
mercmines(                             /* FALSE: nobody is left              */
YTSES *s,
MAINT *m,
LONG sec,
LONG mines,
DOUBLE *figs)
{
     DOUBLE start,n;
     FLOAT gone;

     start = dtos(*figs);
     gone = 0.0f;
     while (mines-- > 0) {
          picklow(s,m,10000.0f,2);
          n = m->pick;
          if (n > *figs) {
               n = dtos(*figs);
          }
          if (n > 0.0 && *figs > 0.0) {
               *figs = *figs - n;
               gone = sadd(gone,(FLOAT)n);
               get_sector(s,sec);
               s->rec.sec.mines = ssub(s->rec.sec.mines,1.0f);
               put_sector(s,sec);
          }
     }
     if (gone == 0.0f) {
          return TRUE;
     }
     report(s,yt_text(s,Y0833,strs((FLOAT)start),strs((FLOAT)sec)));
     if (*figs == 0.0) {
          report(s,yt_msg(s,Y0834));
          return FALSE;
     }
     report(s,yt_text(s,Y0816,strs(gone)));
     return TRUE;
}

static VOID
mercplanet(                            /* they stop at a planet              */
YTSES *s,
LONG sec,
LONG pln,
GBOOL first,                           /* it is where they started           */
DOUBLE figs,
DOUBLE there)
{
     CHAR name[LINSIZ];
     FLOAT more;

     get_planet(s,pln);
     more = sint(s->rec.pln.figs);
     ytu_copy(name,sizeof(name),recname(s));
     s->rec.pln.figs = 0.0f;
     put_planet(s,pln);
     get_sector(s,sec);
     s->rec.sec.figown = -2.0f;
     s->rec.sec.figs = dtos(more + figs + there);
     put_sector(s,sec);
     if (!first && there == 0.0) {
          report(s,yt_text(s,Y0835,strd(figs + there),name));
     }
     if (more > 0.0f) {
          report(s,yt_text(s,Y0836,strd(there + figs),strs(more),name));
     }
}

static GBOOL
mercfight(                             /* FALSE: they lost or stay there     */
YTSES *s,
LONG sec,
LONG own,
DOUBLE *figs,
DOUBLE there)
{
     CHAR name[LINSIZ];
     FLOAT n;

     ytu_copy(name,sizeof(name),yt_msg(s,Y0837));
     if (own != -1) {
          get_record(s,own);
          ytu_copy(name,sizeof(name),recname(s));
     }
     if (!(rnd(s) > 0.95f) && own >= 0) {
          report(s,yt_text(s,Y0838,strd(*figs),name,strs((FLOAT)sec)));
          msg_short(s,1,own,-2,yt_text(s,Y0839,strd(*figs),strs((FLOAT)sec)));
          get_sector(s,sec);
          s->rec.sec.figs = dtos(there + *figs);
          put_sector(s,sec);
          return FALSE;
     }
     report(s,yt_text(s,Y0840,strd(*figs),strd(there),name));
     while (there > 0.0 && *figs > 0.0) {
          n = there > 200.0 && *figs > 200.0 ? 150.0f : 1.0f;
          if (rnd(s) < 0.5f) {
               there = there - n;
          }
          else {
               *figs = *figs - n;
          }
     }
     report(s,yt_text(s,Y0841,yt_msg(s,*figs > 0.0 ? Y0842 : Y0843)));
     get_sector(s,sec);
     if (there > 0.0) {
          s->rec.sec.figs = dtos(there);
     }
     else {
          s->rec.sec.figs = 0.0f;
          s->rec.sec.figown = 0.0f;
     }
     put_sector(s,sec);
     return *figs > 0.0;
}

static VOID
mercmove(                              /* the group in this sector           */
YTSES *s,
MAINT *m,
LONG start)
{
     YTSEC *p;
     LONG sec,goal,pln,own,mines;
     DOUBLE figs,there;
     FLOAT r;

     p = &s->rec.sec;
     get_sector(s,start);
     figs = p->figs;
     if (p->figown != -2.0f || figs == 0.0) {
          return;
     }
     r = rnd(s);
     if (p->planet > 0.0f && r < 0.66f) {
          return;
     }
     p->figown = 0.0f;
     p->figs = 0.0f;
     put_sector(s,start);
     do {
          pickn(s,m,(FLOAT)m->nsec);
          goal = (LONG)m->pick;
     } while (goal == start);
     findway(s,m,start,goal);
     yt_utline(s,yt_join("  - %s Mercenaries moving from sector%s ",
          strd(figs),strs((FLOAT)start)));
     sec = start;
     for ( ; ; ) {
          sec = s->path[IDX(sec)][1];
          if (sec == 0) {
               if (figs > 0.0) {
                    get_sector(s,goal);
                    p->figs = dtos(figs);
                    p->figown = -2.0f;
                    put_sector(s,goal);
               }
               return;
          }
          get_sector(s,sec);
          pln = (LONG)p->planet;
          there = p->figs;
          mines = (LONG)p->mines;
          own = (LONG)p->figown;
          if (mines != 0 && !mercmines(s,m,sec,mines,&figs)) {
               return;
          }
          if ((own == -2 || own == 0) && pln != 0) {
               mercplanet(s,sec,pln,sec == start,figs,there);
               return;
          }
          if (there > 0.0 && own == -2) {
               figs = figs + there;
               get_sector(s,sec);
               p->figown = 0.0f;
               p->figs = 0.0f;
               put_sector(s,sec);
          }
          else if (there > 0.0 && own != 0) {
               if (!mercfight(s,sec,own,&figs,there)) {
                    return;
               }
          }
     }
}

/*--- the lottery -----------------------------------------------------------*/

static GBOOL
lottery(                               /* TRUE: somebody won a planet        */
YTSES *s,
MAINT *m)
{
     YTPLN *p;
     CHAR name[LINSIZ];
     LONG plr,pln,sec;
     FLOAT r;
     SHORT k;

     p = &s->rec.pln;
     if (!(rnd(s) >= 0.5f)) {
          return FALSE;
     }
     pickn(s,m,(FLOAT)(s->plrend - 1));
     plr = (LONG)m->pick + 1;
     get_player(s,plr);
     if (s->rec.plr.namlen == 0.0f) {
          return FALSE;
     }
     ytu_copy(name,sizeof(name),recname(s));
     pickn(s,m,(FLOAT)m->npln);
     pln = (LONG)m->pick;
     get_planet(s,pln);
     if (p->namlen != 0.0f) {
          return FALSE;
     }
     pickn(s,m,(FLOAT)m->nsec);
     sec = (LONG)m->pick;
     get_sector(s,sec);
     if (s->rec.sec.planet > 0.0f) {
          return FALSE;
     }
     get_planet(s,pln);
     newplanet(s,yt_text(s,Y0844,name),0.0f,(FLOAT)plr);
     for (k = 0 ; k < 3 ; k++) {
          r = rnd(s);
          p->prod[k] = smul(smul(r,rnd(s)),3000.0f);
     }
     p->forces = sint(sadd(smul(rnd(s),100.0f),1.0f));
     p->bank = smul(rnd(s),1000000.0f);
     put_planet(s,pln);
     get_sector(s,sec);
     s->rec.sec.planet = (FLOAT)pln;
     put_sector(s,sec);
     report(s,yt_text(s,Y0845,name));
     msg_short(s,1,plr,-2,yt_text(s,Y0846,strs((FLOAT)sec)));
     return TRUE;
}

/*--- the whole run ---------------------------------------------------------*/

static VOID
newday(                                /* old messages out, news changes     */
YTSES *s)
{
     FILE *fp;

     yt_utline(s,"");
     yt_utline(s,"Compressing Message Base's");
     msg_pack(s);
     fp = plat_open("YTNEWS.DAT",PLAT_RDWR);
     if (fp != NULL) {
          fclose(fp);
     }
     plat_kill("YTYNEWS.DAT");
     plat_rename("YTNEWS.DAT","YTYNEWS.DAT");
}

static VOID
hush(                                  /* output nobody wants to see         */
YTSES *s,
SHORT what,
SHORT num,
FLOAT secs,
const CHAR *text)
{
     (VOID)s;
     (VOID)what;
     (VOID)num;
     (VOID)secs;
     (VOID)text;
}

static VOID
scores(                                /* make the score file, show it       */
YTSES *s,
const CHAR *name)
{
     VOID (*show)(YTSES *s,SHORT what,SHORT num,FLOAT secs,const CHAR *text);
     YTFILE *fp;
     CHAR line[LINSIZ];

     yt_utline(s,"");
     yt_utline(s,"Generating Updated Scoreboard...");
     show = s->perform;
     s->perform = hush;
     yt_score(s,name);
     s->perform = show;
     fp = txt_open(strcmp(name,"NUL") == 0 ? "yttemp" : name);
     if (fp == NULL) {
          return;
     }
     while (!txt_eof(fp)) {
          txt_line(fp,line,sizeof(line));
          yt_utline(s,line);
     }
     txt_close(fp);
}

static VOID
settings(                              /* sizes and names from record 1      */
YTSES *s,
MAINT *m,
CHAR *score,
USHORT size)
{
     YTCFG *c;

     c = &s->rec.cfg;
     get_config(s);
     ytu_left(score,size,c->name,scint(c->scrlen));
     s->year = (LONG)c->year;
     s->plrend = (LONG)c->plrend;
     s->secend = (LONG)c->secend;
     s->prtend = (LONG)c->prtend;
     s->plnend = (LONG)c->plnend;
     s->xansec = (LONG)c->xansec;
     if (s->xansec == 0) {
          s->xansec = 85;
          c->xansec = 85.0f;
          put_config(s);
     }
     if (score[0] == '\0') {
          ytu_copy(score,size,"NUL");
     }
     m->nsec = s->secend - s->plrend;
     m->nprt = s->prtend - s->secend;
     m->npln = s->plnend - s->prtend;
}

VOID
ytmaint_delplr(                        /* delete one player                  */
YTSES *s,
LONG plr)
{
     MAINT *m;
     CHAR score[LINSIZ];

     m = (MAINT *)yt_alloc(sizeof(MAINT));
     if (m == NULL) {
          return;
     }
     settings(s,m,score,sizeof(score));
     if (plr >= 2 && plr <= s->plrend) {
          dropplr(s,m,plr);
     }
     yt_free(m);
}

VOID
ytmaint_run(
YTSES *s)
{
     MAINT *m;
     CHAR score[LINSIZ];
     FLOAT today,oldest,tax;
     LONG i;

     m = (MAINT *)yt_alloc(sizeof(MAINT));
     if (m == NULL) {
          yt_utline(s,"Not enough memory!");
          return;
     }
     yt_utseed(s);
     settings(s,m,score,sizeof(score));
     yt_daynm(s,&today,s->year);
     get_config(s);
     oldest = ssub(today,s->rec.cfg.deldays);
     if (s->rec.cfg.x11 == today) {
          yt_utline(s,"");
          yt_utline(s,"Maintenance not needed!");
     }
     yt_utline(s,"");
     yt_utline(s,"Yankee Trader Maintenance program");
     yt_utline(s,"        by Alan Davenport");
     yt_utline(s,"");
     yt_utline(s,"       " VERTXT);
     yt_utline(s,"");
     yt_utline(s,"This should be run once per day.");
     for (i = 1 ; i <= SAFESEC ; i++) {
          get_sector(s,i);
          s->rec.sec.mines = 0.0f;
          put_sector(s,i);
     }
     newday(s);
     news_add(s,yt_text(s,Y0847,yt_time(s),
          yt_date(s),VERTXT));
     if (!getmap(s,m)) {
          yt_utline(s,"Not enough memory!");
          yt_free(m);
          return;
     }
     yt_utline(s,"");
     yt_utline(s,"Loading players, deleting inactive players and subtracting "
          "cloak charge.");
     yt_utline(s,"");
     players(s,m,oldest);
     yt_utline(s,"");
     yt_utline(s,"Running port maintenance...");
     ports(s,m);
     yt_utline(s,"");
     yt_utline(s,"Running planet maintenance...");
     planets(s,m);
     yt_utline(s,"");
     yt_utline(s,"Moving The Wanderer (Planet #1)");
     wanderer(s,m);
     yt_utline(s,"");
     yt_utline(s,"Checking for Planet Xannor, create it if missing.");
     xannoron(s,m);
     yt_utline(s,"");
     yt_utline(s,"Processing the Xannor.....");
     yt_utline(s,"");
     xannor(s,m);
     tax = portax(s,m);
     yt_utline(s,"");
     yt_utline(s,"Mercenary Maintenance...");
     yt_utline(s,"");
     news_add(s,yt_msg(s,Y0848));
     yt_utline(s,"Checking for Mercenary Planet.. Rebuild if missing");
     mercbase(s,m);
     hiremercs(s,m,sint(sdiv(tax,10.0f)));
     deserters(s,m);
     for (i = m->nsec ; i > 0 ; i--) {
          mercmove(s,m,i);
     }
     yt_utline(s,"");
     yt_utline(s,"Running Super Planet Lottery");
     if (!lottery(s,m)) {
          yt_utline(s,"No one won a planet today.");
     }
     yt_daynm(s,&today,s->year);
     get_config(s);
     s->rec.cfg.x11 = today;
     put_config(s);
     scores(s,score);
     yt_free(m->warp);
     yt_free(m);
     yt_utline(s,"");
     yt_utline(s,"Daily Maintenance Completed OK");
}
