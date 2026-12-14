/* A Bison parser, made by GNU Bison 1.875.  */

/* Skeleton parser for Yacc-like parsing with Bison,
   Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002 Free Software Foundation, Inc.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.  */

/* As a special exception, when this file is copied by Bison into a
   Bison output file, you may use that output file without restriction.
   This special exception was added by the Free Software Foundation
   in version 1.24 of Bison.  */

/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     tABS = 258,
     tACOS = 259,
     tACOSH = 260,
     tAND = 261,
     tANS = 262,
     tASIN = 263,
     tASINH = 264,
     tATAN = 265,
     tATANH = 266,
     tCBRT = 267,
     tCHS = 268,
     tCLR = 269,
     tCOS = 270,
     tCOSH = 271,
     tCTRM = 272,
     tDDB = 273,
     tEXP = 274,
     tFRAC = 275,
     tFV = 276,
     tINT = 277,
     tLN = 278,
     tLOG10 = 279,
     tNOT = 280,
     tOR = 281,
     tPI = 282,
     tPMT = 283,
     tPV = 284,
     tRAND = 285,
     tRATE = 286,
     tRCL = 287,
     tSIN = 288,
     tSINH = 289,
     tSLN = 290,
     tSQRT = 291,
     tSTO = 292,
     tSYD = 293,
     tTAN = 294,
     tTANH = 295,
     tTERM = 296,
     tU16 = 297,
     tU32 = 298,
     tXNOR = 299,
     tXOR = 300,
     tINUMBER = 301,
     tDNUMBER = 302,
     tREG = 303,
     NEG = 304,
     POS = 305,
     HIGH = 306
   };
#endif
#define tABS 258
#define tACOS 259
#define tACOSH 260
#define tAND 261
#define tANS 262
#define tASIN 263
#define tASINH 264
#define tATAN 265
#define tATANH 266
#define tCBRT 267
#define tCHS 268
#define tCLR 269
#define tCOS 270
#define tCOSH 271
#define tCTRM 272
#define tDDB 273
#define tEXP 274
#define tFRAC 275
#define tFV 276
#define tINT 277
#define tLN 278
#define tLOG10 279
#define tNOT 280
#define tOR 281
#define tPI 282
#define tPMT 283
#define tPV 284
#define tRAND 285
#define tRATE 286
#define tRCL 287
#define tSIN 288
#define tSINH 289
#define tSLN 290
#define tSQRT 291
#define tSTO 292
#define tSYD 293
#define tTAN 294
#define tTANH 295
#define tTERM 296
#define tU16 297
#define tU32 298
#define tXNOR 299
#define tXOR 300
#define tINUMBER 301
#define tDNUMBER 302
#define tREG 303
#define NEG 304
#define POS 305
#define HIGH 306




#if ! defined (YYSTYPE) && ! defined (YYSTYPE_IS_DECLARED)
#line 38 "ce_parser.y"
typedef union YYSTYPE {
  int int_t[MP_SIZE];
  int integer;
} YYSTYPE;
/* Line 1248 of yacc.c.  */
#line 143 "ce_parser.tab.h"
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
# define YYSTYPE_IS_TRIVIAL 1
#endif

extern YYSTYPE celval;



