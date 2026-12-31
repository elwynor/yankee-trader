/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTCFG.C - YTCONFIG: change the settings.                               *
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
#include "YTCON.H"
#include "YTGAME.H"

#define MAXPLN  75                     /* planets that can be edited         */
#define MAXNAM  50                     /* aliases                            */
#define NAMLEN  42
#define KEYCR   '\r'

static YTSES ses;
static YTCFG *cfg = &ses.rec.cfg;
static FLOAT genprt;                   /* ports for Genesis                  */
static FLOAT maxhld;
static CHAR plname[MAXPLN + 1][NAMLEN];
static CHAR *planame[MAXNAM + 1][4];
static CHAR nambuf[(MAXNAM + 1) * 4][NAMLEN];

static VOID
pause(
const CHAR *text)
{
     con_put(text);
     con_key();
}

static VOID
enter(VOID)                            /* wait for the Enter key             */
{
     CHAR line[LINSIZ];

     con_text("Press Enter",line,sizeof(line));
}

static FLOAT
today(                                 /* day number, and the year for it    */
FLOAT *year)
{
     FLOAT day;

     yt_daynm(&ses,&day,ses.year);
     *year = dtos(ytu_val(mids(yt_date(&ses),9,2)));
     if (*year < (FLOAT)ses.year) {
          *year = *year + 100.0f;
     }
     return day;
}

static VOID
item(                                  /* one line of the menu               */
const CHAR *text,
FLOAT f)
{
     con_put(text);
     con_num(f);
     con_line("");
}

static VOID
menu(VOID)
{
     FLOAT year,day;

     con_cls();
     day = today(&year);
     con_line("Yankee Trader Configuration Program");
     con_line("By Alan Davenport");
     con_line("");
     con_line("Version 1.8 -=- 03/13/94");
     get_config(&ses);
     con_line("");
     con_line(yt_join("<A> Maximum Number of Holds:%s",strs(cfg->maxhld)));
     item("<B> Turns per day:",cfg->turnday);
     item("<C> Initial fighters:",cfg->figs);
     item("<D> Initial credits:",cfg->credits);
     if (cfg->holds > maxhld) {
          cfg->holds = maxhld;
          put_config(&ses);
     }
     item("<E> Initial cargo holds:",cfg->holds);
     item("<F> Days until a dead player is deleted:",cfg->deldays);
     con_put("<G> OK to run Maintenance?:");
     con_line(cfg->x11 == day ? " No, Ran Today Already" : " Yes");
     item("<H> Xannor Headquarters is in:",cfg->xansec);
     ses.xansec = (LONG)cfg->xansec;
     con_line(yt_join("<I> Scoreboard File Path\\Name: %s",
          lefts(cfg->name,scint(cfg->scrlen))));
     con_put("<J> Local Screen With Remote Callers: ");
     con_line(cfg->ldisp == 0.0f ? "Off" : "On");
     item("<K> Maximum Lottery Plays Per Day :",cfg->plays);
     if (cfg->xansec == 0.0f) {
          cfg->xansec = 85.0f;
          put_config(&ses);
     }
     con_put("<L> Ports needed to initiate Genesis:");
     con_line(genprt > 300.0f ? " DISABLED" : strs(genprt));
     con_line("<N> Player NAME/ALIAS editor.");
     con_line("<O> pOrt name editor.");
     con_line("<P> Planet name editor.");
     con_line("");
     con_line("<X> Exit Program");
     con_line("");
     con_put("Command: ");
}

static SHORT
listpick(                              /* L, C, or Enter to stop             */
const CHAR *what1,
const CHAR *what2)
{
     SHORT ch;

     do {
          con_line("Press enter to quit. Please Select:");
          con_line("");
          con_line(what1);
          con_line(what2);
          con_line("");
          con_put("-+> ");
          ch = con_pick();
          con_line("");
     } while (ch != KEYCR && ch != 'C' && ch != 'L');
     return ch;
}

/*--- planets ---------------------------------------------------------------*/

static VOID
listpln(
SHORT count)
{
     SHORT i;

     con_put("  #   Name");
     con_line("===================================================="
          "===========================");
     for (i = 1 ; i <= MAXPLN ; i++) {
          if (plname[i][0] == '\0') {
               continue;
          }
          if (i < 10) {
               con_put(" ");
          }
          con_num((FLOAT)i);
          con_put(": ");
          con_line(plname[i]);
          if (i % 20 == 0 || i == count) {
               pause("[ Pause ]");
               con_line("");
          }
     }
     con_line("");
}

