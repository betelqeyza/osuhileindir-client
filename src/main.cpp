/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFont>
#include <QLocalServer>
#include <QLocalSocket>
#include "mainwindow.h"

int main( int argc, char *argv[] )
{
	QApplication app( argc, argv );

	QApplication::setApplicationName( "osuhileindir.xyz" );
	QApplication::setApplicationVersion( QString( CURRENT_VERSION ) );
	QApplication::setOrganizationName( "osuhileindir.xyz" );

	// single instance check
	const QString serverName = "osuhileindir_single_instance";

	// check if another instance is running
	QLocalSocket socket;
	socket.connectToServer( serverName );
	if ( socket.waitForConnected( 500 ) )
	{
		// another instance is running, send url and exit
		QCommandLineParser parser;
		parser.addPositionalArgument( "url", "Protocol URL" );
		parser.process( app );

		QStringList args = parser.positionalArguments();
		if ( !args.isEmpty() && args.first().startsWith( "osuhileindir://" ) )
		{
			socket.write( args.first().toUtf8() );
			socket.waitForBytesWritten( 1000 );
		}
		return 0;
	}

	// this is the first instance, start server
	QLocalServer::removeServer( serverName );
	QLocalServer *server = new QLocalServer();
	server->listen( serverName );

	QFont font( "Segoe UI", 10 );
	app.setFont( font );

	MainWindow window;
	window.show();

	// handle messages from other instances
	auto onClientReadyRead = [&window]( QLocalSocket *clientSocket )
	{
		QByteArray data = clientSocket->readAll();
		QString url = QString::fromUtf8( data );
		if ( url.startsWith( "osuhileindir://" ) )
		{
			window.handleProtocolUrl( url );
			window.raise();
			window.activateWindow();
		}
		clientSocket->deleteLater();
	};

	auto onNewConnection = [&window, server, onClientReadyRead]()
	{
		QLocalSocket *clientSocket = server->nextPendingConnection();
		QObject::connect( clientSocket,
						  &QLocalSocket::readyRead,
						  [clientSocket, onClientReadyRead]()
						  { onClientReadyRead( clientSocket ); } );
	};

	QObject::connect( server, &QLocalServer::newConnection, onNewConnection );

	// check if launched with protocol URL (osuhileindir://token=...)
	QCommandLineParser parser;
	parser.addPositionalArgument( "url", "Protocol URL" );
	parser.process( app );

	QStringList args = parser.positionalArguments();
	if ( !args.isEmpty() && args.first().startsWith( "osuhileindir://" ) )
	{
		window.handleProtocolUrl( args.first() );
	}

	return app.exec();
}
