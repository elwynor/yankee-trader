/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTPORT.C - Ports, Earth, trading and port names.                       *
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

/* ---- Ports: trading, buying a port, Earth ------------------------------- */

VOID
yt_earthrep(                           /* price list of Earth                */
YTSES *s)
{
     yt_daynm(s,&s->day,s->year);
     get_port(s,1);
     s->lncnt = 0;
     s->fg = 3;
     yt_fmt(s,s->io,sizeof(s->io),Y0418,yt_date(s),yt_time(s));
     yt_paras(s,s->io);
     s->prtown = (LONG)s->rec.prt.owner;
     s->treas = s->rec.prt.treas;
     yt_owner(s);
     s->clkcst = 1000;
     s->dsccst = 250000.0f;
     s->price[1] = sint(ssub(500.0f,smul(s->salhld,500.0f)));
     s->price[2] = sint(ssub(100.0f,smul(s->salfig,100.0f)));
     s->aclcst = 500000.0f;
     s->gfcst = sint(smul(ssub(1.0f,s->salgrf),750.0f));
     s->shcst = sint(smul(ssub(1.0f,s->salshd),50.0f));
     s->spycst = 333000.0f;
     if (s->emenu == 0) {
          yt_clrsl(s,1);
     }
     else {
          yt_blank(s);
     }
     s->emenu = 1;
     yt_getme(s);
     yt_say(s,Y0419);
     yt_say(s,Y0420);
     yt_say(s,Y0419);
     yt_pad(s,22,Y0421);
     yt_pad(s,9,Y0422,strs((FLOAT)s->clkcst));
     yt_say(s,Y0423,strd(dint(s->credits / s->clkcst)));
     yt_pad(s,22,Y0424);
     yt_pad(s,9,Y0422,strs(s->price[1]));
     yt_say(s,Y0423,strd(dint(s->credits / s->price[1])));
     yt_pad(s,22,Y0425);
     yt_pad(s,9,Y0422,strs(s->price[2]));
     yt_say(s,Y0423,strd(dint(s->credits / s->price[2])));
     yt_pad(s,22,Y0426);
     yt_pad(s,9,Y0427);
     yt_say(s,Y0423,strd(dint(s->credits / 5.0)));
     yt_pad(s,22,Y0428);
     yt_pad(s,9,Y0422,strs(s->dsccst));
     yt_say(s,Y0423,strd(dint(s->credits / s->dsccst)));
     yt_pad(s,22,Y0429);
     yt_pad(s,9,Y0422,strs(s->aclcst));
     yt_say(s,Y0423,strd(dint(s->credits / s->aclcst)));
     yt_pad(s,22,Y0430);
     yt_pad(s,9,Y0422,strs(s->gfcst));
     yt_say(s,Y0423,strd(dint(s->credits / s->gfcst)));
     yt_pad(s,22,Y0431);
     yt_pad(s,9,Y0422,strs(s->shcst));
     yt_say(s,Y0423,strd(dint(s->credits / s->shcst)));
     yt_pad(s,22,Y0432);
     yt_pad(s,9,Y0422,strs(s->spycst));
     yt_say(s,Y0423,strd(dint(s->credits / s->spycst)));
     ytu_copy(s->io,sizeof(s->io),
          yt_msg(s,Y0774));
     yt_says(s,s->io);
}

VOID
yt_owner(                              /* who owns this port                 */
YTSES *s)
{
     CHAR ownlin[LINSIZ];

     ytu_copy(ownlin,sizeof(ownlin),yt_msg(s,Y0433));
     if (s->prtown != 0) {
          if (s->prtown > 1) {
               if (s->prtown == s->me) {
                    ytu_cat(ownlin,sizeof(ownlin),
                         yt_text(s,Y0434,strd(s->treas)));
               }
               else {
                    get_player(s,s->prtown);
                    ytu_copy(s->oname,sizeof(s->oname),recname(s));
                    ytu_cat(ownlin,sizeof(ownlin),s->oname);
               }
               yt_blank(s);
               yt_lines(s,ownlin);
          }
     }
}

VOID
yt_restock(                            /* bring a port up to date            */
YTSES *s)
{
     get_record(s,s->secrec);
     s->prtrec = (LONG)sadd(s->rec.sec.port,(FLOAT)s->secend);
     yt_daynm(s,&s->day,s->year);
     get_record(s,s->prtrec);
     s->amt[1] = s->rec.prt.stock[0];
     s->amt[2] = s->rec.prt.stock[1];
     s->amt[3] = s->rec.prt.stock[2];
     s->prod[1] = s->rec.prt.prod[0];
     s->prod[2] = s->rec.prt.prod[1];
     s->prod[3] = s->rec.prt.prod[2];
     s->pstat[1] = s->rec.prt.elas[0];
     s->pstat[2] = s->rec.prt.elas[1];
     s->pstat[3] = s->rec.prt.elas[2];
     s->treas = s->rec.prt.treas;
     s->prtown = (LONG)s->rec.prt.owner;
     s->atkfig = s->day;
     s->tmqty = sdiv(yt_timer(s),60.0f);
     s->day = sadd(ssub(s->day,s->rec.prt.day),
          sdiv(ssub(s->tmqty,s->rec.prt.time),1440.0f));
     if (s->day > 10.0f || s->day < 0.0f) {
          s->day = 10.0f;
     }
     for (s->i = 1 ; s->i <= 3 ; s->i++) {
          s->amt[IDX(s->i)] = s->amt[IDX(s->i)] +
               smul(s->prod[IDX(s->i)],s->day);
          if (s->amt[IDX(s->i)] / 10.0 > s->prod[IDX(s->i)]) {
               s->prod[IDX(s->i)] = dtos(s->amt[IDX(s->i)] / 10.0);
          }
          s->price[IDX(s->i)] = dtos(dint(s->baspri[IDX(s->i)]
               * (1.0 - s->pstat[IDX(s->i)] * s->amt[IDX(s->i)]
               / (s->prod[IDX(s->i)] * 1000.0)) + 0.5f));
          if (s->price[IDX(s->i)] < 1.0f) {
               s->price[IDX(s->i)] = 1.0f;
          }
     }
     s->rec.prt.day = s->atkfig;
     s->rec.prt.stock[0] = dtos(s->amt[1]);
     s->rec.prt.stock[1] = dtos(s->amt[2]);
     s->rec.prt.stock[2] = dtos(s->amt[3]);
     s->rec.prt.prod[0] = s->prod[1];
     s->rec.prt.prod[1] = s->prod[2];
     s->rec.prt.prod[2] = s->prod[3];
     s->rec.prt.time = s->tmqty;
     put_record(s,s->prtrec);
}