static GBOOL
editpln(                               /* TRUE: a name was changed           */
SHORT num)
{
     CHAR name[LINSIZ];
     SHORT ch;

     for ( ; ; ) {
          con_put("Editing: ");
          con_line(plname[num]);
          con_line("");
          con_line("Press enter to quit.");
          con_line("");
          con_text("Please enter new name. -=> ",name,NAMLEN);
          con_caps(name);
          if (name[0] == '\0') {
               con_line("");
               return FALSE;
          }
          do {
               con_line("");
               con_put("Change name to ");
               con_put(name);
               con_put("? [Y/N] -=> ");
               ch = con_pick();
          } while (ch != 'Y' && ch != 'N');
          con_line("");
          if (ch == 'Y') {
               break;
          }
          con_line("Canceled!");
          con_line("");
     }
     get_planet(&ses,num);
     rec_setname(&ses,name);
     ses.rec.pln.namlen = (FLOAT)ytu_len(name);
     put_planet(&ses,num);
     ytu_copy(plname[num],NAMLEN,name);
     pause("New name saved! Press any key.");
     con_line("");
     return TRUE;
}

static VOID
planets(VOID)
{
     SHORT i,count,ch;
     FLOAT num;

     con_line("Loading planet names...");
     con_line("");
     count = 0;
     for (i = 1 ; i <= MAXPLN ; i++) {
          get_planet(&ses,i);
          if (ses.rec.pln.namlen != 0.0f) {
               ytu_copy(plname[i],NAMLEN,ses.rec.pln.name);
               count++;
          }
     }
     con_put("There are");
     con_num((FLOAT)count);
     con_line(" planets in your game.");
     if (count == 0) {
          con_line("");
          con_line("YOUR GAME HAS NO PLANETS!");
          con_beep();
          return;
     }
     while ((ch = listpick("[L] List planets","[C] Choose a planet to edit"))
       != KEYCR) {
          if (ch == 'L') {
               listpln(count);
               continue;
          }
          num = con_asknum("Edit which planet number");
          if (num == 0.0f) {
               continue;
          }
          con_line("");
          i = num < 1.0f || num > (FLOAT)MAXPLN ? 0 : sidx(num);
          if (i == 0 || plname[i][0] == '\0') {
               con_line("INVALID PLANET NUMBER!!");
               con_line("");
               con_beep();
          }
          else if (i == 1 || i == MAXPLN) {
               con_line("The planets \"The Wanderer\" and \"Xannoron\" cannot "
                    "be re-named!");
               con_line("");
               con_beep();
          }
          else if (editpln(i)) {
               return;
          }
     }
}

/*--- ports -----------------------------------------------------------------*/

static VOID
ports(VOID)
{
     CHAR find[LINSIZ];
     CHAR name[LINSIZ];
     LONG i;
     GBOOL found,picked;

     con_line("Press enter to quit.");
     con_line("");
     con_put("Enter port name to change (Search String) -+> ");
     con_ask("",find,sizeof(find));
     con_line("");
     if (find[0] == '\0') {
          return;
     }
     ytu_upper(find);
     found = FALSE;
     picked = FALSE;
     for (i = 2 ; i <= 300 ; i++) {
          get_port(&ses,i);
          ytu_copy(name,sizeof(name),recname(&ses));
          ytu_upper(name);
          if (ytu_instr(1,name,find) != 0) {
               found = TRUE;
               con_put(yt_join("Change \"%s\" [Y/N]? ",name));
               picked = con_yn() == 'Y';
               con_line("");
               if (picked) {
                    break;
               }
          }
     }
     if (!found) {
          con_line("Not Found");
     }
     if (!picked) {
          con_line("-= End of List =-");
          enter();
          return;
     }
     con_line("");
     con_line("Please enter a new name for this port.");
     con_ask("-=> ",name,sizeof(name));
     con_caps(name);
     name[NAMLEN - 1] = '\0';
     if (name[0] == '\0') {
          return;
     }
     con_put(yt_join("\"%s\" Is this OK? [Y/N]? ",name));
     picked = con_yn() == 'Y';
     con_line("");
     if (!picked) {
          con_line("CANCELED!");
          enter();
          return;
     }
     rec_setname(&ses,name);
     ses.rec.prt.namlen = (FLOAT)ytu_len(name);
     put_port(&ses,i);
     con_line("Name change successful!!!");
     enter();
}

