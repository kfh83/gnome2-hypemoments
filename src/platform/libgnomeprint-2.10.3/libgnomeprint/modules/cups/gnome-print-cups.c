/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 *  gnome-print-cups.c: CUPS backend using libcups2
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

#include <config.h>
#include <glib.h>
#include <gmodule.h>
#include <string.h>

#include <cups/cups.h>

#include <libgnomeprint/gnome-print-module.h>
#include <libgnomeprint/gpa/gpa-model.h>
#include <libgnomeprint/gpa/gpa-printer.h>
#include <libgnomeprint/gpa/gpa-option.h>
#include <libgnomeprint/gpa/gpa-settings.h>
#include <libgnomeprint/gpa/gpa-state.h>
#include <libgnomeprint/gpa/gpa-utils.h>

#include "libgnomeprint/gnome-print-i18n.h"

static GModule *module_handle = NULL;

/* Argument order: escaped id, escaped display name */
static const gchar *model_xml_template =
"<?xml version=\"1.0\"?>"
"<Model Id=\"%s\" Version=\"1.0\">"
"  <Name>%s</Name>"
"  <ModelVersion>0.0.1</ModelVersion>"
"  <Options>"
"    <Option Id=\"Transport\">"
"      <Option Id=\"Backend\" Type=\"List\" Default=\"CUPS\">"
"        <Item Id=\"CUPS\">"
"          <Name>CUPS</Name>"
"          <Key Id=\"Module\" Value=\"libgnomeprintcups.so\"/>"
"        </Item>"
"      </Option>"
"    </Option>"
"    <Option Id=\"Output\">"
"      <Option Id=\"Media\">"
"        <Option Id=\"PhysicalOrientation\" Type=\"List\" Default=\"R0\">"
"          <Fill Ref=\"Globals.Media.PhysicalOrientation\"/>"
"        </Option>"
"        <Key Id=\"Margins\">"
"          <Key Id=\"Left\" Value=\"0\"/>"
"          <Key Id=\"Right\" Value=\"0\"/>"
"          <Key Id=\"Top\" Value=\"0\"/>"
"          <Key Id=\"Bottom\" Value=\"0\"/>"
"        </Key>"
"      </Option>"
"      <Option Id=\"Job\">"
"        <Option Id=\"NumCopies\" Type=\"String\" Default=\"1\"/>"
"        <Option Id=\"NonCollatedCopiesHW\" Type=\"String\" Default=\"true\"/>"
"        <Option Id=\"CollatedCopiesHW\" Type=\"String\" Default=\"false\"/>"
"        <Option Id=\"Collate\" Type=\"String\" Default=\"false\"/>"
"        <Option Id=\"PrintToFile\" Type=\"String\" Default=\"false\" Locked=\"true\"/>"
"        <Option Id=\"FileName\" Type=\"String\" Default=\"output.ps\"/>"
"      </Option>"
"    </Option>"
"  </Options>"
"</Model>";

/* Argument order: escaped id */
static const gchar *model_unknown_xml_template =
"<?xml version=\"1.0\"?>"
"<Model Id=\"%s\" Version=\"1.0\">"
"  <Name>Unavailable PPD File</Name>"
"  <ModelVersion>0.0.1</ModelVersion>"
"  <Options>"
"    <Option Id=\"Transport\">"
"      <Option Id=\"Backend\" Type=\"List\" Default=\"CUPS\">"
"        <Item Id=\"CUPS\">"
"          <Name>CUPS</Name>"
"          <Key Id=\"Module\" Value=\"libgnomeprintcups.so\"/>"
"        </Item>"
"      </Option>"
"    </Option>"
"    <Option Id=\"Output\">"
"      <Option Id=\"Media\">"
"        <Option Id=\"PhysicalSize\" Type=\"List\" Default=\"USLetter\">"
"          <Fill Ref=\"Globals.Media.PhysicalSize\"/>"
"        </Option>"
"        <Option Id=\"PhysicalOrientation\" Type=\"List\" Default=\"R0\">"
"          <Fill Ref=\"Globals.Media.PhysicalOrientation\"/>"
"        </Option>"
"        <Key Id=\"Margins\">"
"          <Key Id=\"Left\" Value=\"0\"/>"
"          <Key Id=\"Right\" Value=\"0\"/>"
"          <Key Id=\"Top\" Value=\"0\"/>"
"          <Key Id=\"Bottom\" Value=\"0\"/>"
"        </Key>"
"      </Option>"
"      <Option Id=\"Job\">"
"        <Option Id=\"NumCopies\" Type=\"String\" Default=\"1\"/>"
"        <Option Id=\"NonCollatedCopiesHW\" Type=\"String\" Default=\"true\"/>"
"        <Option Id=\"CollatedCopiesHW\" Type=\"String\" Default=\"false\"/>"
"        <Option Id=\"Collate\" Type=\"String\" Default=\"false\"/>"
"        <Option Id=\"Duplex\" Type=\"String\" Default=\"true\"/>"
"        <Option Id=\"Tumble\" Type=\"String\" Default=\"false\"/>"
"        <Option Id=\"PrintToFile\" Type=\"String\" Default=\"false\" Locked=\"true\"/>"
"        <Option Id=\"FileName\" Type=\"String\" Default=\"output.ps\"/>"
"      </Option>"
"    </Option>"
"  </Options>"
"</Model>";

