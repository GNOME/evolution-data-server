/*
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "evolution-data-server-config.h"

#include "e-test-server-utils.h"

#include <libedataserver/libedataserver.h>

static ETestServerClosure test_closure = { E_TEST_SERVER_NONE, NULL, 0, FALSE, NULL };

static ESource *
create_source (ESourceRegistry *registry)
{
	ESource *scratch_source;
	ESource *created_source;
	const gchar *uid;
	GError *local_error = NULL;

	/* Configure a minimal scratch source. */
	scratch_source = e_source_new (NULL, NULL, &local_error);
	g_assert_no_error (local_error);
	e_source_set_parent (scratch_source, "local-stub");
	e_source_set_display_name (scratch_source, "Test Commit Source");

	/* Note the scratch source UID. */
	uid = e_source_get_uid (scratch_source);

	/* Commit the scratch source. */
	e_source_registry_commit_source_sync (
		registry, scratch_source, NULL, &local_error);
	g_assert_no_error (local_error);

	/* Obtain the newly-created source from the registry. */
	created_source = e_source_registry_ref_source (registry, uid);

	/* Discard the scratch source. */
	g_clear_object (&scratch_source);

	return created_source;
}

static gboolean
remove_source (ESourceRegistry *registry,
               ESource *source)
{
	ESource *removed_source;
	const gchar *uid;
	gboolean success;
	GError *local_error = NULL;

	if (source == NULL)
		return FALSE;

	/* Request the source be removed. */
	e_source_remove_sync (source, NULL, &local_error);
	g_assert_no_error (local_error);

	/* Verify the registry no longer has the source. */
	uid = e_source_get_uid (source);
	removed_source = e_source_registry_ref_source (registry, uid);
	success = (removed_source == NULL);
	g_clear_object (&removed_source);

	return success;
}

static gboolean
test_create_source_idle_cb (gpointer user_data)
{
	ETestServerFixture *fixture = user_data;
	ESource *source;

	source = create_source (fixture->registry);

	if (source == NULL)
		g_test_fail ();

	g_clear_object (&source);

	g_main_loop_quit (fixture->loop);

	return G_SOURCE_REMOVE;
}

static gboolean
test_remove_source_idle_cb (gpointer user_data)
{
	ETestServerFixture *fixture = user_data;
	ESource *source;

	source = create_source (fixture->registry);

	if (!remove_source (fixture->registry, source))
		g_test_fail ();

	g_clear_object (&source);

	g_main_loop_quit (fixture->loop);

	return G_SOURCE_REMOVE;
}

static void
test_create_source (ETestServerFixture *fixture,
                    gconstpointer user_data)
{
	g_test_bug ("685986");
	g_idle_add (test_create_source_idle_cb, fixture);
	g_main_loop_run (fixture->loop);
}

static void
test_remove_source (ETestServerFixture *fixture,
                    gconstpointer user_data)
{
	g_test_bug ("710668");
	g_idle_add (test_remove_source_idle_cb, fixture);
	g_main_loop_run (fixture->loop);
}

static gboolean
test_remove_source_dbus_handlers_idle_cb (gpointer user_data)
{
	ETestServerFixture *fixture = user_data;
	GDBusObject *dbus_object;
	ESource *source;

	source = create_source (fixture->registry);
	g_assert_nonnull (source);

	dbus_object = e_source_ref_dbus_object (source);
	g_assert_nonnull (dbus_object);

	g_assert_true (remove_source (fixture->registry, source));
	g_assert_null (e_source_ref_dbus_object (source));

	/* The ESource must not keep any handler on the D-Bus object it dropped */
	g_assert_cmpuint (g_signal_handler_find (dbus_object, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, source), ==, 0);

	g_clear_object (&dbus_object);
	g_clear_object (&source);

	g_main_loop_quit (fixture->loop);

	return G_SOURCE_REMOVE;
}

static void
test_remove_source_dbus_handlers (ETestServerFixture *fixture,
                                  gconstpointer user_data)
{
	g_idle_add (test_remove_source_dbus_handlers_idle_cb, fixture);
	g_main_loop_run (fixture->loop);
}