VOID
yt_portrep(                            /* port report                        */
YTSES *s)
{
     LONG ix;

     s->lncnt = 0;
     yt_owner(s);
     yt_getme(s);
     get_record(s,s->prtrec);
     yt_para(s,Y0435,recname(s),yt_date(s),yt_time(s));
     yt_para(s,Y0436);
     s->hi = 1;
     ytu_copy(s->io,sizeof(s->io),
          yt_msg(s,Y0775));
     yt_says(s,s->io);
     for (ix = 1 ; ix <= 3 ; ix++) {
          ytu_copy(s->io,sizeof(s->io),s->itname[IDX(ix)]);
          if (s->pstat[IDX(ix)] < 0.0f) {
               ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0437));
               s->fg = 3;
          }
          else {
               ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0438));
               s->fg = 2;
          }
          yt_puts(s,s->io);
          yt_rjust(s,12,strd(dint(s->amt[IDX(ix)])));
          yt_rjust(s,11,strd(s->hold[IDX(ix)]));
          yt_line(s,Y0439,strs(s->price[IDX(ix)]));
     }
     s->fg = 3;
}

SHORT
st_buy_ask(                            /* YT.BAS 731                         */
YTSES *s)
{
     yt_getme(s);
     get_record(s,s->secrec);
     s->prtrec = (LONG)s->rec.sec.port;
     if (s->prtrec == 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0440));
          yt_warns(s,s->io);
          return go(s,S_SEC_SHOW);
     }
     if (s->prtrec == 1) {
          s->prtcst = 1000000.0;
          s->prtrec += s->secend;
          yt_earthrep(s);
          ytu_copy(s->ws,sizeof(s->ws),yt_msg(s,Y0441));
     }
     else {
          yt_restock(s);
          yt_portrep(s);
          ytu_copy(s->ws,sizeof(s->ws),recname(s));
          s->prtcst = sadd(sint(sdiv(sadd(sadd(s->prod[1],s->prod[2]),
               s->prod[3]),10.0f)),1.0f);
     }
     if (s->prtown == s->me) {
          yt_fmt(s,s->io,sizeof(s->io),Y0442,s->first);
          yt_warns(s,s->io);
          return go(s,S_SEC_SHOW);
     }
     yt_fmt(s,s->io,sizeof(s->io),Y0443,strd(s->prtcst),strd(s->credits));
     yt_paras(s,s->io);
     if (s->prtcst > s->credits) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0444));
          yt_warns(s,s->io);
          return go(s,S_SEC_SHOW);
     }
     if (s->prtown != 0) {
          yt_owner(s);
          yt_blank(s);
          s->hi = 1;
          yt_say(s,Y0445,s->oname);
          yt_blank(s);
     }
     return yt_askyn(s,S_BUY_YN,Y0446);
}

SHORT
st_buy_yn(                             /* answer: YT.BAS 772                 */
YTSES *s)
{
     CHAR soldm[LINSIZ];

     if (strcmp(s->io,"Y") == 0) {
          yt_blank(s);
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0447));
          s->hi = 1;
          s->blink = 1;
          yt_says(s,s->io);
          get_record(s,s->prtrec);
          if (s->prtown != 0) {
               s->itcost = s->rec.prt.treas;
               yt_blank(s);
               s->hi = 1;
               yt_fmt(s,s->io,sizeof(s->io),Y0448,s->oname);
               yt_says(s,s->io);
               get_player(s,s->prtown);
               s->rec.plr.credits = dtos((DOUBLE)s->itcost
                    + s->rec.plr.credits + s->prtcst);
               s->rec.plr.ports = ssub(s->rec.plr.ports,1.0f);
               put_player(s,s->prtown);
               yt_fmt(s,soldm,sizeof(soldm),Y0449,s->alias,s->ws,
                    strs((FLOAT)s->cursec),strd(s->prtcst));
               msg_add(s,s->prtown,-2,soldm);
               get_record(s,s->prtrec);
          }
          if (s->prtrec - s->secend > 1) {
               s->ret_prtnam = S_BUY_DONE;
               return go(s,S_NAM_START);
          }
          return go(s,S_BUY_DONE);
     }
     else {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0776));
          yt_warns(s,s->io);
     }
     return go(s,S_SEC_SHOW);
}

SHORT
st_buy_done(                           /* YT.BAS 794                         */
YTSES *s)
{
     get_record(s,s->prtrec);
     s->rec.prt.owner = (FLOAT)s->me;
     s->rec.prt.treas = 0.0f;
     put_record(s,s->prtrec);
     yt_getme(s);
     s->rec.plr.credits = dtos(s->credits - s->prtcst);
     s->rec.plr.ports = sadd(s->rec.plr.ports,1.0f);
     put_player(s,s->me);
     yt_para(s,Y0450,s->first);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0451));
     yt_says(s,s->io);
     return go(s,S_SEC_SHOW);
}

SHORT
st_prt_coll(                           /* YT.BAS 812                         */
YTSES *s)
{
     yt_prtcr(s,1);
     return go(s,S_SEC_SHOW);
}

