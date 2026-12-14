/* Prints the file that GTK takes for each icon name in a theme: find-icons <theme> <name>... */
#include <stdio.h>
#include <gtk/gtk.h>

int
main (int argc, char **argv)
{
	GtkIconTheme *theme;
	int i;

	gtk_init (&argc, &argv);
	if (argc < 2)
		return 2;
	theme = gtk_icon_theme_new ();
	gtk_icon_theme_set_custom_theme (theme, argv[1]);
	for (i = 2; i < argc; i++) {
		GtkIconInfo *icon = gtk_icon_theme_lookup_icon (theme, argv[i], 16, 0);

		puts (icon ? gtk_icon_info_get_filename (icon) : "none");
		if (icon)
			gtk_icon_info_free (icon);
	}
	g_object_unref (theme);
	return 0;
}
