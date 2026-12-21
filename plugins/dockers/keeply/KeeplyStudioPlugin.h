/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef KEEPLY_STUDIO_PLUGIN_H
#define KEEPLY_STUDIO_PLUGIN_H

#include <QObject>
#include <QVariant>

class KeeplyStudioPlugin : public QObject
{
    Q_OBJECT
public:
    KeeplyStudioPlugin(QObject *parent, const QVariantList &);
    ~KeeplyStudioPlugin() override;
};

#endif
