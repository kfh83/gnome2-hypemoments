/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 *  gnome-print-cups-transport.c: CUPS transport destination
 *
 *  This program is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public License
 *  as published by the Free Software Foundation; either version 2 of
 *  the License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public
 *  License along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

#define __GP_TRANSPORT_CUPS_C__

#include "config.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <locale.h>

#include <gmodule.h>
#include <cups/cups.h>
#include <libgnomeprint/gnome-print.h>
#include <libgnomeprint/gnome-print-transport.h>
#include <libgnomeprint/gnome-print-config.h>

#define GP_TYPE_TRANSPORT_CUPS         (gp_transport_cups_get_type ())
#define GP_TRANSPORT_CUPS(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), GP_TYPE_TRANSPORT_CUPS, GPTransportCups))
#define GP_TRANSPORT_CUPS_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), GP_TYPE_TRANSPORT_CUPS, GPTransportCupsClass))
#define GP_IS_TRANSPORT_CUPS(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), GP_TYPE_TRANSPORT_CUPS))
#define GP_IS_TRANSPORT_CUPS_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), GP_TYPE_TRANSPORT_CUPS))
#define GP_TRANSPORT_CUPS_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), GP_TYPE_TRANSPORT_CUPS, GPTransportCupsClass))

typedef struct _GPTransportCups GPTransportCups;
typedef struct _GPTransportCupsClass GPTransportCupsClass;

struct _GPTransportCups {
	GnomePrintTransport transport;
	char *temp_file;  /* Path of the temporary file */
	char *printer;    /* The name of the CUPS printer (ID) */
	FILE *file;
};

struct _GPTransportCupsClass {
	GnomePrintTransportClass parent_class;
};

GType gp_transport_cups_get_type (void);
G_MODULE_EXPORT GType gnome_print__transport_get_type (void);

static void gp_transport_cups_class_init (gpointer g_class, gpointer class_data);
static void gp_transport_cups_init (GTypeInstance *instance, gpointer g_class);
static void gp_transport_cups_finalize (GObject *object);

static gint gp_transport_cups_construct (GnomePrintTransport *transport);
static gint gp_transport_cups_open (GnomePrintTransport *transport);
static gint gp_transport_cups_close (GnomePrintTransport *transport);
static gint gp_transport_cups_write (GnomePrintTransport *transport, const guchar *buf, gint len);
static gint gp_transport_cups_print_file (GnomePrintTransport *transport, const guchar *filename);

static GnomePrintTransportClass *parent_class = NULL;

GType
gp_transport_cups_get_type (void)
{
	static gsize type_id = 0;

	if (g_once_init_enter (&type_id)) {
		static const GTypeInfo info = {
			sizeof (GPTransportCupsClass),
			NULL, NULL,
			gp_transport_cups_class_init,
			NULL, NULL,
			sizeof (GPTransportCups),
			0,
			gp_transport_cups_init,
			NULL
		};
		GType type = g_type_register_static (GNOME_TYPE_PRINT_TRANSPORT, "GPTransportCups", &info, 0);
		g_once_init_leave (&type_id, type);
	}
	return type_id;
}

static void
gp_transport_cups_class_init (gpointer g_class, gpointer class_data)
{
	GnomePrintTransportClass *transport_class = GNOME_PRINT_TRANSPORT_CLASS (g_class);
	GObjectClass *object_class = G_OBJECT_CLASS (g_class);

	parent_class                = g_type_class_peek_parent (g_class);

	object_class->finalize      = gp_transport_cups_finalize;

	transport_class->construct  = gp_transport_cups_construct;
	transport_class->open       = gp_transport_cups_open;
	transport_class->close      = gp_transport_cups_close;
	transport_class->write      = gp_transport_cups_write;
	transport_class->print_file = gp_transport_cups_print_file;
}

static void
gp_transport_cups_init (GTypeInstance *instance, gpointer g_class)
{
	GPTransportCups *transport = GP_TRANSPORT_CUPS (instance);

	transport->file = NULL;
	transport->printer = NULL;
	transport->temp_file = NULL;
}

static void
gp_transport_cups_finalize (GObject *object)
{
	GPTransportCups *transport = GP_TRANSPORT_CUPS (object);

	if (transport->file != NULL) {
		g_warning ("Destroying GPTransportCups with open file descriptor");
		fclose (transport->file);
		transport->file = NULL;
	}

	g_free (transport->temp_file);
	transport->temp_file = NULL;

	g_free (transport->printer);
	transport->printer = NULL;

	G_OBJECT_CLASS (parent_class)->finalize (object);
}

static gint
gp_transport_cups_construct (GnomePrintTransport *gp_transport)
{
	GPTransportCups *transport = GP_TRANSPORT_CUPS (gp_transport);
	guchar *printer;

	printer = gnome_print_config_get (gp_transport->config, (const guchar *) "Printer");
	if (printer == NULL) {
		g_warning ("Could not find \"Settings.Transport.Backend.Printer\"");
		return GNOME_PRINT_ERROR_UNKNOWN;
	}

	transport->printer = (char *) printer;
	transport->temp_file = g_build_filename (g_get_tmp_dir (),
						 "gnome-print-cups-XXXXXX",
						 NULL);

	return GNOME_PRINT_OK;
}

