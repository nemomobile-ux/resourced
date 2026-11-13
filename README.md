# resourced

`resourced` is a Qt6/C++ implementation of the Maemo/Nemo resource manager daemon.
It replaces the older OHM-based resource manager with a smaller daemon built on
Qt6 and D-Bus, without Prolog or heavy external dependencies.

## Features

- Client registration and lifecycle management
- Resource granting, release, and re-evaluation
- Higher-priority preemption
- Shared resource handling via share/mask
- Security policy for allowed senders
- Configuration file parsing
- D-Bus protocol for register/acquire/release/unregister/update/audio/video
- Client cleanup on disconnect

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Tests

```bash
ctest --test-dir build
```

## Install

```bash
sudo cmake --install build
```

This installs:

- `/usr/bin/resourced`
- `/etc/resourced.conf`
- `/etc/dbus-1/system.d/org.maemo.resource.manager.conf`
- `/usr/lib/systemd/system/resourced.service`
- `/usr/share/dbus-1/system-services/org.maemo.resource.manager.service` (D-Bus activation)

## Run

```bash
sudo systemctl restart dbus
sudo resourced
```

For debug output:

```bash
sudo QT_LOGGING_RULES="org.glacier.resourced.debug=true" resourced
```

## Configuration

Example configuration is provided in `config/resourced.conf`:

```ini
[General]
DaemonName=resourced
DBusService=org.maemo.resource.manager
DBusPath=/org/maemo/resource/manager
LogFile=/var/log/resourced.log
LogLevel=Info
DefaultClientPriority=10
Bus=System

[Security]
AllowedSenders=org.nemomobile.*

[Preemption]
EnablePreemption=true
```

### Route plugin

The `route` plugin provides `org.nemomobile.Route.Manager`. If no route
configuration is present, it starts with built-in default devices and features.
You can define devices/features in `resourced.conf` (or `/etc/resourced/route.conf`)
using `RouteDevice` and `RouteFeature` arrays:

```ini
[RouteDevice]
size=2
1\name=speaker
1\device=speaker
1\type=output|builtin
1\available=true
1\preferred=true
1\active=true
2\name=microphone
2\device=microphone
2\type=input|builtin
2\available=true
2\preferred=true
2\active=true

[RouteFeature]
size=1
1\name=fmradio
1\allowed=1
1\enabled=0
```

`type` tokens can be combined with `|`, `,`, or spaces (e.g. `output`, `input`,
`builtin`, `wired`, `wireless`, `voice`, `headset`, `headphone`,
`bluetooth_sco`, `bluetooth_a2dp`, `usb`, `unknown`). Status flags in `type`
(`available`, `preferred`, `active`) are managed by the plugin at runtime.

## D-Bus service

- Service: `org.maemo.resource.manager`
- Path: `/org/maemo/resource/manager`
- Interface: `org.maemo.resource.manager`

## License

See `LICENSE`.