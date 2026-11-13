# OHM Plugin Porting Plan

Goal: port the OHM plugins actually used by Sailfish to Qt6/C++ and integrate them
with `resourced`, without Prolog and with minimal external dependencies.

## Porting order

### Phase 1 — Core infrastructure
1. Fact store (Qt replacement for OHM fact store)
2. Rule/policy engine (C++ instead of Prolog)
3. Plugin manager (already started)
4. D-Bus helper layer
5. Resource manager integration

### Phase 2 — Low-risk plugins
1. `console`
2. `timestamp`
3. `auth`
4. `delay`
5. `fsif`

### Phase 3 — System policy plugins
1. `signaling`
2. `dbus`, `dbus_method`, `dbus_signal`
3. `resource`
4. `profile`

### Phase 4 — Hardware and media plugins
1. `accessories`
2. `backlight` (if needed)
3. `media`
4. `dspep`

### Phase 5 — Telephony and connectivity
1. `telephony`
2. `route`
3. `mdm`

## Per-plugin migration steps

For each plugin:

1. Create `plugins/<name>/<name>.h` and `<name>.cpp`
2. Inherit from `ResourcePlugin`
3. Replace GLib main loop with `QObject`/`QTimer`
4. Replace D-Bus glue with `QtDBus`
5. Replace fact-store access with the new Qt fact store
6. Implement plugin logic in C++
7. Add tests
8. Register plugin in build system
9. Verify with `resourced`

## Definition of done

- Plugin builds as `lib<name>.so.x.y.z`
- Plugin loads through `PluginManager`
- No GLib/Prolog dependency
- Unit tests pass
- Integration with `resourced` verified