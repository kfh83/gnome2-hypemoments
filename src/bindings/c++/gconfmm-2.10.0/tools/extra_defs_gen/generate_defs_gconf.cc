/* $Id: generate_defs_gconf.cc,v 1.2 2003/11/03 09:38:58 murrayc Exp $ */

/* generate_defs_libgnomecanvas.h
 *
 * Copyright (C) 2001 The Free Software Foundation
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the Free
 * Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include "glibmm_generate_extra_defs/generate_extra_defs.h"
#include <gconf/gconf-client.h>
#include <gconf/gconf.h>

int main (int argc, char *argv[])
{
    gconf_client_get_default ();

    std::cout << get_defs (GCONF_TYPE_CLIENT);

    return 0;
}
