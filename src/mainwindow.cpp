/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "mainwindow.h"
#include <QApplication>
#include <QBoxLayout>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QIcon>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include <QTextStream>
#include <QUrlQuery>
#include "apimanager.h"
#include "storagemanager.h"

MainWindow::MainWindow( QWidget *parent )
	: QMainWindow( parent ),
	  m_stackedWidget( new QStackedWidget( this ) ),
	  m_loginWindow( new LoginWindow( this ) ),
	  m_appWindow( nullptr ),
	  m_networkChecker( new NetworkChecker( this ) ),
	  m_connectionStatus( new QLabel( this ) ),
	  m_loadingWidget( nullptr )
{
	int fontId = QFontDatabase::addApplicationFont( ":/fonts/Font Awesome 6 Free-Solid-900.otf" );
	if ( fontId != -1 )
		m_fontAwesomeFamily = QFontDatabase::applicationFontFamilies( fontId ).at( 0 );

	setupUI();
	applyDarkTheme();
	registerProtocolHandler();
	setupNetworkChecker();

	m_networkChecker->checkConnection();

	auto checkConnectionAndAutoLogin = [this]()
	{
		if ( !m_networkChecker->isConnected() )
		{
			QMessageBox::critical( this,
								   "Connection Required",
								   "Cannot connect to server!\n\n"
								   "Please check:\n"
								   "• Internet connection\n"
								   "• Server is running (" +
									   QString( API_BASE_URL ) +
									   ")\n"
									   "• Firewall settings\n\n"
									   "Application will now close." );
			QApplication::quit();
			return;
		}

		QString token = StorageManager::loadToken();
		if ( !token.isEmpty() )
		{
			ApiManager *api = new ApiManager( this );

			auto onProfileReceived = [this, token]( const QJsonObject &user )
			{
				QJsonObject userWithToken = user;
				userWithToken["token"] = token;
				StorageManager::setUserData( userWithToken );
				onLoginSuccess( userWithToken );
			};

			connect( api, &ApiManager::profileReceived, this, onProfileReceived );

			auto onErrorOccurred = [this]( const QString &err )
			{
#ifdef OSUHILEINDIR_DEBUG
				qDebug() << "onErrorOccurred: autlogin failed:" << err;
#endif
				StorageManager::clearToken();
				m_stackedWidget->setCurrentWidget( m_loginWindow );
			};

			connect( api, &ApiManager::errorOccurred, this, onErrorOccurred );

			api->getUserProfile( token );
		}
		else
		{
			m_stackedWidget->setCurrentWidget( m_loginWindow );
		}
	};

	QTimer::singleShot( 2000, this, checkConnectionAndAutoLogin );	// wait 2s before checking
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
	setWindowTitle( "osuhileindir - " + QString( CURRENT_VERSION ) + " - PRIVATE BETA" );
	setWindowFlags( Qt::Window | Qt::WindowTitleHint | Qt::WindowCloseButtonHint |
					Qt::WindowMinimizeButtonHint | Qt::CustomizeWindowHint );

	setMinimumSize( 550, 450 );
	resize( 550, 450 );

	m_stackedWidget = new QStackedWidget( this );
	setCentralWidget( m_stackedWidget );

	m_loadingWidget = new QWidget( this );
	QVBoxLayout *loadingLayout = new QVBoxLayout( m_loadingWidget );
	loadingLayout->setAlignment( Qt::AlignCenter );

	QLabel *loadingIcon = new QLabel( NULL, m_loadingWidget );
	if ( !m_fontAwesomeFamily.isEmpty() )
	{
		QFont faFont( "Font Awesome 6 Free Solid", 9 );
		loadingIcon->setFont( faFont );
		loadingIcon->setText( QString::fromUtf8( "\uf110" ) );	// fa-spinner
		loadingIcon->setStyleSheet( "font-size: 48px;" );
		loadingIcon->setAlignment( Qt::AlignCenter );
		loadingLayout->addWidget( loadingIcon );
	}

	QLabel *loadingText = new QLabel( "Connecting to server...", m_loadingWidget );
	loadingText->setStyleSheet( R"(
		font-size: 16px;
		color: #e0e0e0;
		margin-top: 20px;
	)" );
	loadingText->setAlignment( Qt::AlignCenter );
	loadingLayout->addWidget( loadingText );

	m_stackedWidget->addWidget( m_loadingWidget );

	m_loginWindow = new LoginWindow( this );
	connect( m_loginWindow, &LoginWindow::loginSuccess, this, &MainWindow::onLoginSuccess );
	m_stackedWidget->addWidget( m_loginWindow );

	m_stackedWidget->setCurrentWidget( m_loadingWidget );
}