/*--- players ---------------------------------------------------------------*/

static SHORT
loadnames(VOID)                        /* number of the last one, -1 none    */
{
     YTFILE *fp;
     CHAR part[LINSIZ];
     SHORT n,i;

     n = -1;
     fp = txt_open("YTNAME.DAT");
     if (fp == NULL) {
          return n;
     }
     while (!txt_eof(fp) && n < MAXNAM) {
          n++;
          for (i = 0 ; i < 4 ; i++) {
               txt_field(fp,part,LINSIZ);
               planame[n][i] = nambuf[n * 4 + i];
               ytu_copy(planame[n][i],NAMLEN,part);
          }
     }
     txt_close(fp);
     return n;
}

static VOID
listplr(
SHORT count)
{
     SHORT i;

     con_put("  #   Real Name");
     con_col(40);
     con_line("Alias");
     con_line("===================================================="
          "===========================");
     for (i = 1 ; i <= count ; i++) {
          if (i < 10) {
               con_put(" ");
          }
          con_num((FLOAT)i);
          con_put(": ");
          con_put(yt_join("%s %s",planame[i][0],planame[i][1]));
          con_col(40);
          con_line(yt_join("%s %s",planame[i][2],planame[i][3]));
          if (i % 20 == 0 || i == count) {
               pause("[ Pause ]");
               con_line("");
          }
     }
     con_line("");
}

static VOID
savealias(                             /* in the alias file and the game     */
SHORT num,
SHORT count,
const CHAR *name)
{
     YTFILE *fp;
     CHAR old[LINSIZ];
     SHORT i,gap;

     ytu_copy(old,sizeof(old),yt_join("%s %s",planame[num][2],
          planame[num][3]));
     con_caps(old);
     gap = ytu_instr(1,name," ");
     ytu_copy(planame[num][2],NAMLEN,gap == 0 ? name
          : lefts(name,(SHORT)(gap - 1)));
     ytu_copy(planame[num][3],NAMLEN,gap == 0 ? "" : name + gap);
     fp = txt_create("YTNAME.DAT");
     if (fp != NULL) {
          for (i = 0 ; i <= count ; i++) {
               txt_write(fp,yt_join("%s,%s,%s,%s",planame[i][0],planame[i][1],
                    planame[i][2],planame[i][3]));
          }
          txt_finish(fp);
     }
     for (i = 2 ; i <= 51 ; i++) {
          get_player(&ses,i);
          if (old[0] == '\0' || ytu_instr(1,ses.rec.plr.name,old) != 0) {
               rec_setname(&ses,name);
               ses.rec.plr.namlen = (FLOAT)ytu_len(name);
               put_player(&ses,i);
          }
     }
}

static GBOOL
editplr(                               /* TRUE: a name was changed           */
SHORT num,
SHORT count)
{
     CHAR name[LINSIZ];
     CHAR *p;
     SHORT ch;

     for ( ; ; ) {
          con_line(yt_join("Editing: %s %s a.k.a. %s %s",planame[num][0],
               planame[num][1],planame[num][2],planame[num][3]));
          con_line("");
          con_line("Press enter to quit.");
          con_line("");
          con_text("Please enter new Alias. -=> ",name,NAMLEN);
          while ((p = strchr(name,',')) != NULL) {
               *p = ' ';
          }
          con_caps(name);
          if (name[0] == '\0') {
               con_line("");
               return FALSE;
          }
          do {
               con_line("");
               con_put("Change player Alias to \"");
               con_put(name);
               con_put("\"? [Y/N] -=> ");
               ch = con_pick();
          } while (ch != 'Y' && ch != 'N');
          con_line("");
          if (ch == 'Y') {
               break;
          }
          con_line("Canceled!");
          con_line("");
     }
     savealias(num,count,name);
     pause("New alias saved! Press any key.");
     con_line("");
     return TRUE;
}

