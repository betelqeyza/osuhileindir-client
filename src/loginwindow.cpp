/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "loginwindow.h"
#include <QDateTime>
#include <QDesktopServices>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPixmap>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>
#include "storagemanager.h"

LoginWindow::LoginWindow( QWidget *parent )
	: QWidget( parent ),
	  m_authCheckTimer( new QTimer( this ) ),
	  m_apiManager( new ApiManager( this ) )
{
	// load font awesome fonts
	int fontId = QFontDatabase::addApplicationFont( ":/fonts/Font Awesome 6 Free-Solid-900.otf" );
	int brandingFontId =
		QFontDatabase::addApplicationFont( ":/fonts/Font Awesome 6 Brands-Regular-400.otf" );
	if ( fontId != -1 )
	{
		m_fontAwesomeFamily = QFontDatabase::applicationFontFamilies( fontId ).at( 0 );
		if ( brandingFontId != -1 )
		{
			m_fontAwesomeBrandingFamily =
				QFontDatabase::applicationFontFamilies( brandingFontId ).at( 0 );
		}
	}

	setupUI();

	connect( m_authCheckTimer, &QTimer::timeout, this, &LoginWindow::checkAuthStatus );
}

LoginWindow::~LoginWindow() {}

void LoginWindow::setupUI()
{
	QVBoxLayout *mainLayout = new QVBoxLayout( this );
	mainLayout->setSpacing( 20 );
	mainLayout->setContentsMargins( 40, 40, 40, 40 );

	// logo
	QLabel *logoLabel = new QLabel( this );
	QPixmap logo( ":/assets/logo.svg" );
	if ( !logo.isNull() )
	{
		logoLabel->setPixmap(
			logo.scaled( 400, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation ) );
	}
	else
	{
		logoLabel->setText( "osuhileindir.xyz" );
		logoLabel->setStyleSheet( "font-size: 32px; font-weight: bold; color: #ff84c8;" );
	}
	logoLabel->setAlignment( Qt::AlignCenter );
	mainLayout->addWidget( logoLabel );

	// altyazi
	m_subtitleLabel = new QLabel( "osuhileindir.xyz - professional solutions", this );

	m_subtitleLabel->setStyleSheet(
		R"(
		QLabel {
			font-size: 14px;
			color: #ccc;
			padding-bottom: 20px;
		})" );

	m_subtitleLabel->setAlignment( Qt::AlignCenter );
	mainLayout->addWidget( m_subtitleLabel );

	QFrame *loginFrame = new QFrame( this );

	loginFrame->setStyleSheet(
		R"(
        QFrame {
            background-color: #1a1a3a;
            border-radius: 10px;
            padding: 20px;
        })" );

	QVBoxLayout *frameLayout = new QVBoxLayout( loginFrame );

	m_discordButton = new QPushButton( this );
	if ( !m_fontAwesomeBrandingFamily.isEmpty() )
	{
		QString targetIcon = QString::fromUtf8( "\uf392" );	 // fa-map-marker
		m_discordButton->setText( targetIcon + " Login with Discord" );
	}
	else
	{
		m_discordButton->setText( "Login with Discord" );
	}
	m_discordButton->setStyleSheet( R"(
        QPushButton {
            background-color: #5865F2;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 15px 30px;
            font-size: 16px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #4752C4;
        }
        QPushButton:pressed {
            background-color: #3C45A5;
        }
        QPushButton:disabled {
            background-color: #555;
            color: #888;
        }
    )" );
	connect( m_discordButton, &QPushButton::clicked, this, &LoginWindow::startDiscordLogin );
	frameLayout->addWidget( m_discordButton );

	mainLayout->addWidget( loginFrame );

	setLayout( mainLayout );
	setMinimumSize( 550, 450 );
	setMaximumSize( 550, 450 );
}

void LoginWindow::resetUI()
{
	m_authCheckTimer->stop();

	if ( !m_fontAwesomeBrandingFamily.isEmpty() )
	{
		QString targetIcon = QString::fromUtf8( "\uf392" );	 // discord icon
		m_discordButton->setText( targetIcon + " Login with Discord" );
	}
	else
	{
		m_discordButton->setText( "Login with Discord" );
	}
	m_discordButton->setEnabled( true );

	stopLocalCallbackServer();
}

void LoginWindow::suppressNextTimeoutMessage() { m_suppressTimeoutMessage = true; }

void LoginWindow::startDiscordLogin()
{
	// use desktop bridge: if already logged on web it will invoke protocol
	// otherwise it starts oauth
	QString bridgeUrl = m_apiManager->getDesktopBridgeUrl();
	QDesktopServices::openUrl( QUrl( bridgeUrl ) );

	if ( !m_fontAwesomeFamily.isEmpty() )
	{
		QString clockIcon = QString::fromUtf8( "\uf017" );	// fa-clock
		m_discordButton->setText( clockIcon + " Waiting for login..." );
	}
	else
	{
		m_discordButton->setText( "Waiting for login..." );
	}
	m_discordButton->setEnabled( false );

	QMessageBox::information(
		this,
		"Login Started",
		"A browser window has been opened for Discord login.\n\n"
		"If you are already logged in on Discord in your browser, the login will "
		"complete automatically.\n\n" );

	// ui reset timer
	m_authCheckTimer->start( 40000 );
}

