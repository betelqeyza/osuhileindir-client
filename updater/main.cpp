/*
 * osuhileindir.xyz Desktop Client - Updater
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include <QApplication>
#include "updatewindow.h"

int main( int argc, char *argv[] )
{
	QApplication app( argc, argv );

	// parse arguments: currentVersion newVersion token
	if ( argc < 4 )
	{
		return 1;  // need currentVersion, newVersion, and token
	}

	QString currentVersion = argv[1];
	QString newVersion = argv[2];
	QString token = argv[3];

	UpdateWindow window( currentVersion, newVersion, token );
	window.show();

	return app.exec();
}