typedef struct {
	gchar *id;
	gchar *name;
	gint width_pt;
	gint length_pt;
} CupsMediaEntry;

typedef struct {
	gchar *id;
	gchar *name;
} CupsSourceEntry;

typedef struct {
	gchar *model_id;
	gchar *display_name;
	GPtrArray *media;       /* CupsMediaEntry * */
	gchar *default_media;
	GPtrArray *sources;     /* CupsSourceEntry * */
	gchar *default_source;
	gboolean has_duplex;
	gboolean default_duplex;
	gboolean default_tumble;
} CupsModelInfo;

static void
cups_media_entry_free (gpointer p)
{
	CupsMediaEntry *e = p;
	g_free (e->id);
	g_free (e->name);
	g_free (e);
}

static void
cups_source_entry_free (gpointer p)
{
	CupsSourceEntry *e = p;
	g_free (e->id);
	g_free (e->name);
	g_free (e);
}

static void
cups_model_info_free (CupsModelInfo *info)
{
	if (info == NULL)
		return;
	g_free (info->model_id);
	g_free (info->display_name);
	if (info->media != NULL)
		g_ptr_array_unref (info->media);
	g_free (info->default_media);
	if (info->sources != NULL)
		g_ptr_array_unref (info->sources);
	g_free (info->default_source);
	g_free (info);
}

static gint
cups_hundredths_mm_to_points (int value)
{
	if (value <= 0)
		return 0;
	return (gint) (((gdouble) value * 72.0 + 1270.0) / 2540.0);
}

static const gchar *
cups_state_name_from_option (const gchar *state_str)
{
	if (state_str == NULL)
		return _("Ready");

	switch (g_ascii_strtoll (state_str, NULL, 10)) {
	case IPP_PSTATE_IDLE:
		return _("Ready");
	case IPP_PSTATE_PROCESSING:
		return _("Printing");
	case IPP_PSTATE_STOPPED:
		return _("Paused");
	default:
		return _("Unknown");
	}
}

static void
cups_parse_sides_value (const gchar *val, gboolean *duplex, gboolean *tumble)
{
	*duplex = FALSE;
	*tumble = FALSE;

	if (val == NULL)
		return;

	if (g_ascii_strcasecmp (val, CUPS_SIDES_TWO_SIDED_PORTRAIT) == 0 ||
	    g_ascii_strcasecmp (val, "DuplexNoTumble") == 0) {
		*duplex = TRUE;
		*tumble = FALSE;
	} else if (g_ascii_strcasecmp (val, CUPS_SIDES_TWO_SIDED_LANDSCAPE) == 0 ||
		   g_ascii_strcasecmp (val, "DuplexTumble") == 0) {
		*duplex = TRUE;
		*tumble = TRUE;
	}
}

