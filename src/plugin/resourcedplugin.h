/*
 * Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 */

#ifndef RESOURCEDPLUGIN_H
#define RESOURCEDPLUGIN_H

#include <QtGlobal>

extern "C" {

typedef void (*resourced_plugin_init_t)(void* context);
typedef void (*resourced_plugin_destroy_t)();

} // extern "C"

#endif // RESOURCEDPLUGIN_H