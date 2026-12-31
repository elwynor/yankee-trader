/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    PINIT.C - YT-INIT: make a new game.                                    *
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

#include "YTCON.H"

static YTSES ses;

static VOID
askname(                               /* name of the score list             */
CHAR *dst,
USHORT size)
{
     con_line("Please input filename for the Scoreboard Bulletin.");
     con_line("Include FULL PATH and NAME of file! ([ENTER] for "
          "YTSCORE.ASC) : ");
     con_ask("-=> ",dst,size);
}

INT
main(VOID)
{
     CHAR ans[LINSIZ];

     con_start(&ses,-1);
     con_line("");
     con_line("            Yankee Trader Initialization Program");
     con_line("                     By Alan Davenport");
     con_line("");
     con_line("This program will initialize Yankee Trader. You must run this "
          "program at");
     con_line("least once when you start up the game. If this program is run "
          "on an");
     con_line("existing game, the old game will be wiped out and be replaced "
          "by a new one.");
     con_line("");
     con_ask("Continue (Y/N)? ",ans,sizeof(ans));
     if (ytu_len(ans) != 1 || (ans[0] != 'Y' && ans[0] != 'y')) {
          con_stop(0);
     }
     con_alone();
     ytinit_new(&ses,askname);
     ytmaint_run(&ses);
     con_stop(0);
     return 0;
}