static void
load_cups_hold_types (GPANode *parent)
{
	GPANode *node;

	node = gpa_option_list_new (parent, (const guchar *) "Hold", (const guchar *) "no-hold");
	if (node == NULL)
		return;

	gpa_option_item_new (node, (const guchar *) "weekend", (const guchar *) _("on the weekend"));
	gpa_option_item_new (node, (const guchar *) "third-shift",
			     (const guchar *) _("between midnight and 8 a.m."));
	gpa_option_item_new (node, (const guchar *) "evening",
			     (const guchar *) _("between 6 p.m. and 6 a.m."));
	gpa_option_item_new (node, (const guchar *) "second-shift",
			     (const guchar *) _("between 4 p.m. and midnight"));
	gpa_option_item_new (node, (const guchar *) "day-time",
			     (const guchar *) _("between 6 a.m. and 6 p.m."));
	gpa_option_item_new (node, (const guchar *) "indefinite",
			     (const guchar *) _("when manually released"));
	gpa_option_item_new (node, (const guchar *) "no-hold",
			     (const guchar *) _("immediately"));
}

static GPANode *
load_paper_sizes_from_info (const CupsModelInfo *info, GPANode *parent)
{
	GPANode *node;
	const gchar *def_id;
	guint i;

	if (info->media == NULL || info->media->len == 0)
		return NULL;

	def_id = info->default_media;
	if (def_id == NULL) {
		CupsMediaEntry *first = g_ptr_array_index (info->media, 0);
		def_id = first->id;
	}

	node = gpa_option_list_new (parent, (const guchar *) "PhysicalSize", (const guchar *) def_id);
	if (node == NULL)
		return NULL;

	for (i = 0; i < info->media->len; i++) {
		CupsMediaEntry *m = g_ptr_array_index (info->media, i);
		GPANode *size;
		gchar *width;
		gchar *height;

		size = gpa_option_item_new (node,
					    (const guchar *) m->id,
					    (const guchar *) (m->name ? m->name : m->id));
		if (size == NULL)
			continue;

		width = g_strdup_printf ("%d", m->width_pt);
		height = g_strdup_printf ("%d", m->length_pt);
		gpa_option_key_new (size, (const guchar *) "Width", (const guchar *) width);
		gpa_option_key_new (size, (const guchar *) "Height", (const guchar *) height);
		g_free (width);
		g_free (height);
	}

	gpa_node_reverse_children (node);
	return node;
}

static void
load_paper_sources_from_info (const CupsModelInfo *info, GPANode *parent)
{
	GPANode *node;
	const gchar *def_id;
	guint i;

	if (info->sources == NULL || info->sources->len == 0)
		return;

	def_id = info->default_source;
	if (def_id == NULL) {
		CupsSourceEntry *first = g_ptr_array_index (info->sources, 0);
		def_id = first->id;
	}

	node = gpa_option_list_new (parent, (const guchar *) "PaperSource", (const guchar *) def_id);
	if (node == NULL)
		return;

	for (i = 0; i < info->sources->len; i++) {
		CupsSourceEntry *s = g_ptr_array_index (info->sources, i);
		gpa_option_item_new (node,
				     (const guchar *) s->id,
				     (const guchar *) (s->name ? s->name : s->id));
	}
}

static GPAModel *
get_model_from_info (const CupsModelInfo *info)
{
	GPANode *model;
	GPANode *output;
	GPANode *media;
	GPANode *job;
	gchar *escaped_id;
	gchar *escaped_name;
	gchar *xml;

	model = gpa_model_get_by_id ((const guchar *) info->model_id, TRUE);
	if (model != NULL)
		return GPA_MODEL (model);

	escaped_id = g_markup_escape_text (info->model_id, -1);
	escaped_name = g_markup_escape_text (info->display_name ? info->display_name : info->model_id, -1);
	xml = g_strdup_printf (model_xml_template, escaped_id, escaped_name);
	g_free (escaped_id);
	g_free (escaped_name);

	model = gpa_model_new_from_xml_str ((const char*) (const guchar *) xml);
	g_free (xml);
	if (model == NULL)
		return NULL;

	output = gpa_node_lookup (model, (const guchar *) "Options.Output");
	media = gpa_node_lookup (model, (const guchar *) "Options.Output.Media");
	job = gpa_node_lookup (model, (const guchar *) "Options.Output.Job");

	if (media != NULL)
		load_paper_sizes_from_info (info, media);
	if (output != NULL)
		load_paper_sources_from_info (info, output);
	if (job != NULL) {
		load_cups_hold_types (job);
		if (info->has_duplex) {
			gpa_option_string_new (job, (const guchar *) "Duplex",
					       (const guchar *) (info->default_duplex ? "true" : "false"));
			gpa_option_string_new (job, (const guchar *) "Tumble",
					       (const guchar *) ((info->default_duplex && info->default_tumble) ? "true" : "false"));
		}
	}

	if (output != NULL)
		gpa_node_unref (output);
	if (media != NULL)
		gpa_node_unref (media);
	if (job != NULL)
		gpa_node_unref (job);

	return GPA_MODEL (model);
}

