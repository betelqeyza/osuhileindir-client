/*
 * osuhileindir.xyz Desktop Client - Updater
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "updatemanager.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QThread>

UpdateManager::UpdateManager( QObject *parent )
	: QObject( parent ),
	  m_manager( new QNetworkAccessManager( this ) ),
	  m_currentFileIndex( 0 ),
	  m_currentFile( nullptr ),
	  m_totalBytes( 0 ),
	  m_downloadedBytes( 0 )
{
	m_tempDir = QDir::tempPath() + "/osuhileindir_update";
	QDir().mkpath( m_tempDir );
}

void UpdateManager::setToken( const QString &token ) { m_token = token; }

void UpdateManager::fetchManifest( const QString &currentVersion, const QString &newVersion )
{
	QString url =
		QString( API_BASE_URL ) +
		QString( "/api/update/manifest?from=%1&to=%2" ).arg( currentVersion ).arg( newVersion );

	QNetworkRequest request( url );
	if ( !m_token.isEmpty() )
	{
		request.setRawHeader( "Authorization", ( "Bearer " + m_token ).toUtf8() );
	}
#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "fetchManifest: fetching from URL:" << url;
	qDebug() << "fetchManifest: using token:" << m_token;
#endif

	QNetworkReply *reply = m_manager->get( request );

	connect(
		reply, &QNetworkReply::finished, this, [this, reply]() { onManifestFinished( reply ); } );
}

void UpdateManager::onManifestFinished( QNetworkReply *reply )
{
	if ( reply->error() != QNetworkReply::NoError )
	{
		emit error( "Failed to fetch update manifest" );
		reply->deleteLater();
		return;
	}

	QJsonDocument doc = QJsonDocument::fromJson( reply->readAll() );
	QJsonObject obj = doc.object();

	m_filesToDownload = obj["files"].toArray();

	// calculate total size
	m_totalBytes = 0;
	for ( const QJsonValue &val : m_filesToDownload )
	{
		m_totalBytes += val.toObject()["size"].toInt();
	}

	emit manifestReceived( m_filesToDownload, m_totalBytes );

	reply->deleteLater();
}

void UpdateManager::downloadFiles( const QJsonArray &files )
{
	m_filesToDownload = files;
	m_currentFileIndex = 0;
	m_downloadedBytes = 0;
	downloadNextFile();
}

void UpdateManager::downloadNextFile()
{
	if ( m_currentFileIndex >= m_filesToDownload.size() )
	{
		// all files downloaded
		applyUpdates();
		return;
	}

	QJsonObject fileObj = m_filesToDownload[m_currentFileIndex].toObject();
	QString url = QString( API_BASE_URL ) + fileObj["url"].toString();
	QString path = fileObj["path"].toString();

#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "downloadNextFile: preparing URL:" << url;
	qDebug() << "downloadNextFile: using token:"
			 << ( m_token.isEmpty() ? QString( "<empty>" ) : m_token );
#endif

	// create temp file
	QString savePath = m_tempDir + "/" + path;
	QFileInfo fileInfo( savePath );
	QDir().mkpath( fileInfo.absolutePath() );

	m_currentFile = new QFile( savePath, this );
	if ( !m_currentFile->open( QIODevice::WriteOnly ) )
	{
		emit error( "Failed to create temp file: " + path );
		return;
	}

	// download
	QNetworkRequest request( url );
	if ( !m_token.isEmpty() )
	{
		request.setRawHeader( "Authorization", ( "Bearer " + m_token ).toUtf8() );
	}
	QNetworkReply *reply = m_manager->get( request );

	connect(
		reply, &QNetworkReply::downloadProgress, this, &UpdateManager::onFileDownloadProgress );
	connect( reply, &QNetworkReply::finished, this, &UpdateManager::onFileDownloadFinished );
	connect( reply,
			 &QNetworkReply::readyRead,
			 this,
			 [this, reply]()
			 {
				 if ( m_currentFile )
				 {
					 m_currentFile->write( reply->readAll() );
				 }
			 } );
}

void UpdateManager::onFileDownloadProgress( qint64 received, qint64 total )
{
	QJsonObject fileObj = m_filesToDownload[m_currentFileIndex].toObject();
	QString fileName = fileObj["path"].toString();

	// calculate overall progress
	qint64 currentFileProgress = received;
	qint64 totalProgress = m_downloadedBytes + currentFileProgress;
	int percentage = ( totalProgress * 100 ) / m_totalBytes;

	emit downloadProgress( percentage, fileName );
}

void UpdateManager::onFileDownloadFinished()
{
	QNetworkReply *reply = qobject_cast<QNetworkReply *>( sender() );

#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "onFileDownloadFinished: finished"
			 << reply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
	qDebug() << "onFileDownloadFinished: error:" << reply->errorString();
	qDebug() << "onFileDownloadFinished: url:" << reply->url().toString();

#endif

	if ( reply->error() != QNetworkReply::NoError )
	{
		emit error( "Download failed: " + reply->errorString() );
		reply->deleteLater();
		return;
	}

	if ( m_currentFile )
	{
		m_currentFile->close();

		QFileInfo fileInfo( m_currentFile->fileName() );

#ifdef OSUHILEINDIR_DEBUG
		qDebug() << "onFileDownloadFinished: file size:" << fileInfo.size() << "bytes";
#endif

		// verify hash
		QJsonObject fileObj = m_filesToDownload[m_currentFileIndex].toObject();
		QString expectedHash = fileObj["hash"].toString();

		if ( !verifyHash( m_currentFile->fileName(), expectedHash ) )
		{
			emit error( "Hash verification failed: " + fileObj["path"].toString() );
			reply->deleteLater();
			return;
		}

		// add to downloaded bytes
		m_downloadedBytes += fileObj["size"].toInt();

		m_currentFile->deleteLater();
		m_currentFile = nullptr;
	}

	m_currentFileIndex++;
	downloadNextFile();

	reply->deleteLater();
}

bool UpdateManager::verifyHash( const QString &filePath, const QString &expectedHash )
{
	QFile file( filePath );
	if ( !file.open( QIODevice::ReadOnly ) )
	{
#ifdef OSUHILEINDIR_DEBUG
		qDebug() << "verifyHash: failed to open file:" << filePath;
#endif
		return false;
	}

	QCryptographicHash hash( QCryptographicHash::Sha256 );
	hash.addData( file.readAll() );
	QString actualHash = hash.result().toHex().toUpper();

#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "verifyHash: file:" << filePath;
	qDebug() << "verifyHash: expected:" << expectedHash;
	qDebug() << "verifyHash: actual:" << actualHash;
	qDebug() << "verifyHash: match:" << ( actualHash == expectedHash.toUpper() );
#endif
	return actualHash == expectedHash.toUpper();
}

void UpdateManager::applyUpdates()
{
	QString appDir = QCoreApplication::applicationDirPath();

	// 1. close main app
	QProcess::execute( "taskkill", QStringList() << "/F" << "/IM" << "osuhileindir.exe" );
	QThread::msleep( 500 );

	// 2. copy files from temp to app dir
	for ( const QJsonValue &val : m_filesToDownload )
	{
		QJsonObject fileObj = val.toObject();
		QString path = fileObj["path"].toString();
		QString action = fileObj["action"].toString();

		QString source = m_tempDir + "/" + path;
		QString dest = appDir + "/" + path;

		if ( action == "delete" )
		{
			QFile::remove( dest );
			continue;
		}

		// backup old file
		if ( QFile::exists( dest ) )
		{
			QFile::remove( dest + ".bak" );
			QFile::rename( dest, dest + ".bak" );
		}

		// copy new file
		if ( !QFile::copy( source, dest ) )
		{
			// restore backup
			if ( QFile::exists( dest + ".bak" ) )
			{
				QFile::rename( dest + ".bak", dest );
			}
			emit error( "Failed to copy: " + path );
			return;
		}

		// remove backup
		QFile::remove( dest + ".bak" );
	}

	// 3. clean temp
	QDir( m_tempDir ).removeRecursively();

	emit updateComplete();
}

void UpdateManager::restartApplication()
{
	QString exePath = QCoreApplication::applicationDirPath() + "/osuhileindir.exe";
	QProcess::startDetached( exePath, QStringList() );
}