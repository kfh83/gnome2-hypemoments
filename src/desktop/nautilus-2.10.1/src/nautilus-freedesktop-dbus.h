/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */

/* nautilus-freedesktop-dbus.h - org.freedesktop.FileManager1 D-Bus service
 *
 * Copyright (C) 2026 GNOME 2.10 Modernization Project
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 */

#ifndef NAUTILUS_FREEDESKTOP_DBUS_H
#define NAUTILUS_FREEDESKTOP_DBUS_H

#include "nautilus-application.h"

void nautilus_freedesktop_dbus_register   (NautilusApplication *application);
void nautilus_freedesktop_dbus_unregister (void);

#endif /* NAUTILUS_FREEDESKTOP_DBUS_H */