void MainWindow::applyDarkTheme()
{
	setStyleSheet( R"(
        QMainWindow {
            background-color: #0a0a1f;
        }
        QWidget {
            background-color: #0a0a1f;
            color: #e0e0e0;
            font-family: 'Segoe UI', Arial, sans-serif;
        }
        QPushButton {
            background-color: #ff84c8;
            color: #0a0a1f;
            border: none;
            border-radius: 8px;
            padding: 12px 25px;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #ff54b2;
        }
        QPushButton:pressed {
            background-color: #ff2490;
        }
        QPushButton:disabled {
            background-color: #555;
            color: #888;
        }
    )" );
}

void MainWindow::onLoginSuccess( const QJsonObject &userData )
{
	m_networkChecker->setUserData( userData );

	// update userid label
	QString userId = userData["id"].toString();
	if ( !userId.isEmpty() )
	{
		m_userIdLabel->setText( QString( "ID: %1" ).arg( userId ) );
		m_userIdLabel->setToolTip( QString( "User ID: %1" ).arg( userId ) );
	}

	if ( m_loginWindow )
	{
		m_loginWindow->resetUI();
	}
	// create app window if not exists
	if ( !m_appWindow )
	{
		m_appWindow = new AppWindow( userData, this );
		m_stackedWidget->addWidget( m_appWindow );
		connect( m_appWindow, &AppWindow::logoutRequested, this, &MainWindow::handleLogout );
	}

	// switch to app window
	m_stackedWidget->setCurrentWidget( m_appWindow );

	adjustSize();
	setFixedSize( 650, 550 );
}

void MainWindow::handleLogout()
{
	StorageManager::clearToken();

	// reset userid label
	m_userIdLabel->setText( "ID: -" );
	m_userIdLabel->setToolTip( "" );

	if ( m_appWindow )
	{
		m_stackedWidget->removeWidget( m_appWindow );
		m_appWindow->deleteLater();
		m_appWindow = nullptr;
	}

	if ( m_loginWindow )
	{
		m_loginWindow->resetUI();
	}

	m_stackedWidget->setCurrentWidget( m_loginWindow );
	setFixedSize( 550, 450 );
}

