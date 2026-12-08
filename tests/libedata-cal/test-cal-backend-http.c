/*
 * SPDX-FileCopyrightText: (C) 2026 Red Hat (www.redhat.com)
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "evolution-data-server-config.h"

#include <string.h>

#include <libedata-cal/libedata-cal.h>
#include <libsoup/soup.h>

#include "e-test-server-utils.h"

#include "e-cal-backend-http.h"

#define TEST_UID "test-uid-1@example.com"

static const gchar *ical_before =
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"CALSCALE:GREGORIAN\r\n"
	"METHOD:PUBLISH\r\n"
	"X-WR-CALNAME:Test EDS\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261212T130000Z\r\n"
	"DTEND:20261212T160000Z\r\n"
	"SEQUENCE:0\r\n"
	"RRULE:FREQ=WEEKLY\r\n"
	"DTSTAMP:20261207T140229Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"END:VCALENDAR\r\n";

static const gchar *ical_after =
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"CALSCALE:GREGORIAN\r\n"
	"METHOD:PUBLISH\r\n"
	"X-WR-CALNAME:Test EDS\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261212T130000Z\r\n"
	"DTEND:20261212T160000Z\r\n"
	"SEQUENCE:0\r\n"
	"RRULE:FREQ=WEEKLY\r\n"
	"DTSTAMP:20261207T140229Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261213T130000Z\r\n"
	"DTEND:20261213T160000Z\r\n"
	"SEQUENCE:1\r\n"
	"RECURRENCE-ID:20261212T130000Z\r\n"
	"DTSTAMP:20261207T140319Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"END:VCALENDAR\r\n";

static const gchar *ical_after_changed =
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"CALSCALE:GREGORIAN\r\n"
	"METHOD:PUBLISH\r\n"
	"X-WR-CALNAME:Test EDS\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261212T130000Z\r\n"
	"DTEND:20261212T160000Z\r\n"
	"SEQUENCE:0\r\n"
	"RRULE:FREQ=WEEKLY\r\n"
	"DTSTAMP:20261207T140229Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261214T130000Z\r\n"
	"DTEND:20261214T160000Z\r\n"
	"SEQUENCE:2\r\n"
	"RECURRENCE-ID:20261212T130000Z\r\n"
	"DTSTAMP:20261207T140419Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"END:VCALENDAR\r\n";

static const gchar *ical_after_more =
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"CALSCALE:GREGORIAN\r\n"
	"METHOD:PUBLISH\r\n"
	"X-WR-CALNAME:Test EDS\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261212T130000Z\r\n"
	"DTEND:20261212T160000Z\r\n"
	"SEQUENCE:0\r\n"
	"RRULE:FREQ=WEEKLY\r\n"
	"DTSTAMP:20261207T140229Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261213T130000Z\r\n"
	"DTEND:20261213T160000Z\r\n"
	"SEQUENCE:1\r\n"
	"RECURRENCE-ID:20261212T130000Z\r\n"
	"DTSTAMP:20261207T140319Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:" TEST_UID "\r\n"
	"DTSTART:20261220T130000Z\r\n"
	"DTEND:20261220T160000Z\r\n"
	"SEQUENCE:1\r\n"
	"RECURRENCE-ID:20261219T130000Z\r\n"
	"DTSTAMP:20261207T140519Z\r\n"
	"STATUS:CONFIRMED\r\n"
	"SUMMARY:edstest\r\n"
	"END:VEVENT\r\n"
	"END:VCALENDAR\r\n";

static const gchar *ical_empty =
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"END:VCALENDAR\r\n";

static const gchar *ical_no_uid =
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"BEGIN:VEVENT\r\n"
	"DTSTART:20261212T130000Z\r\n"
	"DTEND:20261212T160000Z\r\n"
	"DTSTAMP:20261207T140229Z\r\n"
	"SUMMARY:no uid\r\n"
	"END:VEVENT\r\n"
	"END:VCALENDAR\r\n";

static const gchar *ical_two_calendars =
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:uid-a@example.com\r\n"
	"DTSTART:20261212T130000Z\r\n"
	"DTEND:20261212T160000Z\r\n"
	"DTSTAMP:20261207T140229Z\r\n"
	"SUMMARY:event a\r\n"
	"END:VEVENT\r\n"
	"END:VCALENDAR\r\n"
	"BEGIN:VCALENDAR\r\n"
	"VERSION:2.0\r\n"
	"BEGIN:VEVENT\r\n"
	"UID:uid-b@example.com\r\n"
	"DTSTART:20261213T130000Z\r\n"
	"DTEND:20261213T160000Z\r\n"
	"DTSTAMP:20261207T140229Z\r\n"
	"SUMMARY:event b\r\n"
	"END:VEVENT\r\n"
	"END:VCALENDAR\r\n";

typedef struct {
	ETestServerFixture fixture;
	ETestServerClosure tsclosure;
	SoupServer *server;
	GMainContext *server_context;
	GMainLoop *server_loop;
	GThread *server_thread;
	GMutex lock;
	gchar *content;
	gchar *etag;
	gchar *last_if_none_match;
	gint requests;
} HttpTestFixture;

static void
server_handler (SoupServer *server,
		SoupServerMessage *message,
		const gchar *path,
		GHashTable *query,
		gpointer user_data)
{
	HttpTestFixture *fixture = user_data;
	SoupMessageHeaders *request_headers;
	const gchar *if_none_match;
	gchar *content, *etag;

	g_atomic_int_inc (&fixture->requests);

	request_headers = soup_server_message_get_request_headers (message);
	if_none_match = soup_message_headers_get_one (request_headers, "If-None-Match");

	g_mutex_lock (&fixture->lock);
	g_free (fixture->last_if_none_match);
	fixture->last_if_none_match = g_strdup (if_none_match);
	content = g_strdup (fixture->content ? fixture->content : "");
	etag = g_strdup (fixture->etag);
	g_mutex_unlock (&fixture->lock);

	if (etag && g_strcmp0 (if_none_match, etag) == 0) {
		soup_server_message_set_status (message, SOUP_STATUS_NOT_MODIFIED, NULL);
	} else {
		soup_server_message_set_status (message, SOUP_STATUS_OK, NULL);

		if (etag)
			soup_message_headers_replace (soup_server_message_get_response_headers (message), "ETag", etag);

		soup_server_message_set_response (message, "text/calendar", SOUP_MEMORY_COPY, content, strlen (content));
	}

	g_free (content);
	g_free (etag);
}

static gpointer
server_thread_func (gpointer user_data)
{
	HttpTestFixture *fixture = user_data;

	g_main_context_push_thread_default (fixture->server_context);
	g_main_loop_run (fixture->server_loop);
	g_main_context_pop_thread_default (fixture->server_context);

	return NULL;
}

static void
server_start (HttpTestFixture *fixture)
{
	GError *error = NULL;
	gboolean success;

	fixture->server_context = g_main_context_new ();
	g_main_context_push_thread_default (fixture->server_context);

	fixture->server = soup_server_new (NULL, NULL);
	soup_server_add_handler (fixture->server, NULL, server_handler, fixture, NULL);

	success = soup_server_listen_local (fixture->server, 0, 0, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_main_context_pop_thread_default (fixture->server_context);

	fixture->server_loop = g_main_loop_new (fixture->server_context, FALSE);
	fixture->server_thread = g_thread_new ("soup-server", server_thread_func, fixture);
}

static void
server_stop (HttpTestFixture *fixture)
{
	g_main_loop_quit (fixture->server_loop);
	g_thread_join (fixture->server_thread);

	g_main_loop_unref (fixture->server_loop);
	fixture->server_loop = NULL;
	fixture->server_thread = NULL;

	soup_server_disconnect (fixture->server);
	g_clear_object (&fixture->server);

	g_main_context_unref (fixture->server_context);
	fixture->server_context = NULL;
}

static void
server_setup_response (HttpTestFixture *fixture,
		       const gchar *content,
		       const gchar *etag)
{
	g_mutex_lock (&fixture->lock);
	g_free (fixture->content);
	fixture->content = g_strdup (content);
	g_free (fixture->etag);
	fixture->etag = g_strdup (etag);
	g_mutex_unlock (&fixture->lock);
}

static gchar *
server_dup_last_if_none_match (HttpTestFixture *fixture)
{
	gchar *res;

	g_mutex_lock (&fixture->lock);
	res = g_strdup (fixture->last_if_none_match);
	g_mutex_unlock (&fixture->lock);

	return res;
}

static gchar *
server_dup_url (HttpTestFixture *fixture,
		const gchar *path)
{
	GSList *uris, *link;
	GUri *base_uri = NULL;
	gchar *base_string, *url;

	uris = soup_server_get_uris (fixture->server);
	g_assert_nonnull (uris);

	for (link = uris; link; link = link->next) {
		GUri *uri = link->data;
		const gchar *host = uri ? g_uri_get_host (uri) : NULL;

		if (host && strchr (host, '.')) {
			base_uri = uri;
			break;
		}
	}

	if (!base_uri)
		base_uri = uris->data;
	g_assert_nonnull (base_uri);

	base_string = g_uri_to_string (base_uri);
	url = g_strconcat (base_string, path, NULL);
	g_free (base_string);

	g_slist_free_full (uris, (GDestroyNotify) g_uri_unref);

	return url;
}

static gchar *
server_dup_webcal_url (HttpTestFixture *fixture,
		       const gchar *path)
{
	gchar *url, *res;

	url = server_dup_url (fixture, path);
	g_assert_true (g_str_has_prefix (url, "http://"));

	res = g_strconcat ("webcal://", url + strlen ("http://"), NULL);

	g_free (url);

	return res;
}

static ECalMetaBackend *
test_create_backend (HttpTestFixture *fixture,
		     const gchar *uid,
		     const gchar *url)
{
	ECalMetaBackend *backend;
	ESource *source;
	GUri *uri;
	GError *error = NULL;
	gboolean success;

	g_atomic_int_set (&fixture->requests, 0);

	source = e_source_new_with_uid (uid, NULL, &error);
	g_assert_no_error (error);
	g_assert_nonnull (source);

	if (url && *url) {
		uri = g_uri_parse (url, G_URI_FLAGS_NONE, &error);
		g_assert_no_error (error);
		g_assert_nonnull (uri);

		e_source_webdav_set_uri (e_source_get_extension (source, E_SOURCE_EXTENSION_WEBDAV_BACKEND), uri);
		g_uri_unref (uri);
	}

	success = e_source_registry_commit_source_sync (fixture->fixture.registry, source, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	backend = g_object_new (e_cal_backend_http_get_type (),
		"registry", fixture->fixture.registry,
		"source", source,
		"kind", (gulong) I_CAL_VEVENT_COMPONENT,
		NULL);
	g_assert_nonnull (backend);

	e_backend_set_online (E_BACKEND (backend), TRUE);

	g_object_unref (source);

	return backend;
}

static void
test_remove_source (HttpTestFixture *fixture,
		    const gchar *uid)
{
	ESource *source;

	source = e_source_registry_ref_source (fixture->fixture.registry, uid);
	if (source) {
		e_source_remove_sync (source, NULL, NULL);
		g_object_unref (source);
	}
}

static gchar *
test_cache_revision (ECalMetaBackend *backend)
{
	ECalCache *cal_cache;
	gchar *revision;

	cal_cache = e_cal_meta_backend_ref_cache (backend);
	g_assert_nonnull (cal_cache);

	revision = e_cache_dup_revision (E_CACHE (cal_cache));

	g_object_unref (cal_cache);

	return revision;
}

static void
test_refresh_unchanged (ECalMetaBackend *backend)
{
	gchar *revision, *new_revision;
	GError *error = NULL;
	gboolean success;

	revision = test_cache_revision (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	new_revision = test_cache_revision (backend);
	g_assert_cmpstr (new_revision, ==, revision);

	g_free (revision);
	g_free (new_revision);
}

static guint
test_cache_count (ECalMetaBackend *backend,
		  const gchar *uid,
		  GSList **out_components)
{
	ECalCache *cal_cache;
	GSList *components = NULL;
	GError *error = NULL;
	guint count;
	gboolean success;

	cal_cache = e_cal_meta_backend_ref_cache (backend);
	g_assert_nonnull (cal_cache);

	success = e_cal_cache_get_components_by_uid (cal_cache, uid, &components, NULL, &error);

	if (!success && g_error_matches (error, E_CACHE_ERROR, E_CACHE_ERROR_NOT_FOUND)) {
		g_clear_error (&error);
		success = TRUE;
	}

	g_assert_no_error (error);
	g_assert_true (success);

	g_object_unref (cal_cache);

	count = g_slist_length (components);

	if (out_components)
		*out_components = components;
	else
		g_slist_free_full (components, g_object_unref);

	return count;
}

static gboolean
test_collect_uids_cb (ECalCache *cal_cache,
		      const gchar *uid,
		      const gchar *rid,
		      const gchar *revision,
		      const gchar *object,
		      const gchar *extra,
		      guint32 custom_flags,
		      EOfflineState offline_state,
		      gpointer user_data)
{
	GSList **out_uids = user_data;

	if (uid && !rid)
		*out_uids = g_slist_prepend (*out_uids, g_strdup (uid));

	return TRUE;
}

static guint
test_cache_uids (ECalMetaBackend *backend,
		 GSList **out_uids)
{
	ECalCache *cal_cache;
	GSList *uids = NULL;
	guint count;
	gboolean success;

	cal_cache = e_cal_meta_backend_ref_cache (backend);
	g_assert_nonnull (cal_cache);

	success = e_cal_cache_search_with_callback (cal_cache, NULL, test_collect_uids_cb, &uids, NULL, NULL);
	g_assert_true (success);

	g_object_unref (cal_cache);

	count = g_slist_length (uids);

	if (out_uids)
		*out_uids = uids;
	else
		g_slist_free_full (uids, g_free);

	return count;
}

static gboolean
test_uids_contain (GSList *uids,
		   const gchar *uid)
{
	GSList *link;

	for (link = uids; link; link = link->next) {
		if (g_strcmp0 (link->data, uid) == 0)
			return TRUE;
	}

	return FALSE;
}

static ECalComponent *
test_dup_instance (GSList *components,
		   const gchar *rid)
{
	GSList *link;

	for (link = components; link; link = link->next) {
		ECalComponent *component = link->data;
		ECalComponentId *id = e_cal_component_get_id (component);
		gboolean matches = g_strcmp0 (e_cal_component_id_get_rid (id), rid) == 0;

		e_cal_component_id_free (id);

		if (matches)
			return g_object_ref (component);
	}

	return NULL;
}

static gint
test_component_dtstart_day (ECalComponent *component)
{
	ICalComponent *icomp;
	ICalTime *itt;
	gint day = -1;

	icomp = e_cal_component_get_icalcomponent (component);
	itt = icomp ? i_cal_component_get_dtstart (icomp) : NULL;

	if (itt) {
		day = i_cal_time_get_day (itt);
		g_clear_object (&itt);
	}

	return day;
}

static guint
test_count_substrings (const gchar *haystack,
		       const gchar *needle)
{
	const gchar *ptr = haystack;
	guint count = 0;

	while (ptr && (ptr = strstr (ptr, needle))) {
		count++;
		ptr += strlen (needle);
	}

	return count;
}

static gchar *
test_dup_large_ical (guint event_count)
{
	GString *str;
	guint ii;

	str = g_string_new ("BEGIN:VCALENDAR\r\nVERSION:2.0\r\n");

	for (ii = 0; ii < event_count; ii++) {
		g_string_append_printf (str,
			"BEGIN:VEVENT\r\n"
			"UID:large-%u@example.com\r\n"
			"DTSTART:20261212T130000Z\r\n"
			"DTEND:20261212T140000Z\r\n"
			"DTSTAMP:20261207T140229Z\r\n"
			"SEQUENCE:0\r\n"
			"SUMMARY:event %u\r\n"
			"END:VEVENT\r\n", ii, ii);
	}

	g_string_append (str, "END:VCALENDAR\r\n");

	return g_string_free (str, FALSE);
}

static void
test_setup (HttpTestFixture *fixture,
	    gconstpointer user_data)
{
	memset (&fixture->tsclosure, 0, sizeof (ETestServerClosure));
	fixture->tsclosure.type = E_TEST_SERVER_NONE;

	g_mutex_init (&fixture->lock);

	e_test_server_utils_setup (&fixture->fixture, &fixture->tsclosure);

	server_start (fixture);
}

static void
test_teardown (HttpTestFixture *fixture,
	       gconstpointer user_data)
{
	server_stop (fixture);

	g_free (fixture->content);
	g_free (fixture->etag);
	g_free (fixture->last_if_none_match);
	g_mutex_clear (&fixture->lock);

	e_test_server_utils_teardown (&fixture->fixture, &fixture->tsclosure);
}

static void
test_no_uri (HttpTestFixture *fixture,
	     gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GError *error = NULL;
	gboolean success;

	backend = test_create_backend (fixture, "test-http-no-uri", NULL);
	g_assert_nonnull (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_false (success);
	g_assert_error (error, E_CLIENT_ERROR, E_CLIENT_ERROR_OTHER_ERROR);
	g_clear_error (&error);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-no-uri");
}

static void
test_not_writable (HttpTestFixture *fixture,
		   gconstpointer user_data)
{
	ECalMetaBackend *backend;
	ECalComponent *component;
	ECalComponentId *id;
	ICalComponent *icomp;
	GSList *comps = NULL, *ids = NULL, *uids = NULL, *new_components = NULL, *old_components = NULL;
	gchar *url;
	GError *error = NULL;

	url = server_dup_url (fixture, "/calendar.ics");

	backend = test_create_backend (fixture, "test-http-not-writable", url);
	g_assert_nonnull (backend);

	g_assert_false (e_cal_backend_get_writable (E_CAL_BACKEND (backend)));
	g_assert_true (e_cal_backend_is_readonly (E_CAL_BACKEND (backend)));

	icomp = i_cal_component_new_from_string (
		"BEGIN:VEVENT\r\n"
		"UID:new-uid@example.com\r\n"
		"DTSTAMP:20261207T140229Z\r\n"
		"DTSTART:20261212T130000Z\r\n"
		"DTEND:20261212T140000Z\r\n"
		"END:VEVENT\r\n");
	g_assert_nonnull (icomp);

	component = e_cal_component_new_from_icalcomponent (icomp);
	g_assert_nonnull (component);

	comps = g_slist_prepend (comps, component);

	e_cal_backend_sync_create_objects (E_CAL_BACKEND_SYNC (backend), NULL, NULL, comps, 0, &uids, &new_components, &error);
	g_assert_error (error, E_CLIENT_ERROR, E_CLIENT_ERROR_NOT_SUPPORTED);
	g_clear_error (&error);

	e_cal_backend_sync_modify_objects (E_CAL_BACKEND_SYNC (backend), NULL, NULL, comps, E_CAL_OBJ_MOD_ALL, 0, &old_components, &new_components, &error);
	g_assert_error (error, E_CLIENT_ERROR, E_CLIENT_ERROR_NOT_SUPPORTED);
	g_clear_error (&error);

	id = e_cal_component_get_id (component);
	g_assert_nonnull (id);
	ids = g_slist_prepend (ids, id);

	e_cal_backend_sync_remove_objects (E_CAL_BACKEND_SYNC (backend), NULL, NULL, ids, E_CAL_OBJ_MOD_ALL, 0, &old_components, &new_components, &error);
	g_assert_error (error, E_CLIENT_ERROR, E_CLIENT_ERROR_NOT_SUPPORTED);
	g_clear_error (&error);

	g_slist_free_full (ids, (GDestroyNotify) e_cal_component_id_free);
	g_slist_free (comps);
	g_clear_object (&component);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-not-writable");
	g_free (url);
}

static void
test_empty_calendar (HttpTestFixture *fixture,
		     gconstpointer user_data)
{
	ECalMetaBackend *backend;
	gchar *url;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_empty, NULL);

	backend = test_create_backend (fixture, "test-http-empty", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 1);
	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	test_refresh_unchanged (backend);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 2);
	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-empty");
	g_free (url);
}

static void
test_utf8_bom (HttpTestFixture *fixture,
	       gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *uids = NULL;
	gchar *url, *content;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	content = g_strconcat ("\xEF\xBB\xBF", ical_before, NULL);
	server_setup_response (fixture, content, NULL);

	backend = test_create_backend (fixture, "test-http-bom", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_assert_cmpint (test_cache_uids (backend, &uids), ==, 1);
	g_assert_true (test_uids_contain (uids, TEST_UID));
	g_slist_free_full (uids, g_free);

	test_refresh_unchanged (backend);
	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 1);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-bom");
	g_free (content);
	g_free (url);
}

static void
test_missing_uid (HttpTestFixture *fixture,
		  gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *uids = NULL;
	gchar *url, *uid;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_no_uid, NULL);

	backend = test_create_backend (fixture, "test-http-missing-uid", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_assert_cmpint (test_cache_uids (backend, &uids), ==, 1);

	uid = uids->data;
	g_assert_nonnull (uid);
	g_assert_cmpstr (uid, !=, "");

	g_slist_free_full (uids, g_free);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 1);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-missing-uid");
	g_free (url);
}

static void
test_multiple_calendars (HttpTestFixture *fixture,
			 gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *uids = NULL;
	gchar *url;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_two_calendars, NULL);

	backend = test_create_backend (fixture, "test-http-multiple-calendars", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_assert_cmpint (test_cache_uids (backend, &uids), ==, 2);
	g_assert_true (test_uids_contain (uids, "uid-a@example.com"));
	g_assert_true (test_uids_contain (uids, "uid-b@example.com"));
	g_slist_free_full (uids, g_free);

	test_refresh_unchanged (backend);
	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 2);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-multiple-calendars");
	g_free (url);
}

static void
test_bad_content (HttpTestFixture *fixture,
		  gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *uids = NULL;
	gchar *url;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_before, NULL);

	backend = test_create_backend (fixture, "test-http-bad-content", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_assert_cmpint (test_cache_uids (backend, &uids), ==, 1);
	g_assert_true (test_uids_contain (uids, TEST_UID));
	g_slist_free_full (uids, g_free);

	server_setup_response (fixture, "This is not an iCalendar file.\n", NULL);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_false (success);
	g_assert_error (error, G_IO_ERROR, G_IO_ERROR_FAILED);
	g_clear_error (&error);

	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 0);

	server_setup_response (fixture,
		"BEGIN:VEVENT\r\n"
		"UID:not-a-calendar@example.com\r\n"
		"DTSTAMP:20261207T140229Z\r\n"
		"DTSTART:20261212T130000Z\r\n"
		"END:VEVENT\r\n", NULL);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_false (success);
	g_assert_error (error, G_IO_ERROR, G_IO_ERROR_FAILED);
	g_clear_error (&error);

	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 0);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-bad-content");
	g_free (url);
}

static void
test_webcal_uri (HttpTestFixture *fixture,
		 gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *uids = NULL;
	gchar *url;
	GError *error = NULL;
	gboolean success;

	url = server_dup_webcal_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_before, NULL);

	backend = test_create_backend (fixture, "test-http-webcal", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 1);

	g_assert_cmpint (test_cache_uids (backend, &uids), ==, 1);
	g_assert_true (test_uids_contain (uids, TEST_UID));
	g_slist_free_full (uids, g_free);

	test_refresh_unchanged (backend);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 2);
	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 1);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-webcal");
	g_free (url);
}

static void
test_get_object (HttpTestFixture *fixture,
		 gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *calobjs = NULL, *uids = NULL;
	gchar *url, *calobj = NULL;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_after, NULL);

	backend = test_create_backend (fixture, "test-http-get-object", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_assert_cmpint (test_cache_uids (backend, &uids), ==, 1);
	g_assert_true (test_uids_contain (uids, TEST_UID));
	g_slist_free_full (uids, g_free);

	test_refresh_unchanged (backend);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 2);

	e_cal_backend_sync_get_object (E_CAL_BACKEND_SYNC (backend), NULL, NULL, TEST_UID, NULL, &calobj, &error);
	g_assert_no_error (error);
	g_assert_nonnull (calobj);
	g_assert_cmpint (test_count_substrings (calobj, "BEGIN:VEVENT"), ==, 2);
	g_free (calobj);

	e_cal_backend_sync_get_object_list (E_CAL_BACKEND_SYNC (backend), NULL, NULL, "(contains? \"summary\" \"edstest\")", &calobjs, &error);
	g_assert_no_error (error);
	g_assert_nonnull (calobjs);

	g_slist_free_full (calobjs, g_free);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-get-object");
	g_free (url);
}

static void
test_large_content (HttpTestFixture *fixture,
		    gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *uids = NULL;
	gchar *url, *content;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	content = test_dup_large_ical (300);
	server_setup_response (fixture, content, NULL);

	backend = test_create_backend (fixture, "test-http-large", url);
	g_assert_nonnull (backend);

	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 0);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	g_assert_cmpint (test_cache_uids (backend, &uids), ==, 300);
	g_assert_true (test_uids_contain (uids, "large-0@example.com"));
	g_assert_true (test_uids_contain (uids, "large-299@example.com"));
	g_slist_free_full (uids, g_free);

	test_refresh_unchanged (backend);
	g_assert_cmpint (test_cache_uids (backend, NULL), ==, 300);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-large");
	g_free (content);
	g_free (url);
}

static void
test_removed_instance (HttpTestFixture *fixture,
		       gconstpointer user_data)
{
	ECalMetaBackend *backend;
	ECalComponent *component;
	ECalComponentId *id;
	GSList *components = NULL;
	gchar *url;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_after, NULL);

	backend = test_create_backend (fixture, "test-http-removed-instance", url);
	g_assert_nonnull (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 2);

	server_setup_response (fixture, ical_before, NULL);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, &components), ==, 1);

	component = components->data;
	g_assert_nonnull (component);

	id = e_cal_component_get_id (component);
	g_assert_nonnull (id);
	g_assert_null (e_cal_component_id_get_rid (id));
	e_cal_component_id_free (id);

	g_slist_free_full (components, g_object_unref);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-removed-instance");
	g_free (url);
}

static void
test_detached_instance (HttpTestFixture *fixture,
			gconstpointer user_data)
{
	ECalMetaBackend *backend;
	GSList *components = NULL, *link;
	gboolean found_master = FALSE, found_detached = FALSE;
	gchar *url, *revision, *new_revision;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_before, NULL);

	backend = test_create_backend (fixture, "test-http-detached", url);
	g_assert_nonnull (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 1);

	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 1);

	server_setup_response (fixture, ical_after, NULL);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 2);

	g_assert_cmpint (test_cache_count (backend, TEST_UID, &components), ==, 2);

	link = components;
	while (link) {
		ECalComponent *component = link->data;
		ECalComponentId *id = e_cal_component_get_id (component);
		ICalComponent *icomp = e_cal_component_get_icalcomponent (component);
		ICalTime *itt = icomp ? i_cal_component_get_dtstart (icomp) : NULL;

		g_assert_nonnull (itt);

		if (e_cal_component_id_get_rid (id)) {
			g_assert_cmpstr (e_cal_component_id_get_rid (id), ==, "20261212T130000Z");
			g_assert_cmpint (i_cal_time_get_day (itt), ==, 13);
			found_detached = TRUE;
		} else {
			g_assert_cmpint (i_cal_time_get_day (itt), ==, 12);
			found_master = TRUE;
		}

		g_clear_object (&itt);
		e_cal_component_id_free (id);
		link = link->next;
	}

	g_assert_true (found_master);
	g_assert_true (found_detached);

	g_slist_free_full (components, g_object_unref);

	revision = test_cache_revision (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 2);

	new_revision = test_cache_revision (backend);
	g_assert_cmpstr (new_revision, ==, revision);

	g_free (revision);
	g_free (new_revision);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-detached");
	g_free (url);
}

static void
test_changed_instance (HttpTestFixture *fixture,
		       gconstpointer user_data)
{
	ECalMetaBackend *backend;
	ECalComponent *component;
	GSList *components = NULL;
	gchar *url;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_after, NULL);

	backend = test_create_backend (fixture, "test-http-changed-instance", url);
	g_assert_nonnull (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, &components), ==, 2);

	component = test_dup_instance (components, "20261212T130000Z");
	g_assert_nonnull (component);
	g_assert_cmpint (test_component_dtstart_day (component), ==, 13);
	g_clear_object (&component);
	g_slist_free_full (components, g_object_unref);
	components = NULL;

	server_setup_response (fixture, ical_after_changed, NULL);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, &components), ==, 2);

	component = test_dup_instance (components, "20261212T130000Z");
	g_assert_nonnull (component);
	g_assert_cmpint (test_component_dtstart_day (component), ==, 14);
	g_clear_object (&component);

	component = test_dup_instance (components, NULL);
	g_assert_nonnull (component);
	g_assert_cmpint (test_component_dtstart_day (component), ==, 12);
	g_clear_object (&component);

	g_slist_free_full (components, g_object_unref);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-changed-instance");
	g_free (url);
}

static void
test_added_instance (HttpTestFixture *fixture,
		     gconstpointer user_data)
{
	ECalMetaBackend *backend;
	ECalComponent *component;
	GSList *components = NULL;
	gchar *url;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_after, NULL);

	backend = test_create_backend (fixture, "test-http-added-instance", url);
	g_assert_nonnull (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 2);

	server_setup_response (fixture, ical_after_more, NULL);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, &components), ==, 3);

	component = test_dup_instance (components, "20261219T130000Z");
	g_assert_nonnull (component);
	g_assert_cmpint (test_component_dtstart_day (component), ==, 20);
	g_clear_object (&component);

	component = test_dup_instance (components, "20261212T130000Z");
	g_assert_nonnull (component);
	g_assert_cmpint (test_component_dtstart_day (component), ==, 13);
	g_clear_object (&component);

	g_slist_free_full (components, g_object_unref);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-added-instance");
	g_free (url);
}

static void
test_etag_not_modified (HttpTestFixture *fixture,
			gconstpointer user_data)
{
	ECalMetaBackend *backend;
	gchar *url, *sync_tag, *revision, *new_revision, *if_none_match;
	GError *error = NULL;
	gboolean success;

	url = server_dup_url (fixture, "/calendar.ics");

	server_setup_response (fixture, ical_before, "\"etag-1\"");

	backend = test_create_backend (fixture, "test-http-etag", url);
	g_assert_nonnull (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 1);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 1);

	sync_tag = e_cal_meta_backend_dup_sync_tag (backend);
	g_assert_cmpstr (sync_tag, ==, "\"etag-1\"");
	g_free (sync_tag);

	revision = test_cache_revision (backend);

	server_setup_response (fixture, ical_after, "\"etag-1\"");

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (g_atomic_int_get (&fixture->requests), ==, 2);

	if_none_match = server_dup_last_if_none_match (fixture);
	g_assert_cmpstr (if_none_match, ==, "\"etag-1\"");
	g_free (if_none_match);

	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 1);

	new_revision = test_cache_revision (backend);
	g_assert_cmpstr (new_revision, ==, revision);

	g_free (revision);
	g_free (new_revision);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-etag");
	g_free (url);
}

static void
test_changed_uri (HttpTestFixture *fixture,
		  gconstpointer user_data)
{
	ECalMetaBackend *backend;
	ESource *source;
	GUri *uri;
	gchar *url1, *url2, *if_none_match, *sync_tag;
	GError *error = NULL;
	gboolean success;

	url1 = server_dup_url (fixture, "/calendar.ics");
	url2 = server_dup_url (fixture, "/other-calendar.ics");

	server_setup_response (fixture, ical_before, "\"etag-1\"");

	backend = test_create_backend (fixture, "test-http-changed-uri", url1);
	g_assert_nonnull (backend);

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);
	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 1);

	source = e_backend_get_source (E_BACKEND (backend));
	g_assert_nonnull (source);

	uri = g_uri_parse (url2, G_URI_FLAGS_NONE, &error);
	g_assert_no_error (error);
	g_assert_nonnull (uri);

	e_source_webdav_set_uri (e_source_get_extension (source, E_SOURCE_EXTENSION_WEBDAV_BACKEND), uri);
	g_uri_unref (uri);

	server_setup_response (fixture, ical_after, "\"etag-2\"");

	success = e_cal_meta_backend_refresh_sync (backend, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (success);

	if_none_match = server_dup_last_if_none_match (fixture);
	g_assert_null (if_none_match);
	g_free (if_none_match);

	g_assert_cmpint (test_cache_count (backend, TEST_UID, NULL), ==, 2);

	sync_tag = e_cal_meta_backend_dup_sync_tag (backend);
	g_assert_cmpstr (sync_tag, ==, "\"etag-2\"");
	g_free (sync_tag);

	g_object_unref (backend);
	test_remove_source (fixture, "test-http-changed-uri");
	g_free (url1);
	g_free (url2);
}

gint
main (gint argc,
      gchar **argv)
{
	gint res;

	g_test_init (&argc, &argv, NULL);
	g_test_bug_base ("https://gitlab.gnome.org/GNOME/evolution-data-server/");
	g_test_bug ("682");

	e_test_server_utils_prepare_run (argc, argv, 0);

	g_test_add ("/ECalBackendHttp/NoURI", HttpTestFixture, NULL,
		test_setup, test_no_uri, test_teardown);
	g_test_add ("/ECalBackendHttp/NotWritable", HttpTestFixture, NULL,
		test_setup, test_not_writable, test_teardown);
	g_test_add ("/ECalBackendHttp/EmptyCalendar", HttpTestFixture, NULL,
		test_setup, test_empty_calendar, test_teardown);
	g_test_add ("/ECalBackendHttp/UTF8BOM", HttpTestFixture, NULL,
		test_setup, test_utf8_bom, test_teardown);
	g_test_add ("/ECalBackendHttp/MissingUID", HttpTestFixture, NULL,
		test_setup, test_missing_uid, test_teardown);
	g_test_add ("/ECalBackendHttp/MultipleCalendars", HttpTestFixture, NULL,
		test_setup, test_multiple_calendars, test_teardown);
	g_test_add ("/ECalBackendHttp/BadContent", HttpTestFixture, NULL,
		test_setup, test_bad_content, test_teardown);
	g_test_add ("/ECalBackendHttp/WebcalURI", HttpTestFixture, NULL,
		test_setup, test_webcal_uri, test_teardown);
	g_test_add ("/ECalBackendHttp/GetObject", HttpTestFixture, NULL,
		test_setup, test_get_object, test_teardown);
	g_test_add ("/ECalBackendHttp/LargeContent", HttpTestFixture, NULL,
		test_setup, test_large_content, test_teardown);
	g_test_add ("/ECalBackendHttp/RemovedInstance", HttpTestFixture, NULL,
		test_setup, test_removed_instance, test_teardown);
	g_test_add ("/ECalBackendHttp/DetachedInstance", HttpTestFixture, NULL,
		test_setup, test_detached_instance, test_teardown);
	g_test_add ("/ECalBackendHttp/ChangedInstance", HttpTestFixture, NULL,
		test_setup, test_changed_instance, test_teardown);
	g_test_add ("/ECalBackendHttp/AddedInstance", HttpTestFixture, NULL,
		test_setup, test_added_instance, test_teardown);
	g_test_add ("/ECalBackendHttp/ETagNotModified", HttpTestFixture, NULL,
		test_setup, test_etag_not_modified, test_teardown);
	g_test_add ("/ECalBackendHttp/ChangedURI", HttpTestFixture, NULL,
		test_setup, test_changed_uri, test_teardown);

	res = g_test_run ();

	e_test_server_utils_finish_run ();

	return res;
}