SHORT
st_prt_name(                           /* YT.BAS 855                         */
YTSES *s)
{
     yt_getme(s);
     get_record(s,s->secrec);
     s->prtrec = (LONG)s->rec.sec.port;
     if (s->prtrec == 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0440));
          yt_warns(s,s->io);
          return go(s,S_SEC_SHOW);
     }
     s->prtrec += s->secend;
     get_record(s,s->prtrec);
     if (s->rec.prt.owner != s->me) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0452));
          yt_warns(s,s->io);
          return go(s,S_SEC_SHOW);
     }
     if (s->prtrec - s->secend == 1) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0453));
          yt_warns(s,s->io);
          return go(s,S_SEC_SHOW);
     }
     ytu_copy(s->ws,sizeof(s->ws),recname(s));
     s->ret_prtnam = S_SEC_SHOW;
     return go(s,S_NAM_START);
}

SHORT
st_doc_start(                          /* YT.BAS 1946                        */
YTSES *s)
{
     LONG prtnum;

     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0454));
     yt_says(s,s->io);
     s->fg = 3;
     yt_chkturn(s);
     if (s->flag != 0) {
          return go(s,S_SEC_ENTER);
     }
     get_record(s,s->secrec);
     prtnum = (LONG)s->rec.sec.port;
     s->prtrec = prtnum + s->secend;
     if (prtnum == 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0440));
          yt_warns(s,s->io);
          return go(s,S_SEC_ENTER);
     }
     if (s->busy != NULL && s->busy(s,YT_BUSY_PORT,prtnum)) {
          yt_warn(s,Y0742);
          return go(s,S_CMD_ASK);
     }
     yt_blank(s);
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0455));
     yt_prompts(s,s->io);
     s->ret_usetn = S_DOC_MINED;
     return go(s,S_USE_TURN);
}

SHORT
st_doc_mined(                          /* YT.BAS 1962                        */
YTSES *s)
{
     get_record(s,s->prtrec);
     if (s->cursec == 1) {
          return go(s,S_EAR_ASK);
     }
     yt_restock(s);
     yt_portrep(s);
     s->traded = 0.0;
     s->i = 1;
     return go(s,S_DOC_SELL);
}

SHORT
st_doc_sell(                           /* YT.BAS 1968                        */
YTSES *s)
{
     if (s->i > 3) {
          return go(s,S_DOC_SOLD);
     }
     if (s->pstat[IDX(s->i)] < 0.0f) {
          s->ret_trade = S_DOC_NSELL;
          return go(s,S_TRA_START);
     }
     return go(s,S_DOC_NSELL);
}

SHORT
st_doc_sold(                           /* YT.BAS 1968                        */
YTSES *s)
{
     s->i = 1;
     return go(s,S_DOC_BUY);
}

SHORT
st_doc_nsell(                          /* YT.BAS 1968                        */
YTSES *s)
{
     s->i++;
     return go(s,S_DOC_SELL);
}

SHORT
st_doc_buy(                            /* YT.BAS 1971                        */
YTSES *s)
{
     if (s->i > 3) {
          return go(s,S_DOC_END);
     }
     if (s->pstat[IDX(s->i)] > 0.0f) {
          s->ret_trade = S_DOC_NBUY;
          return go(s,S_TRA_START);
     }
     return go(s,S_DOC_NBUY);
}

SHORT
st_doc_end(                            /* YT.BAS 1971                        */
YTSES *s)
{
     if (s->traded == 0.0) {
          s->fg = 6;
          yt_fmt(s,s->io,sizeof(s->io),Y0456,s->first);
          yt_warns(s,s->io);
     }
     yt_getme(s);
     yt_fmt(s,s->io,sizeof(s->io),Y0457,strd(s->credits),
          strd(s->hold[0] - s->hold[1] - s->hold[2] - s->hold[3]));
     yt_paras(s,s->io);
     return go(s,S_SEC_ENTER);
}

SHORT
st_doc_nbuy(                           /* YT.BAS 1971                        */
YTSES *s)
{
     s->i++;
     return go(s,S_DOC_BUY);
}

SHORT
st_ear_ask(                            /* YT.BAS 2111                        */
YTSES *s)
{
     yt_earthrep(s);
     yt_para(s,Y0458);
     yt_blank(s);
     yt_prompt(s,Y0459,strd(s->credits));
     return yt_ask(s,S_EAR_ITEM);
}

SHORT
st_ear_item(                           /* line typed: YT.BAS 2117            */
YTSES *s)
{
     if (s->io[0] == '\0') {
          return go(s,S_EAR_ASK);
     }
     s->num = dtos(ytu_val(lefts(s->io,1)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     switch ((SHORT)s->num) {
     case 1:
          return go(s,S_CLK_ASK);
     case 2:
          return go(s,S_HLD_ASK);
     case 3:
          return go(s,S_FIG_ASK);
     case 4:
          return go(s,S_LOT_START);
     case 5:
          return go(s,S_EAR_SCAN);
     case 6:
          return go(s,S_ACL_ASK);
     case 7:
          return go(s,S_GFO_ASK);
     case 8:
          return go(s,S_SHD_ASK);
     case 9:
          return go(s,S_SPY_ASK);
     }
     if (strcmp(s->io,"S") == 0) {
          s->flag = 1;
          yt_sensr(s,s->warp,&s->flag,s->fownam);
          yt_pause(s,9.0f);
          return go(s,S_EAR_ASK);
     }
     if (strcmp(s->io,"I") == 0) {
          yt_infos(s);
          yt_pause(s,9.0f);
          return go(s,S_EAR_ASK);
     }
     s->emenu = 0;
     switch ((SHORT)ytu_instr(1,"LM0C",s->io)) {
     case 1:
          return go(s,S_LND_START);
     case 2:
          return go(s,S_MOV_SHOW);
     case 3:
          return go(s,S_SEC_ENTER);
     case 4:
          return go(s,S_COM_START);
     }
     yt_warn(s,Y0460);
     return go(s,S_EAR_ASK);
}

SHORT
st_hld_ask(                            /* YT.BAS 2137                        */
YTSES *s)
{
     get_player(s,s->me);
     yt_blank(s);
     if (s->rec.plr.holds >= s->maxhld) {
          yt_warn(s,Y0461);
          return go(s,S_EAR_ASK);
     }
     yt_para(s,Y0462,strs(ssub((FLOAT)s->maxhld,s->rec.plr.holds)));
     s->itcost = dtos(dint(s->credits / s->price[1]));
     yt_prompt(s,Y0463);
     return yt_ask(s,S_HLD_COUNT);
}

SHORT
st_hld_count(                          /* number typed: YT.BAS 2148          */
YTSES *s)
{
     get_player(s,s->me);
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f) {
          return go(s,S_EAR_ASK);
     }
     if (s->num > s->itcost) {
          return go(s,S_EAR_BROKE);
     }
     if (sadd(s->rec.plr.holds,s->num) > s->maxhld) {
          yt_warn(s,Y0464);
          return go(s,S_EAR_ASK);
     }
     s->rec.plr.holds = sadd(s->rec.plr.holds,s->num);
     s->itcost = smul(s->price[1],s->num);
     return go(s,S_EAR_MINES);
}

SHORT
st_fig_ask(                            /* YT.BAS 2160                        */
YTSES *s)
{
     yt_blank(s);
     s->itcost = dtos(dint(s->credits / s->price[2]));
     yt_prompt(s,Y0465);
     return yt_ask(s,S_FIG_COUNT);
}

SHORT
st_fig_count(                          /* number typed: YT.BAS 2164          */
YTSES *s)
{
     get_player(s,s->me);
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f) {
          return go(s,S_EAR_ASK);
     }
     if (s->num > s->itcost) {
          return go(s,S_EAR_BROKE);
     }
     s->rec.plr.figs = sadd(s->rec.plr.figs,s->num);
     s->itcost = smul(s->price[2],s->num);
     return go(s,S_EAR_MINES);
}

