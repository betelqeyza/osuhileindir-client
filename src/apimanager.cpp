/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "apimanager.h"
#include <QJsonDocument>
#include <QNetworkRequest>

ApiManager::ApiManager( QObject *parent )
	: QObject( parent ),
	  m_networkManager( new QNetworkAccessManager( this ) ),
	  m_apiBaseUrl( QString( API_BASE_URL ) + "/api/auth" )
{
}

ApiManager::~ApiManager() {}

QString ApiManager::getDiscordAuthUrl() const { return m_apiBaseUrl + "/discord"; }

QString ApiManager::getDesktopBridgeUrl() const { return m_apiBaseUrl + "/desktop-bridge"; }

void ApiManager::getUserProfile( const QString &token )
{
	QNetworkRequest request( QUrl( m_apiBaseUrl + "/me" ) );
	request.setHeader( QNetworkRequest::ContentTypeHeader, "application/json" );
	request.setRawHeader( "Authorization", QString( "Bearer %1" ).arg( token ).toUtf8() );
	request.setRawHeader( "User-Agent", "osuhileindir-desktop/1.0" );

	QNetworkReply *reply = m_networkManager->get( request );
	connect( reply, &QNetworkReply::finished, this, &ApiManager::onProfileReplyFinished );
}

void ApiManager::onProfileReplyFinished()
{
	QNetworkReply *reply = qobject_cast<QNetworkReply *>( sender() );
	if ( !reply ) return;

	if ( reply->error() == QNetworkReply::NoError )
	{
		QByteArray response = reply->readAll();
		QJsonDocument doc = QJsonDocument::fromJson( response );

		if ( !doc.isNull() && doc.isObject() )
		{
			QJsonObject obj = doc.object();
			if ( obj.contains( "user" ) )
			{
				emit profileReceived( obj["user"].toObject() );
			}
			else
			{
				emit errorOccurred( "Invalid response format" );
			}
		}
		else
		{
			emit errorOccurred( "Failed to parse JSON" );
		}
	}
	else
	{
		int statusCode = reply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
		QByteArray body = reply->readAll();
		QString snippet = QString::fromUtf8( body.left( 200 ) );
		emit errorOccurred( QString( "HTTP %1 - %2\n%3" )
								.arg( statusCode )
								.arg( reply->errorString() )
								.arg( snippet ) );
	}

	reply->deleteLater();
}
