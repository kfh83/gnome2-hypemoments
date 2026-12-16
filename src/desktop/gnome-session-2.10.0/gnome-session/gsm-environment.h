/* gsm-environment.h - Environment of the programs in the session.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, see <https://www.gnu.org/licenses/>.  */

#ifndef GSM_ENVIRONMENT_H
#define GSM_ENVIRONMENT_H

#define GSM_FREETYPE_PROPERTIES \
	"truetype:interpreter-version=35 " \
	"cff:hinting-engine=freetype " \
	"type1:hinting-engine=freetype " \
	"t1cid:hinting-engine=freetype " \
	"cff:no-stem-darkening=1 " \
	"type1:no-stem-darkening=1 " \
	"t1cid:no-stem-darkening=1 " \
	"autofitter:no-stem-darkening=1"

/* Let the session's programs find what is installed beside gnome-session.
 * Call this before anything reads the environment. */
void gsm_environment_set_up (void);

#endif /* GSM_ENVIRONMENT_H */