static gboolean
test_source_groups_idle_cb (gpointer user_data)
{
	ETestServerFixture *fixture = user_data;
	ESource *scratch_source;
	ESource *created_source;
	ESourceExtension *extension;
	const gchar * const calendar_groups[] = { "Work", "Private", NULL };
	const gchar * const book_groups[] = { "Friends", "Family", NULL };
	const gchar *uid;
	GError *local_error = NULL;

	/* Configure a minimal scratch source with Calendar extension. */
	scratch_source = e_source_new (NULL, NULL, &local_error);
	g_assert_no_error (local_error);
	e_source_set_parent (scratch_source, "local-stub");
	e_source_set_display_name (scratch_source, "Test Groups Source");

	extension = e_source_get_extension (scratch_source, E_SOURCE_EXTENSION_CALENDAR);
	g_assert_nonnull (extension);

	/* Verify initially empty/NULL. */
	g_assert_null (e_source_selectable_get_groups (E_SOURCE_SELECTABLE (extension)));

	/* Set groups. */
	e_source_selectable_set_groups (E_SOURCE_SELECTABLE (extension), calendar_groups);
	g_assert_cmpstrv (e_source_selectable_get_groups (E_SOURCE_SELECTABLE (extension)), calendar_groups);

	uid = e_source_get_uid (scratch_source);

	/* Commit the scratch source. */
	e_source_registry_commit_source_sync (fixture->registry, scratch_source, NULL, &local_error);
	g_assert_no_error (local_error);

	/* Obtain the newly-created source from the registry. */
	created_source = e_source_registry_ref_source (fixture->registry, uid);
	g_assert_nonnull (created_source);
	g_assert_true (scratch_source != created_source);

	extension = e_source_get_extension (created_source, E_SOURCE_EXTENSION_CALENDAR);
	g_assert_nonnull (extension);

	/* Verify the groups property was successfully serialized, deserialized, and loaded. */
	g_assert_cmpstrv (e_source_selectable_get_groups (E_SOURCE_SELECTABLE (extension)), calendar_groups);

	/* Clean up. */
	remove_source (fixture->registry, created_source);
	g_clear_object (&created_source);
	g_clear_object (&scratch_source);

	/* Configure a minimal scratch source with Address Book extension. */
	scratch_source = e_source_new (NULL, NULL, &local_error);
	g_assert_no_error (local_error);
	e_source_set_parent (scratch_source, "local-stub");
	e_source_set_display_name (scratch_source, "Test Groups Address Book");

	extension = e_source_get_extension (scratch_source, E_SOURCE_EXTENSION_ADDRESS_BOOK);
	g_assert_nonnull (extension);

	/* Verify initially empty/NULL. */
	g_assert_null (e_source_address_book_get_groups (E_SOURCE_ADDRESS_BOOK (extension)));

	/* Set groups. */
	e_source_address_book_set_groups (E_SOURCE_ADDRESS_BOOK (extension), book_groups);
	g_assert_cmpstrv (e_source_address_book_get_groups (E_SOURCE_ADDRESS_BOOK (extension)), book_groups);

	uid = e_source_get_uid (scratch_source);

	/* Commit the scratch source. */
	e_source_registry_commit_source_sync (fixture->registry, scratch_source, NULL, &local_error);
	g_assert_no_error (local_error);

	/* Obtain the newly-created source from the registry. */
	created_source = e_source_registry_ref_source (fixture->registry, uid);
	g_assert_nonnull (created_source);
	g_assert_true (scratch_source != created_source);

	extension = e_source_get_extension (created_source, E_SOURCE_EXTENSION_ADDRESS_BOOK);
	g_assert_nonnull (extension);

	/* Verify the groups property was successfully serialized, deserialized, and loaded. */
	g_assert_cmpstrv (e_source_address_book_get_groups (E_SOURCE_ADDRESS_BOOK (extension)), book_groups);

	/* Clean up. */
	remove_source (fixture->registry, created_source);
	g_clear_object (&created_source);
	g_clear_object (&scratch_source);

	g_main_loop_quit (fixture->loop);

	return G_SOURCE_REMOVE;
}

static void
test_source_groups (ETestServerFixture *fixture,
                    gconstpointer user_data)
{
	g_idle_add (test_source_groups_idle_cb, fixture);
	g_main_loop_run (fixture->loop);
}

static void
test_source_changed_cb (ESource *source,
                        gpointer user_data)
{
	gboolean *changed = user_data;

	*changed = TRUE;
}