SHORT
st_lot_start(                          /* YT.BAS 2171                        */
YTSES *s)
{
     yt_getme(s);
     s->itcost = 0.0f;
     if (s->credits < 5.0) {
          yt_warn(s,Y0466);
          return go(s,S_EAR_MISSL);
     }
     yt_gambl(s,&s->flag);
     if (s->flag != 0) {
          return go(s,S_EAR_MISSL);
     }
     yt_clrsl(s,0);
     s->fg = 1;
     s->hi = 1;
     yt_say(s,Y0467);
     return go(s,S_LOT_ASK);
}

SHORT
st_lot_ask(                            /* YT.BAS 2186                        */
YTSES *s)
{
     yt_blank(s);
     s->hi = 1;
     s->fg = 2;
     yt_prompt(s,Y0468);
     return yt_ask(s,S_LOT_NUM);
}

SHORT
st_lot_num(                            /* line typed: YT.BAS 2191            */
YTSES *s)
{
     yt_lotto(s,s->io,s->me,&s->flag);
     if (s->flag != 0) {
          return go(s,S_LOT_ASK);
     }
     s->itcost = 5.0f;
     return go(s,S_EAR_MISSL);
}

SHORT
st_ear_missl(                          /* YT.BAS 2195                        */
YTSES *s)
{
     yt_pause(s,3.0f);
     return go(s,S_EAR_MINES);
}

SHORT
st_clk_ask(                            /* YT.BAS 2197                        */
YTSES *s)
{
     yt_blank(s);
     s->tempa = sint(smul(s->cloak,100.0f));
     yt_say(s,Y0469,strs(ssub(100.0f,s->tempa)));
     if (smul(ssub(100.0f,s->tempa),(FLOAT)s->clkcst) > s->credits) {
          s->tempc = dtos(dint(s->credits / s->clkcst));
     }
     else {
          s->tempc = ssub(100.0f,s->tempa);
     }
     yt_prompt(s,Y0470,strs(ssub(100.0f,s->tempa)),strs(s->tempc));
     return yt_ask(s,S_CLK_COUNT);
}

SHORT
st_clk_count(                          /* number typed: YT.BAS 2204          */
YTSES *s)
{
     get_player(s,s->me);
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->io[0] == '\0') {
          s->num = s->tempc;
     }
     if (s->num < 1.0f) {
          return go(s,S_EAR_ASK);
     }
     if (sadd(s->num,s->tempa) > 100.0f) {
          yt_warn(s,Y0471);
          return go(s,S_CLK_ASK);
     }
     if (smul(s->num,(FLOAT)s->clkcst) > s->credits) {
          return go(s,S_EAR_BROKE);
     }
     s->itcost = smul((FLOAT)s->clkcst,s->num);
     s->tempa = sint(sadd(s->tempa,s->num));
     s->rec.plr.cloak = sdiv(s->tempa,100.0f);
     return go(s,S_EAR_MINES);
}

SHORT
st_ear_scan(                           /* YT.BAS 2218                        */
YTSES *s)
{
     get_player(s,s->me);
     s->itcost = dtos(dint(s->credits / s->dsccst));
     if (s->scanner != 0.0f) {
          yt_warn(s,Y0472);
          return go(s,S_EAR_ASK);
     }
     if (sint(s->itcost) < 1.0f) {
          yt_warn(s,Y0473);
          return go(s,S_EAR_ASK);
     }
     s->itcost = s->dsccst;
     s->rec.plr.scanner = -1.0f;
     yt_blank(s);
     s->hi = 1;
     yt_say(s,Y0474);
     return go(s,S_EAR_MINES);
}

SHORT
st_acl_ask(                            /* YT.BAS 2237                        */
YTSES *s)
{
     yt_blank(s);
     if (s->aclcst > s->credits) {
          return go(s,S_EAR_BROKE);
     }
     return yt_askyn(s,S_ACL_YN,Y0475);
}

SHORT
st_acl_yn(                             /* answer: YT.BAS 2241                */
YTSES *s)
{
     if (strcmp(s->io,"Y") == 0) {
          yt_blank(s);
          yt_unclk(s,s->aclcst);
          s->nocloak = TRUE;
          yt_blank(s);
          yt_prompt(s,Y0476);
          return yt_ask(s,S_ACL_ENTER);
     }
     return go(s,S_EAR_ASK);
}

