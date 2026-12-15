/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Library General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

#ifndef __GSWITCHIT_ENGINE_H__
#define __GSWITCHIT_ENGINE_H__

#include <libxklavier/xklavier.h>

/* Returns the keyboard engine of the default GDK display. The engine lives as long as the process. */
extern XklEngine *GSwitchItGetEngine (void);

/* Returns the registry of keyboard models, layouts and options, loaded on the first call. Returns NULL when it can't
 * be loaded, and tries again on the next call.
 */
extern XklConfigRegistry *GSwitchItGetRegistry (void);

#endif