static gboolean
test_reload_interfaces_idle_cb (gpointer user_data)
{
	ETestServerFixture *fixture = user_data;
	GDBusConnection *connection;
	GDBusObject *old_dbus_object;
	GDBusObject *new_dbus_object = NULL;
	GDBusInterface *interface;
	GVariant *result;
	ESource *source;
	gboolean changed = FALSE;
	gulong handler_id;
	gint64 end_time;
	GError *local_error = NULL;

	source = create_source (fixture->registry);
	g_assert_nonnull (source);

	old_dbus_object = e_source_ref_dbus_object (source);
	g_assert_nonnull (old_dbus_object);

	/* Restart the registry service */
	connection = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, &local_error);
	g_assert_no_error (local_error);

	result = g_dbus_connection_call_sync (connection, SOURCES_DBUS_SERVICE_NAME,
		"/org/gnome/evolution/dataserver/SourceManager", "org.gnome.evolution.dataserver.SourceManager",
		"Reload", NULL, NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, &local_error);
	g_assert_no_error (local_error);
	g_variant_unref (result);

	end_time = g_get_monotonic_time () + 10 * G_USEC_PER_SEC;
	while (g_get_monotonic_time () < end_time) {
		new_dbus_object = e_source_ref_dbus_object (source);
		if (new_dbus_object && new_dbus_object != old_dbus_object)
			break;
		g_clear_object (&new_dbus_object);
		g_main_context_iteration (NULL, FALSE);
		g_usleep (10000);
	}

	g_assert_nonnull (new_dbus_object);
	g_assert_true (new_dbus_object != old_dbus_object);

	while (g_main_context_iteration (NULL, FALSE)) {
	}

	handler_id = g_signal_connect (source, "changed", G_CALLBACK (test_source_changed_cb), &changed);

	interface = g_dbus_object_get_interface (new_dbus_object, "org.gnome.evolution.dataserver.Source");
	g_assert_nonnull (interface);

	g_signal_emit_by_name (new_dbus_object, "interface-added", interface);

	end_time = g_get_monotonic_time () + 2 * G_USEC_PER_SEC;
	while (!changed && g_get_monotonic_time () < end_time) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (10000);
	}

	g_signal_handler_disconnect (source, handler_id);

	g_assert_true (changed);

	g_assert_true (remove_source (fixture->registry, source));

	g_clear_object (&interface);
	g_clear_object (&new_dbus_object);
	g_clear_object (&old_dbus_object);
	g_clear_object (&connection);
	g_clear_object (&source);

	g_main_loop_quit (fixture->loop);

	return G_SOURCE_REMOVE;
}

static void
test_reload_interfaces (ETestServerFixture *fixture,
                        gconstpointer user_data)
{
	g_idle_add (test_reload_interfaces_idle_cb, fixture);
	g_main_loop_run (fixture->loop);
}

gint
main (gint argc,
      gchar **argv)
{
	gint retval;

	g_test_init (&argc, &argv, NULL);
	g_test_bug_base ("http://bugzilla.gnome.org/");

	g_test_add (
		"/e-source-registry-test/CreateSource",
		ETestServerFixture, &test_closure,
		e_test_server_utils_setup,
		test_create_source,
		e_test_server_utils_teardown);

	g_test_add (
		"/e-source-registry-test/RemoveSource",
		ETestServerFixture, &test_closure,
		e_test_server_utils_setup,
		test_remove_source,
		e_test_server_utils_teardown);

	g_test_add (
		"/e-source-registry-test/RemoveSourceDBusHandlers",
		ETestServerFixture, &test_closure,
		e_test_server_utils_setup,
		test_remove_source_dbus_handlers,
		e_test_server_utils_teardown);

	g_test_add (
		"/e-source-registry-test/SourceGroups",
		ETestServerFixture, &test_closure,
		e_test_server_utils_setup,
		test_source_groups,
		e_test_server_utils_teardown);

	g_test_add (
		"/e-source-registry-test/ReloadInterfaces",
		ETestServerFixture, &test_closure,
		e_test_server_utils_setup,
		test_reload_interfaces,
		e_test_server_utils_teardown);

	retval = e_test_server_utils_run (argc, argv);

	/* XXX Something is leaking a GDBusConnection reference.
	 *     Leave this disabled until I can track it down. */
	/* g_object_unref (closure.test_dbus); */

	return retval;
}