void MainWindow::handleProtocolUrl( const QString &url )
{
	// parse osuhileindir://token=JWT_TOKEN_HERE
	if ( !url.startsWith( "osuhileindir://" ) )
	{
		return;
	}

#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "handleProtocolUrl: full url:" << url;
#endif

	QString urlPath = url.mid( 15 );  // Remove "osuhileindir://"

#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "handleProtocolUrl: url path:" << urlPath;
#endif
	QUrl qUrl( "http://dummy?" + urlPath );	 // parse as query string
	QUrlQuery query( qUrl );
	QString token = query.queryItemValue( "token", QUrl::FullyDecoded );

#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "handleProtocolUrl: parsed token length:" << token.length();
	qDebug() << "handleProtocolUrl: token ends with:"
			 << ( token.isEmpty() ? "emptyas" : token.right( 5 ) );
#endif
	if ( token.isEmpty() )
	{
		QMessageBox::warning( this, "Login Failed", "No token received from browser." );
		return;
	}

	// clean any trailing slashes that might have been added during URL parsing
	while ( token.endsWith( '/' ) || token.endsWith( '\\' ) )
	{
		token.chop( 1 );
#ifdef OSUHILEINDIR_DEBUG
		qDebug() << "handleProtocolUrl: removed trailing slash, new length:" << token.length();
#endif
	}

	// basic validation: JWT should contain 2 dots
	int dotCount = token.count( '.' );
	if ( dotCount != 2 )
	{
		QMessageBox::warning( this,
							  "Token Format Warning",
							  QString( "Unexpected token format (dot count %1). "
									   "Attempting anyway.\nLength: %2" )
								  .arg( dotCount )
								  .arg( token.length() ) );
	}

#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "handleProtocolUrl: final token to save:" << token.left( 20 ) << "..."
			 << token.right( 10 );
#endif

	// save token
	StorageManager::saveToken( token );

	// reset login window UI immediately
	if ( m_loginWindow )
	{
		// prevent timeout popup if the timer fires around this time
		m_loginWindow->suppressNextTimeoutMessage();
		m_loginWindow->resetUI();
	}

	ApiManager *api = new ApiManager( this );

	auto onProfileReceived = [this, token]( const QJsonObject &user )
	{
		QJsonObject userWithToken = user;
		userWithToken["token"] = token;
		StorageManager::setUserData( userWithToken );
		onLoginSuccess( userWithToken );
		QMessageBox::information( this, "Login Successful", "Welcome back!" );
	};

	connect( api, &ApiManager::profileReceived, this, onProfileReceived );

	auto onErrorOccurred = [this]( const QString &err )
	{
		QMessageBox::critical( this,
							   "Login Failed",
							   "Failed to fetch profile:\n" + err +
								   "\n\nIf HTTP 401 Invalid Token. Kill yourself and try again." );
		StorageManager::clearToken();

		if ( m_loginWindow )
		{
			m_loginWindow->resetUI();
			m_stackedWidget->setCurrentWidget( m_loginWindow );
		}
	};

	connect( api, &ApiManager::errorOccurred, this, onErrorOccurred );

	api->getUserProfile( token );
}

void MainWindow::registerProtocolHandler()
{
#ifdef Q_OS_WIN
	// register osuhileindir:// protocol in windows registry
	QSettings reg( "HKEY_CURRENT_USER\\Software\\Classes\\osuhileindir", QSettings::NativeFormat );
	QString appPath = QDir::toNativeSeparators( QApplication::applicationFilePath() );

	reg.setValue( ".", "URL:osuhileindir Protocol" );
	reg.setValue( "URL Protocol", "" );
	reg.setValue( "DefaultIcon/.", appPath + ",1" );
	reg.setValue( "shell/open/command/.", "\"" + appPath + "\" \"%1\"" );
#elif defined( Q_OS_LINUX )
	// register osuhileindir:// protocol in linux using xdg
	QString appPath = QApplication::applicationFilePath();
	QString homeDir = QDir::homePath();
	QString desktopFilePath = homeDir + "/.local/share/applications/osuhileindir.desktop";

	// create .local/share/applications directory if it doesn't exist
	QDir appDir( homeDir + "/.local/share/applications" );
	if ( !appDir.exists() )
	{
		appDir.mkpath( "." );
	}

	// create .desktop file content
	QString desktopContent = QString(
								 "[Desktop Entry]\n"
								 "Type=Application\n"
								 "Name=osuhileindir\n"
								 "Exec=%1 %u\n"
								 "Icon=%1\n"
								 "Terminal=false\n"
								 "MimeType=x-scheme-handler/osuhileindir;\n"
								 "Categories=Network;\n" )
								 .arg( appPath );

	// write .desktop file
	QFile desktopFile( desktopFilePath );
	if ( desktopFile.open( QIODevice::WriteOnly | QIODevice::Text ) )
	{
		QTextStream out( &desktopFile );
		out << desktopContent;
		desktopFile.close();

		// make it executable
		desktopFile.setPermissions( QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
									QFile::ReadGroup | QFile::ExeGroup | QFile::ReadOther |
									QFile::ExeOther );

		// register with xdg-mime
		QProcess::execute( "xdg-mime",
						   QStringList() << "default"
										 << "osuhileindir.desktop"
										 << "x-scheme-handler/osuhileindir" );

		// update desktop database
		QProcess::execute( "update-desktop-database",
						   QStringList() << homeDir + "/.local/share/applications" );
	}
#elif defined( Q_OS_MACOS )
	// macos uses Info.plist for protocol handlers
#endif
}

