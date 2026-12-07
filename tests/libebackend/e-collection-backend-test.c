/*
 * SPDX-FileCopyrightText: (C) 2026 Tobias Mueller <muelli@cryptobitch.de>
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "evolution-data-server-config.h"

#include <glib/gstdio.h>

#include <libebackend/libebackend.h>

#define PERMISSIONS (E_SOURCE_PERMISSION_REMOVABLE | E_SOURCE_PERMISSION_WRITABLE)

static const gchar *collection_data =
	"[Data Source]\nDisplayName=Google\nEnabled=true\nParent=\n"
	"[Collection]\nBackendName=google\nCalendarEnabled=false\n"
	"ContactsEnabled=false\nMailEnabled=true\nIdentity=user@example.com\n"
	"[Authentication]\nUser=user@example.com\nMethod=OAuth2\nHost=www.google.com\n";

static const gchar *child_data =
	"[Data Source]\nDisplayName=Calendar\nEnabled=true\nParent=google-collection\n"
	"[Calendar]\nBackendName=caldav\n"
	"[Authentication]\nUser=user@example.com\nMethod=OAuth2\nHost=www.google.com\n";

typedef struct _TestData {
	ESourceRegistryServer *server;
	const gchar *dir;
	GFile *collection_file;
	ESource *child;
} TestData;

static gboolean
has_oauth2_support_handler (ESource *source)
{
	return g_signal_has_handler_pending (source,
		g_signal_lookup ("notify", G_TYPE_OBJECT),
		g_quark_from_string ("oauth2-support"), FALSE);
}

static gboolean
quit_server_cb (gpointer user_data)
{
	e_dbus_server_quit (user_data, E_DBUS_SERVER_EXIT_NORMAL);

	return G_SOURCE_REMOVE;
}

/* A new collection with the same UID adopts the orphan, which makes it
 * notify "oauth2-support"; the registry does this when the collection
 * file is deleted and created again. */
static gboolean
add_collection_again_cb (gpointer user_data)
{
	TestData *data = user_data;
	ESource *source;
	GError *local_error = NULL;

	g_assert_false (has_oauth2_support_handler (data->child));

	source = e_source_registry_server_load_file (data->server, data->collection_file, PERMISSIONS, &local_error);
	g_assert_no_error (local_error);
	g_assert_nonnull (source);
	g_object_unref (source);

	g_idle_add_full (G_PRIORITY_LOW, quit_server_cb, data->server, NULL);

	return G_SOURCE_REMOVE;
}

/* Removing the collection frees its backend and keeps the child as an orphan */
static gboolean
remove_collection_cb (gpointer user_data)
{
	TestData *data = user_data;
	ESource *source;

	data->child = e_source_registry_server_ref_source (data->server, "google-collection-calendar");
	g_assert_nonnull (data->child);
	g_assert_true (has_oauth2_support_handler (data->child));

	source = e_source_registry_server_ref_source (data->server, "google-collection");
	g_assert_nonnull (source);
	e_source_registry_server_remove_source (data->server, source);
	g_object_unref (source);

	g_idle_add_full (G_PRIORITY_LOW, add_collection_again_cb, data, NULL);

	return G_SOURCE_REMOVE;
}

static void
load_sources_cb (ESourceRegistryServer *server,
		 GDBusConnection *connection,
		 gpointer user_data)
{
	TestData *data = user_data;
	GError *local_error = NULL;

	e_source_registry_server_load_directory (server, data->dir, PERMISSIONS, &local_error);
	g_assert_no_error (local_error);

	/* After the backend populated the collection, which is also a low priority idle */
	g_idle_add_full (G_PRIORITY_LOW, remove_collection_cb, data, NULL);
}

static void
test_add_collection_again_with_orphan (void)
{
	TestData data = { 0, };
	GTestDBus *bus;
	gchar *dir, *collection_filename, *child_filename;
	GError *local_error = NULL;

	dir = g_dir_make_tmp ("e-collection-backend-test-XXXXXX", &local_error);
	g_assert_no_error (local_error);

	collection_filename = g_build_filename (dir, "google-collection.source", NULL);
	child_filename = g_build_filename (dir, "google-collection-calendar.source", NULL);

	g_assert_true (g_file_set_contents (collection_filename, collection_data, -1, NULL));
	g_assert_true (g_file_set_contents (child_filename, child_data, -1, NULL));

	bus = g_test_dbus_new (G_TEST_DBUS_NONE);
	g_test_dbus_up (bus);

	data.server = E_SOURCE_REGISTRY_SERVER (e_source_registry_server_new ());
	data.dir = dir;
	data.collection_file = g_file_new_for_path (collection_filename);

	g_signal_connect (data.server, "bus-acquired", G_CALLBACK (load_sources_cb), &data);

	g_assert_cmpint (e_dbus_server_run (E_DBUS_SERVER (data.server), FALSE), ==, E_DBUS_SERVER_EXIT_NORMAL);
	g_assert_nonnull (data.child);

	g_object_unref (data.child);
	g_object_unref (data.collection_file);
	g_object_unref (data.server);

	g_test_dbus_down (bus);
	g_object_unref (bus);

	g_unlink (collection_filename);
	g_unlink (child_filename);
	g_rmdir (dir);
	g_free (collection_filename);
	g_free (child_filename);
	g_free (dir);
}

gint
main (gint argc,
      gchar **argv)
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/ECollectionBackend/AddCollectionAgainWithOrphan", test_add_collection_again_with_orphan);

	return g_test_run ();
}
