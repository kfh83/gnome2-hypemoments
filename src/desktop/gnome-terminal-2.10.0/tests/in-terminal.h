#ifndef IN_TERMINAL_H
#define IN_TERMINAL_H

#include "terminal.h"
#include "terminal-screen.h"
#include "terminal-widget.h"
#include "terminal-window.h"
#include <vte/vte.h>

/* A test that runs inside a terminal of its own */
typedef struct {
	void (*test) (void);   /* called once the first window is up */
	const char *arguments; /* the terminal's command line without the program's name */
} TerminalTest;

void run_terminal_test (gconstpointer data);

#define ADD_TEST(path, test, arguments) \
	do { \
		static const TerminalTest terminal_test = { test, arguments }; \
		g_test_add_data_func (path, &terminal_test, run_terminal_test); \
	} while (0)

/* Prepares the private settings. Call it after g_test_init(). */
void load_schemas (void);

#define WAIT_FOR(condition) \
	for (gint64 wait_end = g_get_monotonic_time () + 20 * G_USEC_PER_SEC; !(condition);) { \
		if (g_get_monotonic_time () > wait_end) \
			g_error ("%s:%d: waited too long for: %s", __FILE__, __LINE__, #condition); \
		run_main_loop (20); \
	}

/* Handles events for at least this long. */
void run_main_loop (guint milliseconds);

/* The open terminal windows, the oldest first. Free the list. */
GList *terminal_windows (void);
guint count_windows (void);
TerminalWindow *first_window (void);
TerminalScreen *first_screen (void);

/* The text on the screen of the first window's active tab */
char *screen_text (void);
gboolean screen_has (const char *text);

/* Reads a file of the test's home folder, or returns NULL when it is missing or empty. */
char *home_file (const char *name);

/* Finds the open dialog with this title. */
GtkWidget *find_dialog (const char *title);

/* Finds a widget by the name it has in the glade file. */
GtkWidget *find_glade_widget (GtkWidget *dialog, const char *name);

/* Chooses an item of a window's menus by its label.
 * label_in_submenu: the item to choose below that one, or NULL
 */
void choose_menu_item (TerminalWindow *window, const char *label, const char *label_in_submenu);

#endif