static VOID
players(VOID)
{
     SHORT count,ch;
     FLOAT num;

     con_line("Loading names...");
     count = loadnames();
     con_line("");
     con_put("There are");
     con_num((FLOAT)count);
     con_line(" players in your game.");
     if (count <= 0) {
          con_line("");
          con_line("YOUR GAME HAS NO PLAYERS!");
          con_beep();
          return;
     }
     while ((ch = listpick("[L] List players/alias's",
       "[C] Choose player to edit")) != KEYCR) {
          if (ch == 'L') {
               listplr(count);
               continue;
          }
          num = con_asknum("Edit which player number");
          if (num == 0.0f) {
               continue;
          }
          con_line("");
          if (num < 1.0f || num > (FLOAT)count) {
               con_line("INVALID PLAYER NUMBER!!");
               con_line("");
               con_beep();
          }
          else if (editplr(sidx(num),count)) {
               return;
          }
     }
}

/*--- numbers and the rest --------------------------------------------------*/

static GBOOL
number(                                /* FALSE: nothing typed               */
const CHAR *prompt,
CHAR *ans,
FLOAT *num)
{
     con_text(prompt,ans,LINSIZ);
     *num = dtos(ytu_val(ans));
     return ans[0] != '\0';
}

static VOID
genesis(VOID)
{
     CHAR ans[LINSIZ];
     FLOAT num;

     con_line("There are 1000 ports in the game, enter a number");
     con_line("greater than 1000 to TURN OFF the Genesis Function.");
     con_line("");
     con_ask("How many ports will a player need to initiate Genesis? "
          "[50 - 1000] ",ans,sizeof(ans));
     if (ans[0] == '\0') {
          return;
     }
     num = dtos(ytu_val(ans));
     if (num < 50.0f) {
          con_beep();
          return;
     }
     genprt = num;
     get_config(&ses);
     cfg->genprt = num;
     put_config(&ses);
}

static VOID
movebase(VOID)                         /* Xannor headquarters                */
{
     YTSEC *p;
     CHAR ans[LINSIZ];
     LONG old,last;
     FLOAT num,figs;

     p = &ses.rec.sec;
     last = ses.secend - ses.plrend;
     con_put("The Xannor Headquarters is currently in sector:");
     con_num((FLOAT)ses.xansec);
     con_line("");
     if (!number(yt_join("Location? [ 8 to %s ] -=> ",strs((FLOAT)last)),ans,
       &num)) {
          return;
     }
     if (num < 8.0f || num > (FLOAT)last) {
          con_line("Invalid Range!");
          return;
     }
     old = ses.xansec;
     ses.xansec = (LONG)num;
     get_sector(&ses,ses.xansec);
     figs = p->figs;
     if (p->planet != 0.0f || (figs != 0.0f && p->figown != -1.0f)) {
          con_line("That sector is already occupied!");
          return;
     }
     get_sector(&ses,old);
     figs = sadd(figs,p->figs);
     p->planet = 0.0f;
     p->figown = 0.0f;
     p->figs = 0.0f;
     put_sector(&ses,old);
     get_sector(&ses,ses.xansec);
     p->figown = -1.0f;
     p->figs = figs;
     p->planet = (FLOAT)(ses.plnend - ses.prtend);
     put_sector(&ses,ses.xansec);
     get_sector(&ses,1);
     p->xanwin = (FLOAT)ses.xansec;
     put_sector(&ses,1);
     get_config(&ses);
     cfg->xansec = (FLOAT)ses.xansec;
     put_config(&ses);
}

static VOID
scorefile(VOID)
{
     CHAR ans[LINSIZ];

     con_line("Enter new scoreboard and path or hit ENTER for "
          "'YTSCORE.ASC'.");
     con_text("-=> ",ans,sizeof(ans));
     if (ytu_len(ans) > YTNAMLEN) {
          con_line("Too long! 41 chars max!!");
          return;
     }
     if (ans[0] == '\0') {
          ytu_copy(ans,sizeof(ans),"YTSCORE.ASC");
     }
     get_config(&ses);
     rec_setname(&ses,ans);
     cfg->scrlen = (FLOAT)ytu_len(ans);
     put_config(&ses);
}

static VOID
maintday(VOID)                         /* may the maintenance run today?     */
{
     CHAR ans[LINSIZ];
     FLOAT year,day;

     do {
          con_text("OK to Run Maintenence [Y/N] -=> ",ans,sizeof(ans));
          if (ans[0] == '\0') {
               return;
          }
          ans[0] &= (CHAR)0xDF;
     } while (ans[0] != 'Y' && ans[0] != 'N');
     day = today(&year);
     cfg->x11 = ans[0] == 'N' ? day : 0.0f;
     cfg->year = year;
     ses.year = (LONG)year;
     put_config(&ses);
}

