/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "NetworkChecker.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>

NetworkChecker::NetworkChecker( QObject *parent )
	: QObject( parent ),
	  m_manager( new QNetworkAccessManager( this ) ),
	  m_isConnected( false ),
	  m_recheckTimer( new QTimer( this ) )
{
	connect( m_manager, &QNetworkAccessManager::finished, this, &NetworkChecker::onCheckFinished );

	connect( m_recheckTimer, &QTimer::timeout, this, &NetworkChecker::checkConnection );
	m_recheckTimer->start( 30000 );
}

void NetworkChecker::checkConnection()
{
	QNetworkRequest request( QUrl( QString( API_BASE_URL ) + "/api/auth/ping" ) );
	request.setRawHeader( "User-Agent", "osuhileindir-desktop/1.0" );
	request.setRawHeader( "X-App-Version", QString( CURRENT_VERSION ).toUtf8() );

	// send token if available for subscription check
	if ( !m_userData.isEmpty() )
	{
		QString token = m_userData["token"].toString();
		if ( !token.isEmpty() )
		{
			request.setRawHeader( "Authorization", QString( "Bearer %1" ).arg( token ).toUtf8() );
		}
	}

	request.setAttribute( QNetworkRequest::RedirectPolicyAttribute,
						  QNetworkRequest::NoLessSafeRedirectPolicy );

	m_manager->get( request );
}

void NetworkChecker::setUserData( const QJsonObject &userData ) { m_userData = userData; }

void NetworkChecker::onCheckFinished( QNetworkReply *reply )
{
	bool wasConnected = m_isConnected;

	if ( reply->error() == QNetworkReply::NoError )
	{
		m_isConnected = true;

		QByteArray response = reply->readAll();
		QJsonDocument doc = QJsonDocument::fromJson( response );

		if ( doc.isObject() )
		{
			QJsonObject obj = doc.object();

			if ( obj.value( "updateRequired" ).toBool() )
			{
				QString latestVersion = obj.value( "version" ).toString();
				QString downloadUrl = obj.value( "downloadUrl" ).toString();
				emit updateRequired( latestVersion, downloadUrl );
			}
			else if ( obj.value( "updateAvailable" ).toBool() )
			{
				QString latestVersion = obj.value( "version" ).toString();
				QString downloadUrl = obj.value( "downloadUrl" ).toString();
				emit updateAvailable( latestVersion, downloadUrl );
			}

			// check subscription status from server
			if ( obj.contains( "subscriptionExpired" ) &&
				 obj.value( "subscriptionExpired" ).toBool() )
			{
#ifdef OSUHILEINDIR_DEBUG
				qDebug() << "onCheckFinished: server reports subscription expired";
				if ( obj.contains( "subscriptionExpiryUnix" ) )
				{
					qint64 expiryUnix = obj.value( "subscriptionExpiryUnix" ).toInteger();
					QDateTime expiryDate = QDateTime::fromSecsSinceEpoch( expiryUnix );
					qDebug() << "onCheckFinished: expiry date:"
							 << expiryDate.toString( Qt::ISODate );
				}
#endif
				emit subscriptionExpired();
			}
		}

		if ( !wasConnected )
		{
			emit connectionRestored();
		}
	}
	else
	{
		m_isConnected = false;

		if ( wasConnected )
		{
			emit connectionLost();
		}
	}

	emit connectionStatusChanged( m_isConnected );
	reply->deleteLater();
}