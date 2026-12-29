# Copyright 2026 Ubuntu Unity Life Support
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License version 3, as published
# by the Free Software Foundation.

"""A timedate1 service for test-timezone-timedated, started by the test bus.

The first instance leaves without an answer when it is asked for the time zone,
as systemd-timedated can when it is just ending itself; the next ones answer.

usage: timedated-that-leaves.py MARKER_FILE TIMEZONE
"""

import os
import sys

import dbus
import dbus.mainloop.glib
import dbus.service
from gi.repository import GLib

NAME = 'org.freedesktop.timedate1'
marker, timezone = sys.argv[1:3]
is_first = not os.path.exists(marker)
open(marker, 'w').close()


class Timedate(dbus.service.Object):
    @dbus.service.method(dbus.PROPERTIES_IFACE, in_signature='ss', out_signature='v')
    def Get(self, _interface, _name):
        if is_first:
            os._exit(0)
        return timezone


dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
service = Timedate(bus, '/org/freedesktop/timedate1')
name = dbus.service.BusName(NAME, bus)
GLib.MainLoop().run()