SHORT
st_acl_enter(                          /* line typed: YT.BAS 2249            */
YTSES *s)
{
     return go(s,S_EAR_ASK);
}

SHORT
st_gfo_ask(                            /* YT.BAS 2252                        */
YTSES *s)
{
     yt_blank(s);
     s->itcost = dtos(dint(s->credits / s->gfcst));
     yt_prompt(s,Y0477);
     return yt_ask(s,S_GFO_COUNT);
}

SHORT
st_gfo_count(                          /* number typed: YT.BAS 2257          */
YTSES *s)
{
     get_player(s,s->me);
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f) {
          return go(s,S_EAR_ASK);
     }
     if (s->num > s->itcost) {
          return go(s,S_EAR_BROKE);
     }
     s->itcost = smul(s->gfcst,s->num);
     s->rec.plr.forces = sint(sadd(s->rec.plr.forces,s->num));
     return go(s,S_EAR_MINES);
}

SHORT
st_shd_ask(                            /* YT.BAS 2264                        */
YTSES *s)
{
     yt_blank(s);
     s->itcost = dtos(dint(s->credits / s->shcst));
     yt_prompt(s,Y0478);
     return yt_ask(s,S_SHD_COUNT);
}

SHORT
st_shd_count(                          /* number typed: YT.BAS 2269          */
YTSES *s)
{
     get_player(s,s->me);
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f) {
          return go(s,S_EAR_ASK);
     }
     if (s->num > s->itcost) {
          return go(s,S_EAR_BROKE);
     }
     s->itcost = smul(s->shcst,s->num);
     s->rec.plr.shields = sint(sadd(s->rec.plr.shields,s->num));
     return go(s,S_EAR_MINES);
}

SHORT
st_spy_ask(                            /* YT.BAS 2276                        */
YTSES *s)
{
     yt_blank(s);
     s->itcost = dtos(dint(s->credits / s->spycst));
     s->ws[0] = '\0';
     if (s->spies != 0) {
          s->hi = 1;
          ytu_copy(s->ws,sizeof(s->ws),yt_msg(s,Y0479));
          yt_say(s,Y0480,strs((FLOAT)s->spies));
     }
     yt_prompt(s,Y0481,s->ws);
     return yt_ask(s,S_SPY_COUNT);
}

SHORT
st_spy_count(                          /* number typed: YT.BAS 2288          */
YTSES *s)
{
     s->num = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->num < 1.0f) {
          return go(s,S_EAR_ASK);
     }
     if (s->num > s->itcost) {
          return go(s,S_EAR_BROKE);
     }
     if (sadd(s->num,(FLOAT)s->spies) > 3.0f) {
          yt_warn(s,Y0482);
          return go(s,S_SPY_ASK);
     }
     s->itcost = smul(s->spycst,s->num);
     yt_blank(s);
     s->j = 1;
     return go(s,S_SPY_LOOP);
}

SHORT
st_spy_loop(                           /* YT.BAS 2299                        */
YTSES *s)
{
     if (s->j > s->num) {
          return go(s,S_SPY_END);
     }
     s->tempc = 0.0f;
     return go(s,S_SPY_WHERE);
}

SHORT
st_spy_end(                            /* YT.BAS 2299                        */
YTSES *s)
{
     s->spies = (LONG)sadd((FLOAT)s->spies,s->num);
     yt_shospy(s);
     yt_blank(s);
     yt_anyky(s);
     return go(s,S_EAR_MINES);
}

SHORT
st_spy_where(                          /* YT.BAS 2301                        */
YTSES *s)
{
     if (!(s->tempc == 0.0f)) {
          return go(s,S_SPY_PUT);
     }
     yt_prompt(s,Y0483,strs((FLOAT)(s->j + s->spies)));
     return yt_ask(s,S_SPY_SECT);
}

SHORT
st_spy_put(                            /* YT.BAS 2301                        */
YTSES *s)
{
     s->spy[IDX(s->j + s->spies)][0] = scint(s->tempc);
     return go(s,S_SPY_NEXT);
}

SHORT
st_spy_sect(                           /* number typed: YT.BAS 2304          */
YTSES *s)
{
     s->tempc = dtos(dint(ytu_val(s->io)));
     if (yterr != 0) {
          return yt_trap(s);
     }
     if (s->tempc < 1.0f || s->tempc > s->secend - s->plrend) {
          s->tempc = 0.0f;
     }
     return go(s,S_SPY_WHERE);
}

SHORT
st_spy_next(                           /* YT.BAS 2299                        */
YTSES *s)
{
     s->j++;
     return go(s,S_SPY_LOOP);
}

SHORT
st_ear_mines(                          /* YT.BAS 2314                        */
YTSES *s)
{
     put_player(s,s->me);
     yt_addcr(s,-s->itcost);
     if (s->prtown != 0) {
          if (s->prtown == s->me) {
               s->itcost = sint(smul(s->itcost,0.01f));
          }
          get_record(s,s->prtrec);
          s->rec.prt.treas = sadd(s->rec.prt.treas,s->itcost);
          put_record(s,s->prtrec);
     }
     return go(s,S_EAR_ASK);
}

SHORT
st_ear_broke(                          /* YT.BAS 2324                        */
YTSES *s)
{
     yt_warn(s,Y0484);
     return go(s,S_EAR_ASK);
}

