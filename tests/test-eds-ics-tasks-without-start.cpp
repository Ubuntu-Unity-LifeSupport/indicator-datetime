/*
 * Copyright 2026 Ubuntu Unity Life Support
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 3, as published
 * by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranties of
 * MERCHANTABILITY, SATISFACTORY QUALITY, or FITNESS FOR A PARTICULAR
 * PURPOSE.  See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <algorithm>

#include <datetime/engine-eds.h>
#include <datetime/myself.h>
#include <datetime/planner-range.h>

#include <gtest/gtest.h>

#include "glib-fixture.h"
#include "print-to.h"
#include "timezone-mock.h"

using namespace unity::indicator::datetime;
using TasksFixture = GlibFixture;

/***
****
***/

// A task with only a due date (as Nextcloud Tasks creates them) used to
// abort the service in DateTime::get() (LP: #1848969, #2099742). It is
// placed at its due date. A task without any date is left out by EDS.
// An override (RECURRENCE-ID matching a generated instance) of a recurring
// task that has no DTSTART and no DUE is handed to the engine by
// merge_detached_instances() with no time;
// the engine leaves it out instead of aborting (UNITY-20260927-026), and the
// recurrence's other instances stay.
TEST_F(TasksFixture, TasksWithoutStart)
{
    // start the EDS engine
    auto engine = std::make_shared<EdsEngine>(std::make_shared<Myself>());

    // we need a consistent timezone for the planner and our local DateTimes
    constexpr char const * zone_str {"America/Chicago"};
    auto tz = std::make_shared<MockTimezone>(zone_str);
    auto gtz = g_time_zone_new(zone_str);

    // make a planner that looks at the first half of 2015 in EDS
    auto planner = std::make_shared<SimpleRangePlanner>(engine, tz);
    const DateTime range_begin {gtz, 2015,1, 1, 0, 0, 0.0};
    const DateTime range_end   {gtz, 2015,6,30,23,59,59.5};
    planner->range().set(std::make_pair(range_begin, range_end));

    // give EDS a moment to load
    if (planner->appointments().get().empty()) {
        g_message("waiting a moment for EDS to load...");
        auto on_appointments_changed = [this](const std::vector<Appointment>& appointments){
            g_message("ah, they loaded");
            if (!appointments.empty())
                g_main_loop_quit(loop);
        };
        core::ScopedConnection conn(planner->appointments().changed().connect(on_appointments_changed));
        constexpr int max_wait_sec = 10;
        wait_msec(max_wait_sec * G_TIME_SPAN_MILLISECOND);
    }

    std::vector<Appointment> expected;
    Appointment a;
    a.type = Appointment::EVENT;
    a.color = "#62a0ea";

    a.uid = "task-with-start@example.org";
    a.summary = "Task with a start";
    a.begin = a.end = DateTime { gtz, 2015, 6, 18, 10, 0, 0 };
    expected.push_back(a);

    a.uid = "task-with-due@example.org";
    a.summary = "Task with only a due date";
    a.begin = a.end = DateTime { gtz, 2015, 6, 19, 12, 0, 0 };
    expected.push_back(a);

    for (int day : {22, 24}) {
        a.uid = "recurring-utc@example.org";
        a.summary = "Recurring task (UTC)";
        a.begin = a.end = DateTime { gtz, 2015, 6, day, 9, 0, 0 };
        expected.push_back(a);
    }

    EXPECT_EQ(expected, planner->appointments().get());

    // cleanup
    g_time_zone_unref(gtz);
}
