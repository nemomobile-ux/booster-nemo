/***************************************************************************
**
** Copyright (C) 2026 Chupligin Sergey <neochapay@gmail.com>
** All rights reserved.
**
** This file may be part of mapplauncherd-qt
**
** This library is free software; you can redistribute it and/or
** modify it under the terms of the GNU Lesser General Public
** License version 2.1 as published by the Free Software Foundation
** and appearing in the file LICENSE.LGPL included in the packaging
** of this file.
**
****************************************************************************/

#include "nemobooster.h"
#include "daemon.h"

#include <MDeclarativeCache>
#include <QQuickView>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QFile>
#include <QString>
#include <QUrl>
#include <QDebug>

#include <cstdlib>
#include <cstring>
#include <stdexcept>

const string NemoBooster::m_boosterType = "nemo";

const string & NemoBooster::boosterType() const
{
    return m_boosterType;
}

bool NemoBooster::preload()
{
    /* Pre-create the shared QGuiApplication and QQuickView instances.
     * They stay in the MDeclarativeCache and are picked up by the
     * boosted application after fork().
     */
    QQuickView * view = MDeclarativeCache::populate();

    if (!view) {
        qWarning() << "Booster-nemo: failed to populate MDeclarativeCache";
        return false;
    }

    /* Import the Nemo/Glacier QML modules in the cached view's engine
     * so that the module code and the QML import database are already
     * initialized in the booster process and get shared with the
     * boosted applications via fork().
     */
    const QString preloadQml =
            QStringLiteral("/usr/share/mapplauncherd/booster-nemo-preload.qml");

    if (QFile::exists(preloadQml)) {
        QQmlComponent component(view->engine(), QUrl::fromLocalFile(preloadQml));

        if (component.status() == QQmlComponent::Error) {
            qWarning() << "Booster-nemo: preload QML errors:"
                       << component.errorString();
        } else {
            QObject * root = component.create();
            if (root)
                delete root;
            else
                qWarning() << "Booster-nemo: preload QML failed to create";
        }
    } else {
        qWarning() << "Booster-nemo: preload QML not found:" << preloadQml;
    }

    return true;
}

int NemoBooster::launchProcess()
{
    /* Boostable applications have their main() symbol exported. Load
     * them as a library and enter via main() so that the preloaded
     * state is inherited from the booster process.
     */
    try {
        return Booster::launchProcess();
    }
    catch (const std::runtime_error & e) {
        qWarning() << "Booster-nemo: not boostable, falling back to exec:"
                   << e.what();
    }

    /* Not boostable: exec the application as an ordinary binary. */
    Booster::setEnvironmentBeforeLaunch();

    // Ensure a NULL-terminated argv
    char ** dummyArgv = new char * [appData()->argc() + 1];
    const int argc = appData()->argc();
    for (int i = 0; i < argc; i++)
        dummyArgv[i] = strdup(appData()->argv()[i]);

    dummyArgv[argc] = NULL;

    // Exec the binary (execv returns only in case of an error).
    execv(appData()->fileName().c_str(), dummyArgv);

    // Delete dummy argv if execv failed
    for (int i = 0; i < argc; i++)
        free(dummyArgv[i]);

    delete [] dummyArgv;

    return EXIT_FAILURE;
}

int main(int argc, char **argv)
{
    NemoBooster * booster = new NemoBooster;

    Daemon d(argc, argv);
    d.run(booster);
}