SHORT
st_tra_start(                          /* YT.BAS 2328                        */
YTSES *s)
{
     CHAR verb[LINSIZ];

     yt_getme(s);
     s->empty = dtos(s->hold[0] - s->hold[1] - s->hold[2] - s->hold[3]);
     if (sint(s->pstat[IDX(s->i)]) > 0.0f) {
          ytu_copy(s->buysel,sizeof(s->buysel),yt_msg(s,Y0777));
          ytu_copy(verb,sizeof(verb),yt_msg(s,Y0485));
          s->tempb = -1.0f;
     }
     else {
          ytu_copy(s->buysel,sizeof(s->buysel),yt_msg(s,Y0485));
          ytu_copy(verb,sizeof(verb),yt_msg(s,Y0777));
          s->tempb = 0.0f;
     }
     if (s->tempb != 0.0f) {
          s->tmqty = s->empty;
          if (s->tmqty > dint(s->amt[IDX(s->i)])) {
               s->tmqty = dtos(dint(s->amt[IDX(s->i)]));
          }
          if (sint(smul(s->price[IDX(s->i)],s->tmqty)) > s->credits) {
               s->tmqty = dtos(dint(s->credits / s->price[IDX(s->i)]));
          }
     }
     if (s->tempb == 0.0f) {
          s->tmqty = dtos(dint(s->amt[IDX(s->i)]));
          if (s->tmqty > dint(s->hold[IDX(s->i)])) {
               s->tmqty = dtos(dint(s->hold[IDX(s->i)]));
          }
     }
     if (s->tmqty == 0.0f) {
          return go(s,s->ret_trade);
     }
     yt_para(s,Y0457,strd(s->credits),strs(s->empty));
     yt_para(s,Y0486,verb,strd(dint(s->amt[IDX(s->i)])),
          strd(s->hold[IDX(s->i)]));
     return go(s,S_TRA_ASK);
}

SHORT
st_tra_ask(                            /* YT.BAS 2353                        */
YTSES *s)
{
     s->traded = 1.0;
     ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0487));
     if (s->i == 1) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0778));
     }
     else if (s->i == 2) {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0488));
     }
     else {
          ytu_cat(s->io,sizeof(s->io),yt_msg(s,Y0489));
     }
     yt_prompt(s,Y0490,s->io,s->buysel,strs(s->tmqty));
     return yt_ask(s,S_TRA_COUNT);
}

SHORT
st_tra_count(                          /* line typed: YT.BAS 2364            */
YTSES *s)
{
     if (ytu_len(s->io) > 4) {
          return go(s,S_TRA_ASK);
     }
     if (s->io[0] == '\0') {
          s->trqty = s->tmqty;
     }
     else {
          s->trqty = dtos(dint(ytu_val(s->io)));
          if (yterr != 0) {
               return yt_trap(s);
          }
     }
     if (s->trqty < 1.0f) {
          return go(s,s->ret_trade);
     }
     if (s->trqty > s->amt[IDX(s->i)]) {
          if (s->tempb != 0.0f) {
               ytu_copy(s->phrase,sizeof(s->phrase),yt_msg(s,Y0491));
          }
          else {
               ytu_copy(s->phrase,sizeof(s->phrase),yt_msg(s,Y0492));
          }
          yt_fmt(s,s->io,sizeof(s->io),Y0493,s->phrase);
          yt_warns(s,s->io);
          return go(s,s->ret_trade);
     }
     if (s->trqty > s->empty && s->tempb != 0.0f) {
          yt_warn(s,Y0494);
          yt_blank(s);
          return go(s,S_TRA_ASK);
     }
     if (s->trqty > s->tmqty) {
          if (s->tempb != 0.0f) {
               ytu_copy(s->phrase,sizeof(s->phrase),yt_msg(s,Y0495));
          }
          else {
               ytu_copy(s->phrase,sizeof(s->phrase),yt_msg(s,Y0491));
          }
          yt_fmt(s,s->io,sizeof(s->io),Y0496,s->phrase);
          yt_warns(s,s->io);
          return go(s,s->ret_trade);
     }
     if (s->trqty > dint(s->amt[IDX(s->i)]) && s->tempb != 0.0f) {
          yt_say(s,Y0497);
          return go(s,S_TRA_ASK);
     }
     if (s->tempb == 0.0f && s->trqty > dint(s->amt[IDX(s->i)])) {
          yt_warn(s,Y0498);
          return go(s,S_TRA_ASK);
     }
     if (s->tempb == 0.0f && s->trqty > s->hold[IDX(s->i)]) {
          yt_warn(s,Y0499);
          return go(s,S_TRA_ASK);
     }
     yt_say(s,Y0500,strs(s->trqty));
     if (s->tempb != 0.0f) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0501));
     }
     else {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0502));
     }
     s->trcred = sint(sadd(smul(s->price[IDX(s->i)],s->trqty),0.5f));
     yt_para(s,Y0503,s->io,strs(s->trcred));
     return yt_askyn(s,S_TRA_YN,Y0504);
}

SHORT
st_tra_yn(                             /* answer: YT.BAS 2420                */
YTSES *s)
{
     FLOAT crchg;

     if (strcmp(s->io,"N") == 0) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0505));
          yt_says(s,s->io);
          return go(s,s->ret_trade);
     }
     if (s->tempb == 0.0f) {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0506));
          yt_says(s,s->io);
     }
     else {
          ytu_copy(s->io,sizeof(s->io),yt_msg(s,Y0507));
          yt_says(s,s->io);
          if (s->prtown != 0) {
               if (s->prtown == s->me) {
                    s->tempa = sint(smul(s->trcred,0.01f));
               }
               else {
                    s->tempa = s->trcred;
               }
               get_record(s,s->prtrec);
               s->rec.prt.treas = sadd(s->rec.prt.treas,s->tempa);
               put_record(s,s->prtrec);
          }
     }
     s->pathsc = ssgn(s->pstat[IDX(s->i)]);
     crchg = -smul((FLOAT)s->pathsc,s->trcred);
     yt_addcr(s,crchg);
     yt_getme(s);
     s->hold[IDX(s->i)] = s->hold[IDX(s->i)] + smul((FLOAT)s->pathsc,s->trqty);
     s->rec.plr.ore = dtos(s->hold[1]);
     s->rec.plr.org = dtos(s->hold[2]);
     s->rec.plr.equ = dtos(s->hold[3]);
     put_player(s,s->me);
     get_record(s,s->prtrec);
     if (s->i == 1) {
          s->rec.prt.stock[0] = dtos(s->amt[1] - s->trqty);
     }
     else if (s->i == 2) {
          s->rec.prt.stock[1] = dtos(s->amt[2] - s->trqty);
     }
     else {
          s->rec.prt.stock[2] = dtos(s->amt[3] - s->trqty);
     }
     put_record(s,s->prtrec);
     return go(s,s->ret_trade);
}

