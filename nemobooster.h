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

#ifndef NEMOBOOSTER_H
#define NEMOBOOSTER_H

#include "booster.h"

/*!
 * \class NemoBooster.
 * \brief Glacier/Nemo specific version of the Booster.
 *
 * Preloads the shared QGuiApplication and QQuickView instances from
 * MDeclarativeCache and additionally imports the Nemo/Glacier QML
 * modules so that both the module code and the QML import database
 * are already initialized when the booster forks the application.
 */
class NemoBooster : public Booster
{
public:
    //! Constructor.
    NemoBooster() {}

    //! Destructor.
    virtual ~NemoBooster() {}

    //! \reimp
    const string & boosterType() const override;

protected:
    //! \reimp
    virtual bool preload();

    //! \reimp
    /*!
     * Launch the boosted application. Boostable applications (built
     * with the applauncherd boostable flags) are loaded as libraries
     * and entered via their main() so that the preloaded Qt and
     * Nemo/Glacier state is shared with them via fork(). Applications
     * without an exported main() are exec'd as ordinary binaries.
     */
    virtual int launchProcess();

private:
    //! Disable copy-constructor
    NemoBooster(const NemoBooster & r);

    //! Disable assignment operator
    NemoBooster & operator= (const NemoBooster & r);

    static const string m_boosterType;
};

#endif // NEMOBOOSTER_H