void MainWindow::setupNetworkChecker()
{
	QString updaterPath = QCoreApplication::applicationDirPath() + "/osuhileindir-updater.exe";

	// create container widget for both labels
	QWidget *statusContainer = new QWidget( this );
	QHBoxLayout *statusLayout = new QHBoxLayout( statusContainer );
	statusLayout->setContentsMargins( 0, 0, 0, 0 );
	statusLayout->setSpacing( 0 );

	// userid label (left side)
	m_userIdLabel = new QLabel( this );
	m_userIdLabel->setStyleSheet( "color: #888888; padding-left: 10px; font-size: 10px;" );
	m_userIdLabel->setText( "ID: -" );
	statusLayout->addWidget( m_userIdLabel );

	// add stretch to push connection status to the right
	statusLayout->addStretch();

	// connection status (right side)
	m_connectionStatus->setStyleSheet( "color: #888888; padding-right: 10px; font-size: 10px;" );
	statusLayout->addWidget( m_connectionStatus );

	statusBar()->addPermanentWidget( statusContainer, 1 );
	statusBar()->setSizeGripEnabled( false );

	auto onConnectionStatusChanged = [this]( bool connected )
	{
		if ( connected )
		{
			m_connectionStatus->setText( "Connected" );
			m_connectionStatus->setStyleSheet( "color: #00ff88; padding-right: 10px;" );
		}
		else
		{
			m_connectionStatus->setText( "No Connection" );
			m_connectionStatus->setStyleSheet( "color: #ff4444; padding-right: 10px;" );
		}
	};

	connect( m_networkChecker,
			 &NetworkChecker::connectionStatusChanged,
			 this,
			 onConnectionStatusChanged );

	auto onConnectionLost = [this]()
	{
		QMessageBox::warning( this,
							  "Connection Lost",
							  "Server connection lost!\n\n"
							  "The application will continue trying to reconnect.\n"
							  "Some features may be unavailable." );

		if ( m_appWindow )
		{
			m_appWindow->setEnabled( false );
		}
	};

	connect( m_networkChecker, &NetworkChecker::connectionLost, this, onConnectionLost );

	auto onConnectionRestored = [this]()
	{
		// QMessageBox::information(this, "Connection Restored",
		//    "Server connection has been restored!");

		if ( m_appWindow )
		{
			m_appWindow->setEnabled( true );
		}
	};

	connect( m_networkChecker, &NetworkChecker::connectionRestored, this, onConnectionRestored );

	auto onSubscriptionExpired = [this]()
	{
		QMessageBox::critical(
			this,
			"Subscription Expired",
			"Your subscription has expired!\n\n"
			"Please renew your subscription to continue using the application." );
		QApplication::quit();
	};

	connect( m_networkChecker, &NetworkChecker::subscriptionExpired, this, onSubscriptionExpired );

	auto onUpdateRequired =
		[this, updaterPath]( const QString &version, const QString &downloadUrl )
	{
		QMessageBox msgBox( this );
		msgBox.setWindowTitle( "Update Required" );
		msgBox.setIcon( QMessageBox::Critical );
		msgBox.setText( QString( "Your version is outdated!\n\n"
								 "Current: " +
								 QString( CURRENT_VERSION ) +
								 "\n"
								 "Required: %1\n\n"
								 "Please download the latest version to continue." )
							.arg( version ) );

		QPushButton *downloadBtn = msgBox.addButton( "Download Update", QMessageBox::AcceptRole );
		QPushButton *exitBtn = msgBox.addButton( "Exit", QMessageBox::RejectRole );

		msgBox.setStyleSheet( R"(
			QLabel {
				color: #e0e0e0;
				font-size: 13px;
			}
			QPushButton {
				background-color: #ff84c8;
				color: #ffffff;
				border: none;
				border-radius: 6px;
				padding: 8px 20px;
				font-size: 12px;
				font-weight: bold;
				min-width: 100px;
			}
			QPushButton:hover {
				background-color: #ff94d8;
			}
		)" );

		msgBox.exec();

		QPushButton *clickedBtn = qobject_cast<QPushButton *>( msgBox.clickedButton() );

		if ( clickedBtn == exitBtn )
		{
			QApplication::quit();
			return;
		}

		if ( clickedBtn == downloadBtn )
		{
			if ( !QFile::exists( updaterPath ) )
			{
				QDesktopServices::openUrl( QUrl( downloadUrl ) );
				QMessageBox::information( this,
										  "Updater Not Found",
										  "Updater executable not found.\n"
										  "The download page will be opened in your browser." );
				return;
			}

			QStringList arguments;
			QString token = StorageManager::loadToken();
			arguments << QString( CURRENT_VERSION ) << version << token;

			if ( QProcess::startDetached( updaterPath, arguments ) )
			{
				QApplication::quit();
			}
			else
			{
				QMessageBox::critical(
					this, "Failed to Start Updater", "Could not start the updater application." );
			}
		}
	};

	connect( m_networkChecker, &NetworkChecker::updateRequired, this, onUpdateRequired );

	auto onUpdateAvailable =
		[this, updaterPath]( const QString &version, const QString &downloadUrl )
	{
		static bool shown = false;
		if ( shown ) return;
		shown = true;

		QMessageBox msgBox( this );
		msgBox.setWindowTitle( "Update Available" );
		msgBox.setIcon( QMessageBox::Information );
		msgBox.setText( QString( "A new version is available!\n\n"
								 "Current: " +
								 QString( CURRENT_VERSION ) +
								 "\n"
								 "Latest: %1\n\n"
								 "Would you like to download it?" )
							.arg( version ) );

		QPushButton *downloadBtn = msgBox.addButton( "Download", QMessageBox::AcceptRole );
		QPushButton *laterBtn = msgBox.addButton( "Later", QMessageBox::RejectRole );

		msgBox.setStyleSheet( R"(
			QLabel {
				color: #e0e0e0;
				font-size: 13px;
			}
			QPushButton {
				background-color: #a78bfa;
				color: #ffffff;
				border: none;
				border-radius: 6px;
				padding: 8px 20px;
				font-size: 12px;
				font-weight: bold;
				min-width: 80px;
			}
			QPushButton:hover {
				background-color: #b89bff;
			}
		)" );

		msgBox.exec();

		QPushButton *clickedBtn = qobject_cast<QPushButton *>( msgBox.clickedButton() );

		if ( clickedBtn == downloadBtn )
		{
			if ( !QFile::exists( updaterPath ) )
			{
				QDesktopServices::openUrl( QUrl( downloadUrl ) );
				QMessageBox::information( this,
										  "Updater Not Found",
										  "Updater executable not found.\n"
										  "The download page will be opened in your browser." );
				return;
			}

			QStringList arguments;
			QString token = StorageManager::loadToken();
			arguments << QString( CURRENT_VERSION ) << version << token;

			if ( QProcess::startDetached( updaterPath, arguments ) )
			{
				QApplication::quit();
			}
			else
			{
				QMessageBox::critical(
					this, "Failed to Start Updater", "Could not start the updater application." );
			}
		}
		else if ( clickedBtn == laterBtn )
		{
			// do nothing
		}
	};

	connect( m_networkChecker, &NetworkChecker::updateAvailable, this, onUpdateAvailable );
}