static VOID
amounts(                               /* B to F.  An answer that is one of  */
SHORT ch)                              /*     the letters after it asks that */
{                                      /*     too, as it always did          */
     CHAR ans[LINSIZ];
     FLOAT num;

     ans[0] = (CHAR)ch;
     ans[1] = '\0';
     if (strcmp(ans,"B") == 0) {
          if (!number("Turns allowed per day? (100 - 1000) ",ans,&num)) {
               return;
          }
          if (num < 100.0f || num > 1000.0f) {
               con_line("");
               con_line(" Invalid Range!");
               return;
          }
          cfg->turnday = num;
          put_config(&ses);
     }
     if (strcmp(ans,"C") == 0) {
          if (!number("Starting Number of Fighters? (1 to 10,000) -=> ",ans,
            &num)) {
               return;
          }
          if (num < 0.0f || num > 10000.0f) {
               con_line("");
               con_line("Invalid Range!");
               return;
          }
          cfg->figs = num;
          put_config(&ses);
     }
     if (strcmp(ans,"D") == 0) {
          if (!number("Starting credits? (25 to 10,000) -=> ",ans,&num)
            || num < 25.0f || num > 10000.0f) {
               return;
          }
          cfg->credits = num;
          put_config(&ses);
     }
     if (strcmp(ans,"E") == 0) {
          if (!number(yt_join("Starting Amount of Holds? (1 to %s ) -=> ",
            strs(maxhld)),ans,&num)) {
               return;
          }
          if (num < 0.0f || num > 1000.0f) {
               con_line("");
               con_line(" Invalid Range!");
               return;
          }
          cfg->holds = num;
          put_config(&ses);
          return;
     }
     if (strcmp(ans,"F") == 0) {
          if (!number("Days until deleted? ",ans,&num) || num < 1.0f) {
               return;
          }
          cfg->deldays = num;
          put_config(&ses);
          return;
     }
     if (strcmp(ans,"G") == 0) {
          maintday();
     }
}

static VOID
command(
SHORT ch)
{
     CHAR ans[LINSIZ];
     FLOAT num;

     switch (ch) {
     case 'A':
          number("What is the Maximum amount of Cargo Holds allowed? "
               "(5 - 1000) -=> ",ans,&num);
          if (num >= 5.0f && num <= 1000.0f) {
               maxhld = num;
               cfg->maxhld = num;
               put_config(&ses);
          }
          break;
     case 'H':
          movebase();
          break;
     case 'I':
          scorefile();
          break;
     case 'J':
          cfg->ldisp = (FLOAT)~(LONG)cfg->ldisp;
          put_config(&ses);
          break;
     case 'K':
          number("How many times per day may a user play the lottery? "
               "(0 - 9) -=> ",ans,&num);
          if (num >= 0.0f && num <= 9.0f) {
               cfg->plays = num;
               put_config(&ses);
          }
          else {
               con_line("Range is 1 to 10!");
          }
          break;
     case 'L':
          genesis();
          break;
     case 'N':
          players();
          break;
     case 'O':
          ports();
          break;
     case 'P':
          planets();
          break;
     case 'X':
          con_line("-=* End of Run *=-");
          con_stop(0);
          break;
     default:
          amounts(ch);
          break;
     }
}

INT
main(VOID)
{
     SHORT ch;

     con_start(&ses,14);
     if (!con_game()) {
          con_beep();
          con_line("MAIN DATA FILE NOT FOUND. PLEASE RUN YT-INIT FIRST!");
          con_stop(1);
     }
     con_alone();
     get_config(&ses);
     ses.year = (LONG)cfg->year;
     ses.plrend = (LONG)cfg->plrend;
     ses.secend = (LONG)cfg->secend;
     ses.prtend = (LONG)cfg->prtend;
     ses.plnend = (LONG)cfg->plnend;
     genprt = cfg->genprt < 20.0f ? 200.0f : cfg->genprt;
     maxhld = cfg->maxhld < 5.0f || cfg->maxhld > 1000.0f ? 1000.0f
          : cfg->maxhld;
     for ( ; ; ) {
          menu();
          ch = con_pick();
          con_line("");
          command(ch);
     }
}