static GPAModel *
get_model_no_ppd (void)
{
	GPANode *model;
	GPANode *media;
	GPANode *job;
	gchar *xml;

	model = gpa_model_get_by_id ((const guchar *) "Cups-unknown-unknown", TRUE);
	if (model != NULL)
		return GPA_MODEL (model);

	xml = g_strdup_printf (model_unknown_xml_template, "Cups-unknown-unknown");
	model = gpa_model_new_from_xml_str ((const char*) (const guchar *) xml);
	g_free (xml);
	if (model == NULL)
		return NULL;

	media = gpa_node_lookup (model, (const guchar *) "Options.Output.Media");
	job = gpa_node_lookup (model, (const guchar *) "Options.Output.Job");

	if (job != NULL)
		load_cups_hold_types (job);

	if (media != NULL)
		gpa_node_unref (media);
	if (job != NULL)
		gpa_node_unref (job);

	return GPA_MODEL (model);
}

static CupsModelInfo *
query_cups_model_info (cups_dest_t *dest)
{
	http_t *http;
	cups_dinfo_t *dinfo;
	char resource[1024];
	const char *make_model;
	CupsModelInfo *info;
	int count, i;
	cups_size_t def_size;
	ipp_attribute_t *attr;
	GHashTable *seen_media;

	http = cupsConnectDest (dest, CUPS_DEST_FLAGS_NONE, 2000, NULL,
				resource, sizeof (resource), NULL, NULL);
	if (http == NULL)
		return NULL;

	dinfo = cupsCopyDestInfo (http, dest);
	if (dinfo == NULL) {
		httpClose (http);
		return NULL;
	}

	make_model = cupsGetOption ("printer-make-and-model", dest->num_options, dest->options);
	if (make_model == NULL || make_model[0] == '\0')
		make_model = dest->name;

	info = g_new0 (CupsModelInfo, 1);
	info->model_id = g_strdup_printf ("Cups-%s", make_model);
	info->display_name = g_strdup (make_model);
	info->media = g_ptr_array_new_with_free_func (cups_media_entry_free);
	info->sources = g_ptr_array_new_with_free_func (cups_source_entry_free);

	seen_media = g_hash_table_new (g_str_hash, g_str_equal);
	count = cupsGetDestMediaCount (http, dest, dinfo, CUPS_MEDIA_FLAGS_DEFAULT);
	for (i = 0; i < count; i++) {
		cups_size_t size;
		const char *localized;
		CupsMediaEntry *entry;

		if (!cupsGetDestMediaByIndex (http, dest, dinfo, i, CUPS_MEDIA_FLAGS_DEFAULT, &size))
			continue;
		if (size.media[0] == '\0' || g_hash_table_contains (seen_media, size.media))
			continue;

		localized = cupsLocalizeDestMedia (http, dest, dinfo, CUPS_MEDIA_FLAGS_DEFAULT, &size);
		entry = g_new0 (CupsMediaEntry, 1);
		entry->id = g_strdup (size.media);
		entry->name = g_strdup (localized ? localized : size.media);
		entry->width_pt = cups_hundredths_mm_to_points (size.width);
		entry->length_pt = cups_hundredths_mm_to_points (size.length);
		g_ptr_array_add (info->media, entry);
		g_hash_table_add (seen_media, entry->id);
	}
	g_hash_table_destroy (seen_media);

	if (cupsGetDestMediaDefault (http, dest, dinfo, CUPS_MEDIA_FLAGS_DEFAULT, &def_size) &&
	    def_size.media[0] != '\0') {
		info->default_media = g_strdup (def_size.media);
	} else {
		const char *opt_media = cupsGetOption ("media", dest->num_options, dest->options);
		if (opt_media == NULL)
			opt_media = cupsGetOption ("PageSize", dest->num_options, dest->options);
		if (opt_media != NULL && opt_media[0] != '\0')
			info->default_media = g_strdup (opt_media);
	}

	attr = cupsFindDestSupported (http, dest, dinfo, CUPS_MEDIA_SOURCE);
	if (attr != NULL) {
		int n = ippGetCount (attr);
		for (i = 0; i < n; i++) {
			const char *val = ippGetString (attr, i, NULL);
			const char *localized;
			CupsSourceEntry *src;

			if (val == NULL || val[0] == '\0')
				continue;
			localized = cupsLocalizeDestValue (http, dest, dinfo, CUPS_MEDIA_SOURCE, val);
			src = g_new0 (CupsSourceEntry, 1);
			src->id = g_strdup (val);
			src->name = g_strdup (localized ? localized : val);
			g_ptr_array_add (info->sources, src);
		}
	}
	attr = cupsFindDestDefault (http, dest, dinfo, CUPS_MEDIA_SOURCE);
	if (attr != NULL) {
		const char *val = ippGetString (attr, 0, NULL);
		if (val != NULL && val[0] != '\0')
			info->default_source = g_strdup (val);
	}

	attr = cupsFindDestSupported (http, dest, dinfo, CUPS_SIDES);
	if (attr != NULL && ippGetCount (attr) > 1) {
		const char *def_sides = NULL;
		ipp_attribute_t *def_attr = cupsFindDestDefault (http, dest, dinfo, CUPS_SIDES);
		if (def_attr != NULL)
			def_sides = ippGetString (def_attr, 0, NULL);
		if (def_sides == NULL)
			def_sides = cupsGetOption (CUPS_SIDES, dest->num_options, dest->options);
		if (def_sides == NULL)
			def_sides = cupsGetOption ("Duplex", dest->num_options, dest->options);
		info->has_duplex = TRUE;
		cups_parse_sides_value (def_sides, &info->default_duplex, &info->default_tumble);
	}

	cupsFreeDestInfo (dinfo);
	httpClose (http);
	return info;
}