SHORT
st_nam_start(                          /* YT.BAS 3196                        */
YTSES *s)
{
     s->oname[0] = '\0';
     return go(s,S_NAM_ASK);
}

SHORT
st_nam_ask(                            /* YT.BAS 3198                        */
YTSES *s)
{
     if (!(s->oname[0] == '\0')) {
          return go(s,S_NAM_SAVE);
     }
     yt_para(s,Y0508,s->ws);
     yt_para(s,Y0509);
     yt_para(s,Y0510);
     yt_prompt(s,Y0511);
     return yt_ask(s,S_NAM_NAME);
}

SHORT
st_nam_save(                           /* YT.BAS 3198                        */
YTSES *s)
{
     return go(s,s->ret_prtnam);
}

SHORT
st_nam_name(                           /* line typed: YT.BAS 3207            */
YTSES *s)
{
     ytu_trims(s->io);
     ytu_copy(s->io,sizeof(s->io),lefts(s->io,41));
     ytu_copy(s->oname,sizeof(s->oname),s->io);
     if (s->io[0] == '\0') {
          ytu_copy(s->oname,sizeof(s->oname),s->ws);
     }
     if (s->oname[0] != '\0') {
          yt_blank(s);
          return yt_askyn(s,S_NAM_YN,Y0512,s->oname);
     }
     return go(s,S_NAM_RETRY);
}

SHORT
st_nam_yn(                             /* answer: YT.BAS 3215                */
YTSES *s)
{
     get_record(s,s->prtrec);
     if (strcmp(s->io,"Y") == 0) {
          rec_setname(s,s->oname);
          s->rec.prt.namlen = (FLOAT)ytu_len(s->oname);
          put_record(s,s->prtrec);
          return go(s,s->ret_prtnam);
     }
     return go(s,S_NAM_RETRY);
}

SHORT
st_nam_retry(                          /* YT.BAS 3212                        */
YTSES *s)
{
     s->oname[0] = '\0';
     return go(s,S_NAM_ASK);
}

/* ---- Port names, and giving all ports new ones -------------------------- */

/* Port names are made of two to four of these.  Pieces of five letters or   */
/* more start a new word.                                                    */

