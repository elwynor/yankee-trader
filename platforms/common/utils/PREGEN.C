/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    PREGEN.C - RMT-INIT: start the game again with the same settings.      *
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

INT
main(VOID)
{
     CHAR ans[LINSIZ];

     con_start(&ses,-1);
     con_line("");
     con_line("");
     con_line("Running stand alone... re-initializing using old sysop defined "
          "defaults.");
     con_line("");
     con_text("Do you wish to re-init Y.T. using your old default values?",
          ans,sizeof(ans));
     if (ytu_len(ans) != 1 || (ans[0] != 'Y' && ans[0] != 'y')) {
          con_stop(0);
     }
     con_line("");
     if (!con_game()) {
          con_line("ERROR! DATA FILES NOT FOUND!");
          con_stop(1);
     }
     con_alone();
     ytinit_regen(&ses,"The Sysop",TRUE);
     con_stop(0);
     return 0;
}
