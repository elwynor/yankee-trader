/*****************************************************************************
 *                                                                           *
 *    Yankee Trader                                                 v3.6     *
 *                                                                           *
 *    YTCON.H - Plain console input and output for the utilities.            *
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

#ifndef YTCON_H
#define YTCON_H

#include "YTENG.H"
#include "YTDATA.H"
#include "YTPLAT.H"
#include "YTGAME.H"

/* Output keeps to the rules of the original's PRINT: a text that does not   */
/* fit on the rest of a line of 80 starts a new one.                         */

VOID con_start(YTSES *s,SHORT colour); /* session that reports here          */
VOID con_put(const CHAR *text);
VOID con_line(const CHAR *text);       /* and new line                       */
VOID con_num(FLOAT f);                 /* as PRINT shows a number            */
VOID con_col(SHORT col);               /* on to this column, from 1          */
VOID con_cls(VOID);
VOID con_beep(VOID);
VOID con_stop(SHORT code);             /* close the data, end the program    */

/* Input.  At the end of the input (a batch file ran out) the program ends.  */

SHORT con_key(VOID);                   /* one key, not shown                 */
SHORT con_pick(VOID);                  /* one key, upper case, shown         */
SHORT con_yn(VOID);                    /* Y or N                             */
VOID con_text(const CHAR *prompt,CHAR *dst,USHORT size);
VOID con_ask(const CHAR *prompt,CHAR *dst,USHORT size);    /* one item       */
FLOAT con_asknum(const CHAR *prompt);

VOID con_caps(CHAR *text);             /* Capitals Like This                 */
VOID con_alone(VOID);                  /* ends the program if somebody plays */
GBOOL con_game(VOID);                  /* open the data, FALSE: there is none*/

#endif                                 /* YTCON_H                            */
