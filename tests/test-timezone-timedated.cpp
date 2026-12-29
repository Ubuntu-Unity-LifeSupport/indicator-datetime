/*
 * Copyright © 2014-2016 Canonical Ltd.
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
 *
 * Authors:
 *   Charles Kerr <charles.kerr@canonical.com>
 *   Ted Gould <ted.gould@canonical.com>
 */

#include "timedated-fixture.h"

#include <datetime/timezone-timedated.h>

using namespace unity::indicator::datetime;

using TestTimedatedFixture = TimedatedFixture;

/***
****
***/

TEST_F(TestTimedatedFixture, HelloWorld)
{
}

/**
 * Test that the tzid is the system's, at once, if timedated isn't available
 */
TEST_F(TestTimedatedFixture, DefaultTimezone)
{
    const std::string expected_tzid{"America/New_York"};

    g_setenv("TZ", expected_tzid.c_str(), true);
    TimedatedTimezone tmp {m_bus};
    EXPECT_EQ(expected_tzid, tmp.timezone.get());
    EXPECT_TZID(expected_tzid, tmp);
    g_unsetenv("TZ");
}

/**
 * Test that the tzid is right if timedated shows BEFORE we start
 */
TEST_F(TestTimedatedFixture, Timedate1First)
{
    const std::string expected_tzid{"America/Chicago"};

    start_timedate1(expected_tzid);
    TimedatedTimezone tmp {m_bus};
    EXPECT_TZID(expected_tzid, tmp);
}

/**
 * Test that the tzid is right if timedated shows AFTER we start
 */
TEST_F(TestTimedatedFixture, Timedate1Last)
{
    const std::string expected_tzid("America/Los_Angeles");

    TimedatedTimezone tmp {m_bus};
    start_timedate1(expected_tzid);
    EXPECT_TZID(expected_tzid, tmp);
}

/**
 * Test that the tzid is right if timedated's property changes
 */
TEST_F(TestTimedatedFixture, TimezoneChange)
{
    const std::vector<std::string> expected_tzids{"America/Los_Angeles", "America/Chicago", "Etc/Utc"};

    TimedatedTimezone tmp {m_bus};
    start_timedate1("America/New_York");

    for(const auto& expected_tzid : expected_tzids)
    {
        set_timedate1_timezone(expected_tzid);
        EXPECT_TZID(expected_tzid, tmp);
    }
}

/***
****
***/

class TimedatedLeavesFixture: public TimedatedFixture
{
protected:

    const std::string m_tzid {"Europe/Kyiv"};
    gchar* m_tmpdir {};
    gchar* m_service_file {};
    gchar* m_marker_file {};

    void add_services(GTestDBus* test_bus) override
    {
        m_tmpdir = g_dir_make_tmp("timedated-XXXXXX", nullptr);
        ASSERT_NE(nullptr, m_tmpdir);
        m_service_file = g_build_filename(m_tmpdir, "timedate1.service", nullptr);
        m_marker_file = g_build_filename(m_tmpdir, "started", nullptr);

        auto contents = g_strdup_printf("[D-BUS Service]\nName=%s\nExec=/usr/bin/python3 %s %s %s\n",
                                        Bus::Timedate1::BUSNAME,
                                        SRCDIR "/timedated-that-leaves.py",
                                        m_marker_file,
                                        m_tzid.c_str());
        EXPECT_TRUE(g_file_set_contents(m_service_file, contents, -1, nullptr));
        g_free(contents);

        g_test_dbus_add_service_dir(test_bus, m_tmpdir);
    }

    void TearDown() override
    {
        TimedatedFixture::TearDown();

        g_unlink(m_service_file);
        g_unlink(m_marker_file);
        g_rmdir(m_tmpdir);
        g_clear_pointer(&m_service_file, g_free);
        g_clear_pointer(&m_marker_file, g_free);
        g_clear_pointer(&m_tmpdir, g_free);
    }
};

/**
 * Test that the tzid is right if timedated leaves without having answered
 */
TEST_F(TimedatedLeavesFixture, TimedatedLeavesFirst)
{
    TimedatedTimezone tmp {m_bus};
    EXPECT_TZID(m_tzid, tmp);
}
