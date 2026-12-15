#include <config.h>
#include <glib.h>
#include <string>
#include <vector>
#include "Alphabet/AlphIO.h"
#include "Alphabet/Alphabet.h"
#include "ColourIO.h"

int
main (void)
{
	std::string sys_dir = std::string (SYS_RC_DIR) + "/";
	std::vector<std::string> files;
	files.push_back ("alphabet.english.xml");

	Dasher::CAlphIO alph_io (sys_dir, sys_dir, files);
	std::vector<std::string> names;
	alph_io.GetAlphabets (&names);
	g_assert_cmpuint (names.size (), >, 0);

	Dasher::CAlphabet alphabet (alph_io.GetInfo (""));
	g_assert_cmpint (alphabet.GetNumberSymbols (), >, 10);

	std::vector<std::string> cfiles;
	cfiles.push_back ("colour.xml");
	Dasher::CColourIO colour_io (sys_dir, sys_dir, cfiles);
	std::vector<std::string> cnames;
	colour_io.GetColours (&cnames);
	g_assert_cmpuint (cnames.size (), >, 0);

	return 0;
}
