/* A module that gnome_program_module_load() finds by its short name. */
#include <libgnome/libgnome.h>

extern const GnomeModuleInfo dynamic_module_info;

const GnomeModuleInfo dynamic_module_info = {
	.name = "test-module",
	.version = "1.0",
	.description = "Test module",
};
