/*
 * osuhileindir.xyz Desktop Client - Updater
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "updatewindow.h"
#include <QApplication>
#include <QFontDatabase>
#include <QJsonArray>
#include <QTimer>
#include <QVBoxLayout>
#include "updatemanager.h"

UpdateWindow::UpdateWindow( const QString &currentVersion,
							const QString &newVersion,
							const QString &token,
							QWidget *parent )
	: QWidget( parent ),
	  m_updateManager( new UpdateManager( this ) ),
	  m_currentVersion( currentVersion ),
	  m_newVersion( newVersion )
{
	QFontDatabase::addApplicationFont( ":/fonts/fontawesome-webfont.ttf" );

	m_updateManager->setToken( token );

	setupUI();

	// signals
	connect( m_updateManager,
			 &UpdateManager::manifestReceived,
			 this,
			 &UpdateWindow::onManifestReceived );
	connect( m_updateManager,
			 &UpdateManager::downloadProgress,
			 this,
			 &UpdateWindow::onDownloadProgress );
	connect(
		m_updateManager, &UpdateManager::updateComplete, this, &UpdateWindow::onUpdateComplete );
	connect( m_updateManager, &UpdateManager::error, this, &UpdateWindow::onError );

	// start update process
	m_updateManager->fetchManifest( currentVersion, newVersion );
}

void UpdateWindow::setupUI()
{
	setWindowTitle( "osuhileindir.xyz Updater" );
	setFixedSize( 450, 200 );
	setWindowFlags( Qt::Window | Qt::WindowTitleHint | Qt::CustomizeWindowHint );

	QVBoxLayout *layout = new QVBoxLayout( this );
	layout->setSpacing( 15 );
	layout->setContentsMargins( 30, 30, 30, 30 );

	// Title
	m_titleLabel = new QLabel( QString( "Updating to v%1" ).arg( m_newVersion ), this );
	m_titleLabel->setStyleSheet( R"(
		font-size: 18px;
		font-weight: bold;
		color: #ff84c8;
	)" );
	m_titleLabel->setAlignment( Qt::AlignCenter );
	layout->addWidget( m_titleLabel );

	// status
	m_statusLabel = new QLabel( "Preparing update...", this );
	m_statusLabel->setStyleSheet( "font-size: 13px; color: #ccc;" );
	m_statusLabel->setAlignment( Qt::AlignCenter );
	layout->addWidget( m_statusLabel );

	// progress bar
	m_progressBar = new QProgressBar( this );
	m_progressBar->setMinimum( 0 );
	m_progressBar->setMaximum( 100 );
	m_progressBar->setValue( 0 );
	m_progressBar->setStyleSheet( R"(
		QProgressBar {
			border: 2px solid #2a2a50;
			border-radius: 8px;
			background-color: #1a1a35;
			height: 25px;
			text-align: center;
			color: white;
		}
		QProgressBar::chunk {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 #ff84c8, stop:1 #a78bfa);
			border-radius: 6px;
		}
	)" );
	layout->addWidget( m_progressBar );

	// file info
	m_fileLabel = new QLabel( "", this );
	m_fileLabel->setStyleSheet( "font-size: 11px; color: #888;" );
	m_fileLabel->setAlignment( Qt::AlignCenter );
	layout->addWidget( m_fileLabel );

	layout->addStretch();

	// dark theme
	setStyleSheet( "QWidget { background-color: #0a0a1f; color: #e0e0e0; }" );
}

void UpdateWindow::onManifestReceived( const QJsonArray &files, qint64 totalSize )
{
	m_statusLabel->setText(
		QString( "Downloading %1 files (%2)" ).arg( files.size() ).arg( formatSize( totalSize ) ) );

	// start download
	m_updateManager->downloadFiles( files );
}

void UpdateWindow::onDownloadProgress( int percentage, const QString &fileName )
{
	m_progressBar->setValue( percentage );
	m_fileLabel->setText( fileName );
}

void UpdateWindow::onUpdateComplete()
{
	m_progressBar->setValue( 100 );

	// fa-checkmark: \uf00c
	m_statusLabel->setText( QString::fromUtf8( "\uf00c" ) + " Update complete! Restarting..." );
	m_fileLabel->setText( "" );

	// wait 1 second then restart
	QTimer::singleShot( 1000,
						this,
						[this]()
						{
							m_updateManager->restartApplication();
							QApplication::quit();
						} );
}

void UpdateWindow::onError( const QString &error )
{
	// fa-times: \uf00d
	m_statusLabel->setText( QString::fromUtf8( "\uf00d" ) + " Update failed" );
	m_fileLabel->setText( error );
	m_progressBar->setStyleSheet( m_progressBar->styleSheet() +
								  "QProgressBar::chunk { background-color: #ff4444; }" );

	// auto-close after 5 seconds
	QTimer::singleShot( 5000, this, &QWidget::close );
}

QString UpdateWindow::formatSize( qint64 bytes )
{
	if ( bytes < 1024 ) return QString( "%1 B" ).arg( bytes );
	if ( bytes < 1024 * 1024 ) return QString( "%1 KB" ).arg( bytes / 1024.0, 0, 'f', 1 );
	return QString( "%1 MB" ).arg( bytes / ( 1024.0 * 1024.0 ), 0, 'f', 2 );
}