static void
set_printer_state_value (GPAPrinter *printer, const gchar *key, const gchar *value)
{
	GPANode *state;
	GPANode *child;

	state = gpa_printer_get_state (printer);
	if (state == NULL)
		return;
	child = gpa_node_get_child_from_path (state, (const guchar *) key);
	if (child == NULL) {
		child = GPA_NODE (gpa_state_new (key));
		gpa_node_attach (state, child);
		gpa_node_set_value (child, (const guchar *) (value ? value : ""));
	} else {
		gpa_node_set_value (child, (const guchar *) (value ? value : ""));
		gpa_node_unref (child);
	}
}

static void
update_printer_status (GPAPrinter *printer, cups_dest_t *dest)
{
	const char *state_opt = NULL;
	cups_job_t *jobs = NULL;
	int num_jobs = 0;
	gchar *len_str;

	if (dest != NULL)
		state_opt = cupsGetOption ("printer-state", dest->num_options, dest->options);

	set_printer_state_value (printer, "PrinterState", cups_state_name_from_option (state_opt));

	num_jobs = cupsGetJobs (&jobs, (const char *) printer->name, 0, CUPS_WHICHJOBS_ACTIVE);
	if (num_jobs < 0)
		num_jobs = 0;
	if (jobs != NULL)
		cupsFreeJobs (num_jobs, jobs);

	len_str = g_strdup_printf ("%d", num_jobs);
	set_printer_state_value (printer, "QueueLength", len_str);
	g_free (len_str);
}

