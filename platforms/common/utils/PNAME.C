/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    PNAME.C - PORTNAME: new names for the ports.                           *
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
     yt_utseed(&ses);
     if (!con_game()) {
          con_line("");
          con_line("");
          con_line("\007ERROR! DATA FILES NOT FOUND!!!!!!!!!!!!!!!!!!!!!!!!"
               "\007");
          con_stop(1);
     }
     con_alone();
     con_line("");
     con_line("          Yankee Trader Remote Port Rename Program");
     con_line("                     By Alan Davenport");
     con_line("");
     con_line("");
     con_line("This program will apply new, random port names to an existing "
          "game without");
     con_put("effecting any other setting. Do you wish to continue? [y/N] "
          "-=> ");
     con_ask("",ans,sizeof(ans));
     if (ans[0] == '\0') {
          con_stop(0);
     }
     if ((ans[0] & 0xDF) != 'Y') {
          con_line("");
          con_line("Aborted!");
          con_stop(0);
     }
     ytpname_run(&ses);
     con_stop(0);
     return 0;
}