static const CHAR * const piece[] = {
     "ing","bat","ton","son","tha","cut","ed","stro","a","e","i","o","u","y",
     "ook","eek","unt","or","ar","er","ma","ba","ra","oi","wer","war","cut",
     "rut","mud","cad","cud","cod","er","wo","ang","ong","thro","thru",
     "thra","ou","ca","ba","ra","ta","org","orp","ick","ock","ack","dow",
     "dog","ann","al","ind","moo","boo","zoo","too","who","town","ville",
     "burg","uck","aan","ton","tan","tor","og","den","dan","don","in","on",
     "an","ly","jo","do","flat","ban","ash","ent","bol","ish","bom","tion",
     "ound","ace","ode","bra","ive","rid","upt","ant","ted","flam","dul",
     "ism","ture","ock","uzzy","asm","liv","gog","sau","au","ness","oot",
     "scro","the","erm","ium","tri","out","oint","nom","mer","erk","our",
     "fem","ale","dis","dix","cem","cha","zy","vis","oast","oad","pred",
     "pes","non","met","tin","hop","gy","gam","xan","ex","croo","clea","bro",
     "crim","nud","mas","hy","her","him","ex","won","for","maar","tun","nut",
     "mad","dam","god","rod","wag","hut","mat","sum","mus","tor","rot","bug",
     "dell","bag","fag","gag","rag","sum","rat","tar","umb","mix","max",
     "der","red","mur","rum","hot","cut","ute","man","bot","star","port",
     "net","pla","ship","ore","equ","org","oat","ote","oll","all","ill",
     "ear","bro","rom","bre","bri","xig","sox","six","sex","sax","sux","pi",
     "qui","quo","qua","que","pop","bop","flo","fla","fle","ele","tron","ic",
     "mon","tor","spea","ker","raid","ship","box","ette","lan","der","cal",
     "car","pet","org","flop","flap","flip","ink","wow","mis","sile","plas",
     "ma","bolt","gun","bang","shield","cloak","anti","glen","ade","fern",
     "wood","tree","pond","lake","river","sky","red","blue","white","green",
     "pink","bi","orange","yellow","slow","fast","half","big","small","tiny",
     "purple","main","sub","trac","mini","wiz","ard","demon","rock","metal",
     "hull","full","stic","stat","ic","fere","inter","space","dock","ice",
     "one","two","three","four","five","six","seven","eight","nine","ten",
     "eleven","twelve","new","thirteen","teen","boat","end","good","cove",
     "hole","reef","bad","light","dark","little","old","mono","stereo",
     "quad","triple","single","worm","snake","le","sion","ion","cannon","if",
     "she","he","double","reactor","turbo","lift","proton","torpedo","warp",
     "drive","hope","fear","happy","cat","unit","computer","central",
     "serial","parallel","door","hatch","shoot","fire","pan","tube",
     "display","key","board","mouse","trak","ball","trade","sell","buy",
     "lost","last","word","work","up","down","out","throu","under","over",
     "left","right","dead","live","forsaken","place","lonely","yes","silver",
     "gold","credit","rich","poor","king","prince","princess","darth",
     "vader","walker","toad","frog","turtle","lion","moose","breath","body",
     "soul","cry","love","smile","klick","black","suck","sock","sick","sack",
     "coal","nuclear","oil","water","oxygen","less","void","empty","vacume",
     "moon","asteroid","planet","ring","nova","super","event","horizon",
     "broken","fix","repair","no","dino","saur","rex","park","jeep","truck",
     "robot","droid","castle","wolf","lamb","chop","burger","roll","bun",
     "pickle","radiation","danger","safe","bar","drink","farm","factory",
     "food","eat","kill","kiss","kick","push","pull","button","lever",
     "awful","wonderful","many","few","men","women","boy","girl","kid","son",
     "wife","daughter","husband","tire","rim","cap","hub","trunk","hood",
     "wind","rain","snow","thunder","twist","earth","volcano","ocean","sea",
     "world","marine","lick","bite","ping","pong","joy","stick","crew",
     "worth","thing","life","death","shot","run","away","sleep","wake",
     "shore","leave","land","piss","beer","wine","whiskey","card","house",
     "pool","table","pin","screw","pay","mega","kilo","micro","brain","giga",
     "tetra","radio","beam","tune","antenna","dish","luck","alien","xannor",
     "merc","sale","price","quarter","maxi","top","bottom","center","fail",
     "try","smell","virus","trojan","horse","modem","game","room","boss",
     "captain","mutiny","officer","science","vid","mine","boom","able",
     "great","blood","nose","eyes","hand","foot","feet","mouth","teeth",
     "bone","cave","elec","finger","open","close","stuck","hate","sink",
     "pipe","drain","watt","circuit","queen","chip","wire","power","torus",
     "rotate","binary","crap","puke","spit","look","that","this","short",
     "cheap","free","bird","chicken","ranch","clear","wave","ride","bow",
     "stern","aft","fore","more","data","bit","byte","disk","mother",
     "father","brother","sister","wall","floor","window","shut","gram",
     "ounce","pound","ton","mile","inch","yard","meter","centi","milli",
     "fusion","fission","sniff","ugly","pretty","nice","rotten","muddy",
     "sandy","flower","pot","thorn","leaf","sexy","talk","trans","nude",
     "naked","lick","strip","strap","bare","bear","deer","dear","holo",
     "deck","bridge","butt","hip","plant","sword","knife","armor","murder",
     "rape","pilliage","burn","rob","give","take","show","extra","buck",
     "proof","shake","fries","illegal","widow","maker","ass","quick","sand",
     "some","laser","freak","tooth","nail","hook","crook","pirate","hyper",
     "grass","sun","fish","breed","dick","slit","bush","greed","insect",
     "beast","cook","arm","leg","knee","elbow","ceti","alpha","beta","omega",
     "burbon","vodka","scotch","corn","wheat","grain","alcohol","drunk",
     "stoned","joint","bong","smoke","year","day","week","time","century",
     "millenium","hour","minute","second","first","third","engine","impulse",
     "thrust","money","platinum","iron","lead","titanium","uranium","steel",
     "plastic","glass","meteor","comet","card","dice","poker","gamble",
     "slot","machine","cool","cold","hot","warm","frozen","liquid","gas",
     "matter","crimsom","blush","scarlet","dwarf","monster","burning",
     "giant","puppy","puss","kitten","dragon","lizard","snag","snatch",
     "grab","grub","fly","crash","disease","plague","revolt","civil","rest",
     "fuel","energy","motor","servo","control","panel","fever","neutron",
     "electron","storm","acid","base","melt","freeze","thaw","glad","wreck",
     "apple","birth","death","kong","blank","draw","burp","fart","belch",
     "itch","scratch","jump","hop","wiggle","angry","lash","large","huge",
     "egg","couch","potatoe","boron","misty","stupid","smart","genious",
     "baron","lord","mess","baggage","plane","air","hammer","wrench","dream",
     "saw","drill","dill","pad","shirt","shoes","pants","dress","blouse",
     "hat","panties","shorts","sad","jock","rub","code","cube","square",
     "pyramid","rectangle","circle","cover","bull","cow","udder","whip",
     "chain","kinky","pie","cake","aqua","island","doctor","nurse","ruin",
     "heal","heel","toe","slave","destiny","breast","limb","equal","penny",
     "share","shore","sure","tour","stare","fare","ware","hair","skin",
     "monkey","gorilla","camel","kangeroo","alligator","crocodile","tear",
     "swamp","mire","bog","tractor","lightning"
};

#define NPIECES ((SHORT)(sizeof(piece) / sizeof(piece[0])))

static VOID
capital(                               /* first letter to upper case         */
CHAR *text)
{
     text[0] = (CHAR)(text[0] & 0xDF);
}

VOID
yt_portname(                           /* make up a name                     */
YTSES *s,
CHAR *dst,
USHORT size)
{
     CHAR work[LINSIZ];
     CHAR word[24];
     SHORT i,n;

     work[0] = '\0';
     n = (SHORT)((SHORT)sint(smul(smul(rnd(s),rnd(s)),3.0f)) + 2);
     for (i = 0 ; i < n ; i++) {
          ytu_copy(word,sizeof(word),
               piece[(SHORT)sint(smul(rnd(s),(FLOAT)NPIECES))]);
          if (ytu_len(word) > 4) {
               capital(word);
               ytu_cat(work,sizeof(work)," ");
          }
          ytu_cat(work,sizeof(work),word);
     }
     ytu_copy(dst,size,work[0] == ' ' ? work + 1 : work);
     capital(dst);
}

VOID
ytpname_run(                           /* new names for all ports            */
YTSES *s)
{
     CHAR name[LINSIZ];
     LONG i,nports;

     yt_utline(s,"");
     yt_utline(s,"");
     yt_utline(s,"Renaming ports...");
     get_config(s);
     s->secend = (LONG)s->rec.cfg.secend;
     nports = (LONG)s->rec.cfg.prtend - s->secend;
     for (i = 1 ; i <= nports ; i++) {
          if (i == 1) {
               ytu_copy(name,sizeof(name),"Earth");
          }
          else {
               yt_portname(s,name,sizeof(name));
          }
          yt_utput(s,yt_join("%s ",strs((FLOAT)i)));
          yt_utline(s,name);
          get_port(s,i);
          rec_setname(s,name);
          s->rec.prt.namlen = (FLOAT)ytu_len(name);
          put_port(s,i);
     }
     yt_utline(s,"");
     yt_utline(s,"New, random names applied to all ports!");
}