void LoginWindow::checkAuthStatus()
{
	m_authCheckTimer->stop();
	if ( !m_fontAwesomeFamily.isEmpty() )
	{
		QString targetIcon = QString::fromUtf8( "\xf3\x92" );
		m_discordButton->setText( targetIcon + " Login with Discord" );
	}
	else
	{
		m_discordButton->setText( "Login with Discord" );
	}
	m_discordButton->setEnabled( true );

	// stop server if it's still running
	stopLocalCallbackServer();

	// show timeout message unless suppressed due to successful protocol login
	if ( !m_suppressTimeoutMessage )
	{
		QMessageBox::warning( this,
							  "Login Timeout",
							  "Login timeout. Please try again.\n\n"
							  "Make sure the backend is running on " +
								  QString( API_BASE_URL ) );
	}
	// reset suppression for future attempts
	m_suppressTimeoutMessage = false;
}

void LoginWindow::startLocalCallbackServer()
{
	stopLocalCallbackServer();
	m_server = new QTcpServer( this );
	connect( m_server, &QTcpServer::newConnection, this, &LoginWindow::onNewConnection );
	if ( !m_server->listen( QHostAddress::LocalHost, m_callbackPort ) )
	{
		QMessageBox::warning( this, "Callback Error", "Failed to start local callback server." );
		stopLocalCallbackServer();
	}
}

void LoginWindow::stopLocalCallbackServer()
{
	if ( m_server )
	{
		m_server->close();
		m_server->deleteLater();
		m_server = nullptr;
	}
}

void LoginWindow::onNewConnection()
{
	QTcpSocket *socket = m_server->nextPendingConnection();
	if ( !socket ) return;
	connect( socket, &QTcpSocket::disconnected, socket, &QTcpSocket::deleteLater );

	if ( !socket->waitForReadyRead( 3000 ) )
	{
		socket->disconnectFromHost();
		return;
	}

	QByteArray request = socket->readAll();

	// parse a very simple GET line: GET /callback?token=... HTTP/1.1
	const QList<QByteArray> lines = request.split( '\n' );
	if ( lines.isEmpty() )
	{
		socket->disconnectFromHost();
		return;
	}
	const QByteArray firstLine = lines.first();

	// extract path
	int start = firstLine.indexOf( ' ' );
	int end = firstLine.indexOf( ' ', start + 1 );
	if ( start == -1 || end == -1 )
	{
		socket->disconnectFromHost();
		return;
	}
	QByteArray path = firstLine.mid( start + 1, end - start - 1 );

	QUrl url( QString::fromUtf8( path ) );
	QUrlQuery query( url );
	const QString token = query.queryItemValue( QStringLiteral( "token" ) );
	QString html;
	if ( !token.isEmpty() )
	{
		// success page
		html = QString(
			"<html><head><title>Login Complete</title></head><body "
			"style='font-family:sans-serif;background:#0a0a1f;color:#"
			"e0e0e0;text-align:center;padding:40px;'>"
			"<h2 style='color:#ff84c8;'>Login Complete</h2>"
			"<p>You can close this window and return to the app.</p>"
			"</body></html>" );

		// stop server and proceed
		stopLocalCallbackServer();

		StorageManager::saveToken( token );

		// fetch profile using token
		ApiManager *temp = new ApiManager( this );

		auto connectProfileReceived = [this, token]( const QJsonObject &user )
		{
			StorageManager::setUserData( user );
			emit loginSuccess( user );
		};

		connect( temp, &ApiManager::profileReceived, this, connectProfileReceived );

		auto connectErrorOccurred = [this]( const QString &err )
		{
			QMessageBox::critical( this,
								   "Profile Error",
								   "Failed to fetch profile:\n" + err +
									   "\n\nMake sure backend is running." );
			if ( !m_fontAwesomeFamily.isEmpty() )
			{
				QString targetIcon = QString::fromUtf8( "\uf3c5" );
				m_discordButton->setText( targetIcon + " Login with Discord" );
			}
			else
			{
				m_discordButton->setText( "Login with Discord" );
			}
			m_discordButton->setEnabled( true );
		};

		connect( temp, &ApiManager::errorOccurred, this, connectErrorOccurred );

		temp->getUserProfile( token );
	}
	else
	{
		html = QString(
			"<html><head><title>Login Failed</title></head><body "
			"style='font-family:sans-serif;background:#0a0a1f;color:#"
			"e0e0e0;text-align:center;padding:40px;'>"
			"<h2 style='color:#ff84c8;'>Login Failed</h2>"
			"<p>Token missing.</p>"
			"</body></html>" );
	}

	QByteArray response =
		"HTTP/1.1 200 OK\r\nContent-Type: text/html; "
		"charset=UTF-8\r\nConnection: close\r\n\r\n";

	response += html.toUtf8();
	socket->write( response );
	socket->flush();
	socket->disconnectFromHost();
}
