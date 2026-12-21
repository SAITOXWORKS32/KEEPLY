/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KeeplyStudioPlugin.h"
#include "KeeplyStudioDocker.h"

#include <kpluginfactory.h>
#include <QApplication>

#include <KoDockFactoryBase.h>
#include <KoDockRegistry.h>
#include <KeeplyMangaConfig.h>

K_PLUGIN_FACTORY_WITH_JSON(KeeplyStudioPluginFactory, "krita_keeply.json", registerPlugin<KeeplyStudioPlugin>();)

namespace {

class KeeplyStudioDockFactory : public KoDockFactoryBase
{
public:
    QString id() const override { return QStringLiteral("KeeplyStudioDocker"); }

    QDockWidget *createDockWidget() override
    {
        KeeplyStudioDocker *dock = new KeeplyStudioDocker();
        dock->setObjectName(id());
        return dock;
    }

    DockPosition defaultDockPosition() const override { return DockRight; }
};

} // namespace

KeeplyStudioPlugin::KeeplyStudioPlugin(QObject *parent, const QVariantList &)
    : QObject(parent)
{
    KoDockRegistry::instance()->add(new KeeplyStudioDockFactory());

    // Dark Slate/Charcoal Clip Studio Paint inspired look for the whole application.
    if (KeeplyMangaConfig::instance()->applyDarkTheme() && qApp) {
        qApp->setStyleSheet(qApp->styleSheet() + KeeplyStudioDocker::applicationStyleSheet());
    }
}

KeeplyStudioPlugin::~KeeplyStudioPlugin() = default;

#include "KeeplyStudioPlugin.moc"
