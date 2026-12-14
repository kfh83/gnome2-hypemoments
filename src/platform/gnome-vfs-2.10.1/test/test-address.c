/* IPv4 and IPv6 addresses keep their value through each conversion. */
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <libgnomevfs/gnome-vfs-address.h>

static void
check_address (const char *string, int family)
{
	GnomeVFSAddress *address, *from_sockaddr, *copy;
	struct sockaddr *sa;
	char *result;
	int len = 0;

	address = gnome_vfs_address_new_from_string (string);
	g_assert_nonnull (address);
	g_assert_cmpint (gnome_vfs_address_get_family_type (address), ==, family);

	sa = gnome_vfs_address_get_sockaddr (address, 8080, &len);
	g_assert_nonnull (sa);
	g_assert_cmpint (sa->sa_family, ==, family);

	from_sockaddr = gnome_vfs_address_new_from_sockaddr (sa, len);
	g_assert_nonnull (from_sockaddr);
	copy = gnome_vfs_address_dup (from_sockaddr);
	result = gnome_vfs_address_to_string (copy);
	g_assert_cmpstr (result, ==, string);

	g_free (result);
	g_free (sa);
	gnome_vfs_address_free (copy);
	gnome_vfs_address_free (from_sockaddr);
	gnome_vfs_address_free (address);
}

int
main (void)
{
	check_address ("192.0.2.1", AF_INET);
	check_address ("2001:db8::1", AF_INET6);
	return 0;
}
