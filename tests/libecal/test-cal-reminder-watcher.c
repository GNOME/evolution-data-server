/*
 * SPDX-FileCopyrightText: (C) 2026 Tobias Mueller <muelli@cryptobitch.de>
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "evolution-data-server-config.h"

#include <libecal/libecal.h>

#include "e-test-server-utils.h"

static ETestServerClosure cal_closure =
	{ E_TEST_SERVER_CALENDAR, NULL, E_CAL_CLIENT_SOURCE_TYPE_EVENTS, FALSE, NULL, FALSE };

typedef struct {
	GMainLoop *loop;
	EReminderWatcher *watcher;
	EReminderData *to_snooze;
	gboolean got_snoozed;
} TriggeredData;

static gboolean
snooze_until_start_idle_cb (gpointer user_data)
{
	TriggeredData *td = user_data;
	EReminderData *rd = td->to_snooze;

	/* what "Snooze until start" in the reminders window does */
	e_reminder_watcher_snooze (td->watcher, rd,
		e_cal_component_alarm_instance_get_occur_start (e_reminder_data_get_instance (rd)));

	return G_SOURCE_REMOVE;
}

static void
triggered_cb (EReminderWatcher *watcher,
	      const GSList *reminders,
	      gboolean snoozed,
	      gpointer user_data)
{
	TriggeredData *td = user_data;

	if (snoozed) {
		td->got_snoozed = TRUE;
		g_main_loop_quit (td->loop);
	} else if (!td->to_snooze && reminders) {
		td->to_snooze = e_reminder_data_copy (reminders->data);
		g_idle_add (snooze_until_start_idle_cb, td);
	}
}

static gboolean
timeout_cb (gpointer user_data)
{
	g_main_loop_quit (user_data);

	return G_SOURCE_REMOVE;
}

static void
test_reminder_watcher_snooze_until_repeat (ETestServerFixture *fixture,
					   gconstpointer user_data)
{
	ECalClient *client;
	ICalComponent *icomp;
	ICalTime *start;
	TriggeredData td = { 0 };
	GSList *past;
	GError *local_error = NULL;
	gchar *str, *start_str;
	time_t occur_start;
	guint timeout_id;

	client = E_TEST_SERVER_UTILS_SERVICE (fixture, ECalClient);

	/* the reminder triggers 5 seconds before the start and repeats once at the start */
	occur_start = time (NULL) + 10;
	start = i_cal_time_new_from_timet_with_zone (occur_start, FALSE, i_cal_timezone_get_utc_timezone ());
	start_str = i_cal_time_as_ical_string (start);
	str = g_strdup_printf (
		"BEGIN:VEVENT\r\n"
		"UID:test-snooze-until-repeat\r\n"
		"SUMMARY:Snooze until repeat\r\n"
		"DTSTART:%s\r\n"
		"DURATION:PT1H\r\n"
		"BEGIN:VALARM\r\n"
		"X-EVOLUTION-ALARM-UID:alarm\r\n"
		"ACTION:DISPLAY\r\n"
		"DESCRIPTION:Snooze until repeat\r\n"
		"TRIGGER;RELATED=START:-PT5S\r\n"
		"REPEAT:1\r\n"
		"DURATION:PT5S\r\n"
		"END:VALARM\r\n"
		"END:VEVENT\r\n",
		start_str);
	icomp = i_cal_component_new_from_string (str);
	g_assert_nonnull (icomp);
	g_free (str);
	g_free (start_str);
	g_object_unref (start);

	if (!e_cal_client_create_object_sync (client, icomp, E_CAL_OPERATION_FLAG_NONE, NULL, NULL, &local_error))
		g_error ("create object sync: %s", local_error->message);
	g_object_unref (icomp);

	td.loop = fixture->loop;
	td.watcher = e_reminder_watcher_new (fixture->registry);
	g_signal_connect (td.watcher, "triggered", G_CALLBACK (triggered_cb), &td);

	/* the snoozed copy and the repeat trigger in the same second */
	timeout_id = g_timeout_add_seconds (60, timeout_cb, fixture->loop);
	g_main_loop_run (fixture->loop);
	g_source_remove (timeout_id);

	g_assert_nonnull (td.to_snooze);
	g_assert_true (td.got_snoozed);

	past = e_reminder_watcher_dup_past (td.watcher);
	g_assert_cmpint (g_slist_length (past), ==, 1);
	g_assert_cmpint (e_cal_component_alarm_instance_get_time (e_reminder_data_get_instance (past->data)), ==, occur_start);
	g_slist_free_full (past, e_reminder_data_free);

	e_reminder_data_free (td.to_snooze);
	g_object_unref (td.watcher);
}

gint
main (gint argc,
      gchar **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_bug_base ("https://gitlab.gnome.org/GNOME/evolution-data-server/");

	g_test_add (
		"/ECal/ReminderWatcher/SnoozeUntilRepeat",
		ETestServerFixture,
		&cal_closure,
		e_test_server_utils_setup,
		test_reminder_watcher_snooze_until_repeat,
		e_test_server_utils_teardown);

	return e_test_server_utils_run (argc, argv);
}