static gboolean
add_cups_printer (GPAList *printers_list,
		  const gchar *module_path,
		  cups_dest_t *dest)
{
	GPANode *existing;
	CupsModelInfo *info;
	GPAModel *model = NULL;
	GPANode *settings = NULL;
	GPANode *printer = NULL;
	gboolean success = FALSE;
	const char *location;

	existing = gpa_printer_get_by_id ((const guchar *) dest->name);
	if (existing != NULL) {
		gpa_node_unref (existing);
		return TRUE;
	}

	info = query_cups_model_info (dest);
	if (info != NULL && info->media->len > 0) {
		model = get_model_from_info (info);
	} else {
		model = get_model_no_ppd ();
	}

	if (model == NULL) {
		g_warning ("Couldn't create model for %s", dest->name);
		goto out;
	}

	settings = gpa_settings_new (model, (const guchar *) "Default", (const guchar *) "SetIdFromCups");
	if (settings == NULL) {
		g_warning ("Couldn't create settings for %s", dest->name);
		goto out;
	}

	printer = gpa_printer_new_stub (dest->name, dest->name, module_path);
	if (printer != NULL && gpa_node_verify (printer)) {
		if (info != NULL && info->default_media != NULL) {
			gpa_node_set_path_value (settings,
						 (const guchar *) "Output.Media.PhysicalSize",
						 (const guchar *) info->default_media);
		}
		success = gpa_printer_complete_stub (GPA_PRINTER (printer),
						     model,
						     GPA_SETTINGS (settings));
		if (success) {
			gpa_list_prepend (printers_list, printer);
			if (dest->is_default)
				gpa_list_set_default (printers_list, printer);
		}
	} else {
		g_warning ("The CUPS printer %s could not be created", dest->name);
		my_gpa_node_unref (printer);
		goto out;
	}

	if (success) {
		location = cupsGetOption ("printer-location", dest->num_options, dest->options);
		set_printer_state_value (GPA_PRINTER (printer), "Location", location);
		update_printer_status (GPA_PRINTER (printer), dest);
	}

out:
	if (!success) {
		if (model != NULL)
			my_gpa_node_unref (GPA_NODE (model));
		if (settings != NULL)
			my_gpa_node_unref (settings);
	}
	cups_model_info_free (info);
	return success;
}

static void
gnome_print_cups_printer_list_append (gpointer printers_list,
				      const gchar *module_path)
{
	cups_dest_t *dests = NULL;
	int num_dests;
	int i;

	g_return_if_fail (printers_list != NULL);
	g_return_if_fail (GPA_IS_LIST (printers_list));

	if (module_handle == NULL)
		module_handle = g_module_open (module_path, G_MODULE_BIND_LAZY);

	num_dests = cupsGetDests (&dests);
	for (i = 0; i < num_dests; i++) {
		if (dests[i].instance != NULL)
			continue;
		add_cups_printer (GPA_LIST (printers_list), module_path, &dests[i]);
	}
	if (dests != NULL)
		cupsFreeDests (num_dests, dests);
}

static gboolean
poll_printer_cb (gpointer user_data)
{
	GPAPrinter *printer = GPA_PRINTER (user_data);
	cups_dest_t *dest;

	dest = cupsGetNamedDest (CUPS_HTTP_DEFAULT, (const char *) printer->name, NULL);
	update_printer_status (printer, dest);
	if (dest != NULL)
		cupsFreeDests (1, dest);

	return TRUE;
}

static void
remove_poll_source (gpointer data)
{
	guint id = GPOINTER_TO_UINT (data);
	if (id != 0)
		g_source_remove (id);
}

G_MODULE_EXPORT void gpa_module_polling (GPAPrinter *printer, gboolean polling);
G_MODULE_EXPORT void gpa_module_load_data (GPAPrinter *printer);
G_MODULE_EXPORT gboolean gpa_module_init (GpaModuleInfo *info);

G_MODULE_EXPORT void
gpa_module_polling (GPAPrinter *printer, gboolean polling)
{
	g_return_if_fail (GPA_IS_PRINTER (printer));

	if (polling) {
		if (g_object_get_data (G_OBJECT (printer), "cups-poll-id") == NULL) {
			guint id;
			poll_printer_cb (printer);
			id = g_timeout_add_seconds (5, poll_printer_cb, printer);
			g_object_set_data_full (G_OBJECT (printer), "cups-poll-id",
						GUINT_TO_POINTER (id), remove_poll_source);
		}
	} else {
		g_object_set_data (G_OBJECT (printer), "cups-poll-id", NULL);
	}
}

G_MODULE_EXPORT void
gpa_module_load_data (GPAPrinter *printer)
{
}

G_MODULE_EXPORT gboolean
gpa_module_init (GpaModuleInfo *info)
{
	info->printer_list_append = gnome_print_cups_printer_list_append;
	return TRUE;
}
