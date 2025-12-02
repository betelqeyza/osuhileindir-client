/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "storagemanager.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>

QJsonObject StorageManager::m_cachedUserData;

QString StorageManager::getKey() { return "osuhileindir_xyz_desktop_client_key_v1"; }

QString StorageManager::getAppDataPath()
{
#ifdef Q_OS_WIN
	QString base = QString::fromLocal8Bit( qgetenv( "APPDATA" ) );
	if ( base.isEmpty() )
	{
		base = QStandardPaths::writableLocation( QStandardPaths::AppDataLocation );
	}
	QString appData = QDir::fromNativeSeparators( base ) + "/osuhileindir.xyz";
#else
	QString appData = QStandardPaths::writableLocation( QStandardPaths::AppDataLocation );
#endif

	QDir dir( appData );
	if ( !dir.exists() )
	{
		dir.mkpath( "." );
	}
	return appData;
}

bool StorageManager::saveToken( const QString &token )
{
	QString path = getAppDataPath() + "/token.dat";
	QFile file( path );
	if ( !file.open( QIODevice::WriteOnly ) )
	{
		return false;
	}
	QString cleaned = token.trimmed();
	while ( cleaned.endsWith( '/' ) || cleaned.endsWith( '\\' ) )
	{
		cleaned.chop( 1 );
	}
	QByteArray encrypted = encryptToken( cleaned );
	file.write( encrypted );
	file.close();
	return true;
}

QString StorageManager::loadToken()
{
	QString path = getAppDataPath() + "/token.dat";
	QFile file( path );
	if ( !file.open( QIODevice::ReadOnly ) )
	{
		return QString();
	}
	QByteArray encrypted = file.readAll();
	file.close();
	QString token = decryptToken( encrypted ).trimmed();
	while ( token.endsWith( '/' ) || token.endsWith( '\\' ) )
	{
		token.chop( 1 );
	}
	return token;
}

void StorageManager::clearToken()
{
	QString path = getAppDataPath() + "/token.dat";
	QFile::remove( path );
}

void StorageManager::setUserData( const QJsonObject &userData )
{
	m_cachedUserData = userData;
#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "setUserData: userdata cached in memory";
#endif
}

QJsonObject StorageManager::getUserData() { return m_cachedUserData; }

void StorageManager::clearUserData()
{
	m_cachedUserData = QJsonObject();
#ifdef OSUHILEINDIR_DEBUG
	qDebug() << "clearUserData: userdata cleared from memory";
#endif
}

bool StorageManager::hasUserData() { return !m_cachedUserData.isEmpty(); }

/*
	don't judge me for this encryption method, it's just to prevent casual users
	from easily reading the token from the file system. it's not meant to be secure.
*/
QByteArray StorageManager::encryptToken( const QString &token )
{
	QByteArray key = getKey().toUtf8();
	QByteArray data = token.toUtf8();
	QByteArray encrypted;
	for ( int i = 0; i < data.size(); ++i )
	{
		encrypted.append( data[i] ^ key[i % key.size()] );
	}
	return encrypted.toBase64();
}

QString StorageManager::decryptToken( const QByteArray &encrypted )
{
	QByteArray key = getKey().toUtf8();
	QByteArray data = QByteArray::fromBase64( encrypted );
	QByteArray decrypted;
	for ( int i = 0; i < data.size(); ++i )
	{
		decrypted.append( data[i] ^ key[i % key.size()] );
	}
	return QString::fromUtf8( decrypted );
}