static gint
gp_transport_cups_open (GnomePrintTransport *gp_transport)
{
	GPTransportCups *transport = GP_TRANSPORT_CUPS (gp_transport);
	gint fd;

	g_return_val_if_fail (transport->temp_file != NULL, GNOME_PRINT_ERROR_UNKNOWN);

	fd = mkstemp (transport->temp_file);
	if (fd < 0) {
		g_warning ("file %s: line %d: Cannot create temporary file", __FILE__, __LINE__);
		return GNOME_PRINT_ERROR_UNKNOWN;
	}

	transport->file = fdopen (fd, "r+");
	if (transport->file == NULL) {
		close (fd);
		unlink (transport->temp_file);
		g_warning ("Opening file %s for output failed", transport->temp_file);
		return GNOME_PRINT_ERROR_UNKNOWN;
	}

	return GNOME_PRINT_OK;
}

static gint
get_job_options (GnomePrintConfig *config, cups_option_t **options)
{
	guchar *value;
	gboolean duplex = FALSE;
	gboolean tumble = FALSE;
	gint num = 0;

	*options = NULL;

	value = gnome_print_config_get (config, (const guchar *) GNOME_PRINT_KEY_PAPER_SOURCE);
	if (value != NULL) {
		num = cupsAddOption (CUPS_MEDIA_SOURCE, (const char *) value, num, options);
		num = cupsAddOption ("InputSlot", (const char *) value, num, options);
		g_free (value);
	}

	value = gnome_print_config_get (config, (const guchar *) GNOME_PRINT_KEY_HOLD);
	if (value != NULL) {
		num = cupsAddOption ("job-hold-until", (const char *) value, num, options);
		g_free (value);
	}

	if (gnome_print_config_get_boolean (config, (const guchar *) GNOME_PRINT_KEY_DUPLEX, &duplex)) {
		gnome_print_config_get_boolean (config, (const guchar *) GNOME_PRINT_KEY_TUMBLE, &tumble);
		if (duplex)
			num = cupsAddOption (CUPS_SIDES,
					     tumble ? CUPS_SIDES_TWO_SIDED_LANDSCAPE : CUPS_SIDES_TWO_SIDED_PORTRAIT,
					     num, options);
		else
			num = cupsAddOption (CUPS_SIDES, CUPS_SIDES_ONE_SIDED, num, options);
	}

	return num;
}

static gint
gp_transport_cups_close (GnomePrintTransport *gp_transport)
{
	GPTransportCups *transport = GP_TRANSPORT_CUPS (gp_transport);
	cups_option_t *options = NULL;
	gint num_options;
	guchar *title;
	int job_id;

	g_return_val_if_fail (transport->file != NULL, GNOME_PRINT_ERROR_UNKNOWN);

	if (fclose (transport->file) < 0) {
		transport->file = NULL;
		unlink (transport->temp_file);
		g_warning ("Closing output file failed");
		return GNOME_PRINT_ERROR_UNKNOWN;
	}
	transport->file = NULL;

	title = gnome_print_config_get (gp_transport->config,
					(const guchar *) GNOME_PRINT_KEY_DOCUMENT_NAME);
	num_options = get_job_options (gp_transport->config, &options);

	job_id = cupsPrintFile (transport->printer,
				transport->temp_file,
				title ? (const char *) title : "Untitled",
				num_options, options);
	cupsFreeOptions (num_options, options);

	unlink (transport->temp_file);
	g_free (title);

	return job_id > 0 ? GNOME_PRINT_OK : GNOME_PRINT_ERROR_UNKNOWN;
}

static gint
gp_transport_cups_write (GnomePrintTransport *gp_transport, const guchar *buf, gint len)
{
	GPTransportCups *transport = GP_TRANSPORT_CUPS (gp_transport);
	gint remaining;

	g_return_val_if_fail (transport->file != NULL, GNOME_PRINT_ERROR_UNKNOWN);
	g_return_val_if_fail (len >= 0, GNOME_PRINT_ERROR_UNKNOWN);

	remaining = len;
	while (remaining > 0) {
		size_t written = fwrite (buf, 1, (size_t) remaining, transport->file);
		if (written == 0 && ferror (transport->file)) {
			g_warning ("Writing output file failed");
			return GNOME_PRINT_ERROR_UNKNOWN;
		}
		buf += written;
		remaining -= (gint) written;
	}

	return len;
}

static gint
gp_transport_cups_print_file (GnomePrintTransport *gp_transport, const guchar *filename)
{
	GPTransportCups *transport = GP_TRANSPORT_CUPS (gp_transport);
	cups_option_t *options = NULL;
	gint num_options;
	guchar *title;
	int job_id;

	title = gnome_print_config_get (gp_transport->config,
					(const guchar *) GNOME_PRINT_KEY_DOCUMENT_NAME);
	num_options = get_job_options (gp_transport->config, &options);

	job_id = cupsPrintFile (transport->printer,
				(const char *) filename,
				title ? (const char *) title : "Untitled",
				num_options, options);
	cupsFreeOptions (num_options, options);
	g_free (title);

	return job_id > 0 ? GNOME_PRINT_OK : GNOME_PRINT_ERROR_UNKNOWN;
}

G_MODULE_EXPORT GType
gnome_print__transport_get_type (void)
{
	return GP_TYPE_TRANSPORT_CUPS;
}
