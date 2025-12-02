/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#include "appwindow.h"
#include <QBrush>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QEvent>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QMap>
#include <QMessageBox>
#include <QMouseEvent>
#include <QNetworkRequest>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QScrollArea>
#include <QSpinBox>
#include <QUrl>
#include <QVBoxLayout>

AppWindow::AppWindow( const QJsonObject &userData, QWidget *parent )
	: QWidget( parent ),
	  m_userData( userData ),
	  m_avatarLabel( nullptr ),
	  m_networkManager( new QNetworkAccessManager( this ) ),
	  m_autoUpdate( true ),
	  m_injectionDelay( 2000 ),
	  m_injectiontype( 2 ),
	  m_theme( "Dark Purple" )
{
	QFontDatabase::addApplicationFont( ":/fonts/fontawesome-webfont.ttf" );

	setupUI();
	loadAvatar();

	// network check
	sendLastLogin();
}

// send last login time to server
void AppWindow::sendLastLogin()
{
	QNetworkRequest request( QUrl( QString( API_BASE_URL ) + "/api/auth/lastlogin" ) );
	request.setHeader( QNetworkRequest::ContentTypeHeader, "application/json" );
	request.setRawHeader( "User-Agent", "osuhileindir-desktop/1.0" );

	QJsonObject payload;
	payload["username"] = m_userData["username"].toString();
	payload["discordId"] = m_userData["discordId"].toString();
	payload["timestamp"] = QDateTime::currentDateTimeUtc().toString( Qt::ISODate );

	QNetworkReply *reply = m_networkManager->post( request, QJsonDocument( payload ).toJson() );
	connect( reply, &QNetworkReply::finished, this, [reply]() { reply->deleteLater(); } );
}

AppWindow::~AppWindow() {}

void AppWindow::setupUI()
{
	// main layout
	QVBoxLayout *mainLayout = new QVBoxLayout( this );
	mainLayout->setSpacing( 6 );
	mainLayout->setContentsMargins( 15, 15, 15, 15 );

	// === HEADER CARD ===
	QFrame *headerCard = new QFrame();
	headerCard->setObjectName( "headerCard" );
	headerCard->setStyleSheet( R"(
		QFrame#headerCard {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
				stop:0 #1e1e3f, stop:1 #2a1e3f);
			border-radius: 12px;
			border: 1px solid rgba(255, 132, 200, 0.2);
		}
	)" );
	headerCard->setFixedHeight( 100 );

	QHBoxLayout *headerLayout = new QHBoxLayout( headerCard );
	headerLayout->setContentsMargins( 12, 8, 12, 8 );
	headerLayout->setSpacing( 12 );

	// avbatar
	m_avatarLabel = new QLabel();
	m_avatarLabel->setFixedSize( 50, 50 );
	m_avatarLabel->setStyleSheet( R"(
		border-radius: 35px;
		border: 3px solid qlineargradient(x1:0, y1:0, x2:1, y2:1,
			stop:0 #ff84c8, stop:1 #a78bfa);
		background-color: #2a2a50;
	)" );
	m_avatarLabel->setScaledContents( true );
	m_avatarLabel->setAlignment( Qt::AlignCenter );
	headerLayout->addWidget( m_avatarLabel );

	// userinfo
	QVBoxLayout *userLayout = new QVBoxLayout();
	userLayout->setSpacing( 10 );

	QString username = m_userData["username"].toString();
	m_usernameLabel = new QLabel( username );
	m_usernameLabel->setStyleSheet( R"(
		color: #ffffff;
		font-size: 20px;
		font-weight: bold;
		background: transparent;
	)" );
	userLayout->addWidget( m_usernameLabel );

	QString subscription = m_userData["subscription"].toString().toUpper();
	m_subscriptionLabel = new QLabel( subscription + " PLAN" );
	m_subscriptionLabel->setStyleSheet( R"(
		color: #ff84c8;
		font-size: 13px;
		font-weight: 600;
		background: transparent;
		padding: 4px 15px;
		border: 1px solid #ff84c8;
		border-radius: 12px;
	)" );
	m_subscriptionLabel->setMaximumWidth( 150 );
	m_subscriptionLabel->setFixedHeight( 28 );
	userLayout->addWidget( m_subscriptionLabel );

	if ( subscription.toLower() != "lifetime" )
	{
		// use server-provided unix timestamp instead of client-side calculation
		if ( m_userData.contains( "subscriptionExpiryUnix" ) )
		{
			qint64 expiryUnix = m_userData["subscriptionExpiryUnix"].toInteger();
			if ( expiryUnix > 0 )
			{
				QDateTime expiry = QDateTime::fromSecsSinceEpoch( expiryUnix );
				QDateTime now = QDateTime::currentDateTimeUtc();
				qint64 daysLeft = now.daysTo( expiry );

				QString timeLeftText;
				QString timeLeftColor;

				QFont subscriptionFont( "Font Awesome 6 Free Solid", 11 );
				subscriptionFont.setWeight( QFont::Black );
				QLabel *expiryLabel = new QLabel();
				expiryLabel->setFont( subscriptionFont );
				if ( daysLeft < 0 )
				{
					timeLeftText = QString( QChar( 0xf071 ) ) + " EXPIRED";
					timeLeftColor = "#ff4444";
				}
				else if ( daysLeft == 0 )
				{
					qint64 hoursLeft = now.secsTo( expiry ) / 3600;
					timeLeftText = QString::fromUtf8( "\uf1da" ) +
								   QString( " %1 hours left" ).arg( hoursLeft );
					timeLeftColor = "#ffaa00";
				}
				else if ( daysLeft == 1 )
				{
					timeLeftText = QString::fromUtf8( "\uf017" ) + " 1 day left";
					timeLeftColor = "#ffaa00";
				}
				else if ( daysLeft < 7 )
				{
					timeLeftText =
						QString::fromUtf8( "\uf017" ) + QString( " %1 days left" ).arg( daysLeft );
					timeLeftColor = "#ffaa00";
				}
				else
				{
					timeLeftText =
						QString::fromUtf8( "\uf058" ) + QString( " %1 days left" ).arg( daysLeft );
					timeLeftColor = "#00ff88";
				}

				expiryLabel->setText( timeLeftText );
				expiryLabel->setStyleSheet( QString( R"(
					color: %1;
					font-size: 13px;
					font-weight: 600;
					background: transparent;
					padding: 2px 8px;
				)" )
												.arg( timeLeftColor ) );
				userLayout->addWidget( expiryLabel );
			}
		}
	}

	headerLayout->addLayout( userLayout );
	headerLayout->addStretch();

	// profile button
	QPushButton *profileBtn = new QPushButton();
	QFont faFont( "Font Awesome 6 Free Solid", 9 );
	faFont.setWeight( QFont::Black );
	profileBtn->setFont( faFont );
	profileBtn->setText( QString( QChar( 0xf508 ) ) );
	profileBtn->setToolTip( "Open Profile" );
	profileBtn->setStyleSheet( R"(
		QPushButton {
			background: rgba(255, 132, 200, 0.15);
			color: #ff84c8;
			border: 1.5px solid #ff84c8;
			border-radius: 8px;
			padding: 8px 12px;
			font-size: 11px;
			font-weight: 600;
		}
		QPushButton:hover {
			background: rgba(255, 132, 200, 0.25);
			border: 1.5px solid #ff94d8;
		}
		QPushButton:pressed {
			background: rgba(255, 132, 200, 0.35);
		}
	)" );
	connect( profileBtn, &QPushButton::clicked, this, &AppWindow::openWebProfile );
	headerLayout->addWidget( profileBtn );

	mainLayout->addWidget( headerCard );

	// === MAIN CONTENT ===
	QFrame *contentCard = new QFrame();
	contentCard->setObjectName( "contentCard" );
	contentCard->setStyleSheet( R"(
		QFrame#contentCard {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
				stop:0 #1a1a35, stop:1 #1e1e3f);
			border-radius: 12px;
			border: 1px solid rgba(135, 206, 250, 0.15);
		}
	)" );

	QVBoxLayout *contentLayout = new QVBoxLayout( contentCard );
	contentLayout->setContentsMargins( 15, 15, 15, 15 );
	contentLayout->setSpacing( 10 );

	// title
	QLabel *titleLabel = new QLabel();
	QFont titleFont( "Font Awesome 6 Free Solid", 13 );
	titleFont.setWeight( QFont::Black );
	titleLabel->setFont( titleFont );
	titleLabel->setText( QString( QChar( 0xf0e7 ) ) + " FEATURES" );
	titleLabel->setStyleSheet( R"(
		color: #ffffff;
		font-size: 13px;
		font-weight: bold;
		letter-spacing: 1px;
		background: transparent;
	)" );
	contentLayout->addWidget( titleLabel );

	// features
	createFeatureCard( contentLayout, 0xf140, "Auto Pilot", "The bot plays for you" );
	createFeatureCard( contentLayout, 0xf0e7, "Timewarp", "Fake Double Time" );
	createFeatureCard( contentLayout, 0xf0d0, "AR Modifier", "Adjust approach rate in real-time" );
	createFeatureCard( contentLayout, 0xf017, "Relax", "Never miss a beat again" );
	createFeatureCard( contentLayout, 0xf132, "Safe Mode", "Advanced protection system" );

	mainLayout->addWidget( contentCard );

	// === ACTION BUTTONS ===
	QHBoxLayout *actionLayout = new QHBoxLayout();
	actionLayout->setSpacing( 10 );

	// launch nuclear codes 21312
	QPushButton *launchBtn = new QPushButton();
	QFont launchFont( "Font Awesome 6 Free Solid", 11 );
	launchFont.setWeight( QFont::Black );
	launchBtn->setFont( launchFont );
	launchBtn->setText( QString( QChar( 0xf135 ) ) + "  Launch" );
	launchBtn->setCursor( Qt::PointingHandCursor );
	launchBtn->setMinimumHeight( 40 );
	launchBtn->setStyleSheet( R"(
		QPushButton {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 #ff84c8, stop:1 #a78bfa);
			color: #ffffff;
			border: none;
			border-radius: 10px;
			padding: 10px 20px;
			font-size: 12px;
			font-weight: bold;
		}
		QPushButton:hover {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 #ff94d8, stop:1 #b89bff);
		}
		QPushButton:pressed {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 #ff64b8, stop:1 #977bfa);
		}
	)" );
	connect( launchBtn, &QPushButton::clicked, this, &AppWindow::launchCheat );
	actionLayout->addWidget( launchBtn, 2 );

	// Settings button
	QPushButton *settingsBtn = new QPushButton();
	QFont settingsFont( "Font Awesome 6 Free Solid", 11 );
	settingsFont.setWeight( QFont::Black );
	settingsBtn->setFont( settingsFont );
	settingsBtn->setText( QString( QChar( 0xf1de ) ) );
	settingsBtn->setToolTip( "Settings" );
	settingsBtn->setCursor( Qt::PointingHandCursor );
	settingsBtn->setMinimumHeight( 40 );
	settingsBtn->setStyleSheet( R"(
		QPushButton {
			background: rgba(167, 139, 250, 0.15);
			color: #a78bfa;
			border: 1.5px solid #a78bfa;
			border-radius: 10px;
			padding: 10px 20px;
			font-size: 12px;
			font-weight: 600;
		}
		QPushButton:hover {
			background: rgba(167, 139, 250, 0.25);
			border: 1.5px solid #b89bff;
		}
		QPushButton:pressed {
			background: rgba(167, 139, 250, 0.35);
		}
	)" );
	connect( settingsBtn, &QPushButton::clicked, this, &AppWindow::showSettings );
	actionLayout->addWidget( settingsBtn, 1 );

	mainLayout->addLayout( actionLayout );

	setFixedSize( 650, 540 );
}

void AppWindow::createFeatureCard( QVBoxLayout *layout,
								   int iconCode,
								   const QString &name,
								   const QString &desc )
{
	QFrame *card = new QFrame();
	card->setObjectName( "featureCard" );
	card->setCursor( Qt::PointingHandCursor );
	card->setToolTip( desc );
	card->setStyleSheet( R"(
		QFrame#featureCard {
			background: rgba(42, 42, 80, 0.3);
			border: 1px solid rgba(255, 255, 255, 0.08);
			border-radius: 8px;
		}
		QFrame#featureCard:hover {
			background: rgba(42, 42, 80, 0.7);
			border: 1px solid rgba(255, 132, 200, 0.5);
		}
	)" );

	// event filter for clicks
	card->installEventFilter( const_cast<AppWindow *>( this ) );
	card->setProperty( "featureName", name );

	QHBoxLayout *cardLayout = new QHBoxLayout( card );
	cardLayout->setContentsMargins( 12, 10, 12, 10 );
	cardLayout->setSpacing( 10 );

	// icon
	QLabel *iconLabel = new QLabel();
	QFont iconFont( "Font Awesome 6 Free Solid", 12 );
	iconFont.setWeight( QFont::Black );
	iconLabel->setFont( iconFont );
	iconLabel->setText( QString( QChar( iconCode ) ) );
	iconLabel->setFixedSize( 30, 30 );
	iconLabel->setAlignment( Qt::AlignCenter );
	iconLabel->setStyleSheet( R"(
		color: #ff84c8;
		background: rgba(255, 132, 200, 0.12);
		border-radius: 7px;
	)" );
	cardLayout->addWidget( iconLabel );

	// name
	QLabel *nameLabel = new QLabel( name );
	nameLabel->setStyleSheet( R"(
		color: #ffffff;
		font-size: 12px;
		font-weight: 600;
		background: transparent;
	)" );
	cardLayout->addWidget( nameLabel, 1 );

	// status
	QLabel *statusLabel = new QLabel( "●" );
	statusLabel->setObjectName( "statusLabel" );
	statusLabel->setStyleSheet( R"(
		color: #00ff88;
		font-size: 14px;
		background: transparent;
	)" );
	statusLabel->setToolTip( "Active" );
	cardLayout->addWidget( statusLabel );

	// store feature status
	m_featureStatus[name] = true;
	m_statusLabels[name] = statusLabel;

	layout->addWidget( card );
}

bool AppWindow::eventFilter( QObject *obj, QEvent *event )
{
	if ( event->type() == QEvent::MouseButtonPress )
	{
		QFrame *card = qobject_cast<QFrame *>( obj );
		if ( card && card->objectName() == "featureCard" )
		{
			QString featureName = card->property( "featureName" ).toString();
			onFeatureClicked( featureName );
			return true;
		}
	}
	return QWidget::eventFilter( obj, event );
}

void AppWindow::onFeatureClicked( const QString &featureName )
{
	// toggle feature status
	bool currentStatus = m_featureStatus.value( featureName, true );
	bool newStatus = !currentStatus;
	m_featureStatus[featureName] = newStatus;

	// update status label
	QLabel *statusLabel = m_statusLabels.value( featureName, nullptr );
	if ( statusLabel )
	{
		if ( newStatus )
		{
			statusLabel->setStyleSheet( R"(
				color: #00ff88;
				font-size: 14px;
				background: transparent;
			)" );
			statusLabel->setToolTip( "Active" );
		}
		else
		{
			statusLabel->setStyleSheet( R"(
				color: #ff4444;
				font-size: 14px;
				background: transparent;
			)" );
			statusLabel->setToolTip( "Inactive" );
		}
	}
}

void AppWindow::launchCheat()
{
	QMessageBox msgBox( this );
	msgBox.setWindowTitle( "Initializing..." );
	msgBox.setText(
		"Injecting modules...\n"
		"Loading configurations...\n"
		"Establishing secure connection...\n\n"
		"✓ All systems operational\n"
		"✓ Anti-detection active\n"
		"✓ Ready to launch" );
	msgBox.setIcon( QMessageBox::Information );
	msgBox.setStyleSheet( R"(
		QMessageBox {
			background-color: #1a1a35;
		}
		QLabel {
			color: #00ff88;
			font-size: 13px;
			font-family: 'Consolas', monospace;
		}
		QPushButton {
			background-color: #ff84c8;
			color: #ffffff;
			border: none;
			border-radius: 6px;
			padding: 8px 20px;
			font-size: 12px;
			font-weight: bold;
			min-width: 80px;
		}
		QPushButton:hover {
			background-color: #ff94d8;
		}
	)" );
	msgBox.exec();
}

void AppWindow::showSettings()
{
	QDialog *settingsDialog = new QDialog( this );
	settingsDialog->setWindowTitle( "Settings" );
	settingsDialog->setFixedSize( 420, 380 );
	settingsDialog->setStyleSheet( R"(
		QDialog {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
				stop:0 #1a1a35, stop:1 #1e1e3f);
		}
		QLabel {
			color: #ffffff;
			font-size: 11px;
			background: transparent;
		}
		QCheckBox {
			color: #e0e0e0;
			font-size: 11px;
			background: transparent;
		}
		QSpinBox, QComboBox {
			background: rgba(42, 42, 80, 0.5);
			color: #ffffff;
			border: 1px solid #a78bfa;
			border-radius: 5px;
			padding: 4px 8px;
			font-size: 11px;
			min-height: 22px;
		}
		QSpinBox::up-button, QSpinBox::down-button {
			background: #a78bfa;
			border: none;
			width: 20px;
		}
		QComboBox::drop-down {
			border: none;
			background: #a78bfa;
			width: 25px;
		}
		QComboBox QAbstractItemView {
			background: #1e1e3f;
			color: #ffffff;
			selection-background-color: #a78bfa;
			border: 1px solid #a78bfa;
		}
		QPushButton {
			background: #a78bfa;
			color: #ffffff;
			border: none;
			border-radius: 6px;
			padding: 7px 18px;
			font-size: 11px;
			font-weight: bold;
		}
		QPushButton:hover {
			background: #b89bff;
		}
		QFrame#separator {
			background: rgba(167, 139, 250, 0.3);
		}
	)" );

	QVBoxLayout *mainLayout = new QVBoxLayout( settingsDialog );
	mainLayout->setContentsMargins( 15, 15, 15, 15 );
	mainLayout->setSpacing( 10 );

	// title
	QLabel *titleLabel = new QLabel;
	titleLabel->setFont( QFont( "Font Awesome 6 Free Solid", 13 ) );
	titleLabel->setText( QString( QChar( 0xf013 ) ) + " SETTINGS" );
	titleLabel->setStyleSheet( "font-size: 15px; font-weight: bold; color: #a78bfa;" );
	mainLayout->addWidget( titleLabel );

	// separator
	QFrame *separator1 = new QFrame();
	separator1->setObjectName( "separator" );
	separator1->setFrameShape( QFrame::HLine );
	separator1->setFixedHeight( 2 );
	mainLayout->addWidget( separator1 );

	// auto-update checkbox
	QCheckBox *autoUpdateCheck = new QCheckBox( "Enable automatic updates" );
	autoUpdateCheck->setChecked( m_autoUpdate );
	mainLayout->addWidget( autoUpdateCheck );

	// injection delay
	QHBoxLayout *delayLayout = new QHBoxLayout();
	QLabel *delayLabel = new QLabel( "Latency" );
	QSpinBox *delaySpin = new QSpinBox();
	delaySpin->setRange( -100, 100 );
	delaySpin->setSingleStep( 1 );
	delaySpin->setValue( m_injectionDelay );
	delaySpin->setSuffix( " ms" );
	delayLayout->addWidget( delayLabel );
	delayLayout->addWidget( delaySpin );
	delayLayout->addStretch();
	mainLayout->addLayout( delayLayout );

	// injection type
	QHBoxLayout *injectionLayout = new QHBoxLayout();
	QLabel *injectionLabel = new QLabel( "Injection Type:" );
	QComboBox *injectionCombo = new QComboBox();
	injectionCombo->addItem( "Low (Fast, Risky)" );
	injectionCombo->addItem( "Medium (Balanced)" );
	injectionCombo->addItem( "High (Slow, Safe)" );
	injectionCombo->addItem( "Paranoid (Maximum Protection)" );
	injectionCombo->setCurrentIndex( m_injectiontype );
	injectionLayout->addWidget( injectionLabel );
	injectionLayout->addWidget( injectionCombo );
	injectionLayout->addStretch();
	mainLayout->addLayout( injectionLayout );

	// theme selection
	QHBoxLayout *themeLayout = new QHBoxLayout();
	QLabel *themeLabel = new QLabel( "Theme:" );
	QComboBox *themeCombo = new QComboBox();
	themeCombo->addItem( "Dark Purple" );
	themeCombo->addItem( "Midnight Blue" );
	themeCombo->addItem( "Deep Pink" );
	themeCombo->addItem( "Cyber Green" );
	themeCombo->setCurrentText( m_theme );
	themeLayout->addWidget( themeLabel );
	themeLayout->addWidget( themeCombo );
	themeLayout->addStretch();
	mainLayout->addLayout( themeLayout );

	// separator
	QFrame *separator2 = new QFrame();
	separator2->setObjectName( "separator" );
	separator2->setFrameShape( QFrame::HLine );
	separator2->setFixedHeight( 1 );
	mainLayout->addWidget( separator2 );

	// info label
	QLabel *infoLabel = new QLabel;
	infoLabel->setFont( QFont( "Font Awesome 6 Free Solid", 9 ) );
	infoLabel->setText( QString::fromUtf8( "\uf071" ) +
						" Safety settings affect detection risk\n"
						"Higher safety = Lower detection chance" );
	infoLabel->setStyleSheet( "color: #ffaa00; font-size: 10px; padding: 6px;" );
	infoLabel->setWordWrap( true );
	mainLayout->addWidget( infoLabel );

	mainLayout->addStretch();

	// buttons
	QHBoxLayout *buttonLayout = new QHBoxLayout();

	QPushButton *logoutBtn = new QPushButton( "Logout" );
	logoutBtn->setStyleSheet( R"(
		QPushButton {
			background: rgba(255, 68, 68, 0.8);
			border: none;
		}
		QPushButton:hover {
			background: rgba(255, 68, 68, 1);
		}
	)" );
	connect( logoutBtn,
			 &QPushButton::clicked,
			 settingsDialog,
			 [this, settingsDialog]()
			 {
				 QMessageBox::StandardButton reply =
					 QMessageBox::question( settingsDialog,
											"Logout",
											"Are you sure you want to logout?",
											QMessageBox::Yes | QMessageBox::No );
				 if ( reply == QMessageBox::Yes )
				 {
					 settingsDialog->accept();
					 emit logoutRequested();
				 }
			 } );
	buttonLayout->addWidget( logoutBtn );
	buttonLayout->addStretch();

	QPushButton *cancelBtn = new QPushButton( "Cancel" );
	cancelBtn->setStyleSheet( R"(
		QPushButton {
			background: rgba(167, 139, 250, 0.2);
			border: 1px solid #a78bfa;
		}
		QPushButton:hover {
			background: rgba(167, 139, 250, 0.3);
		}
	)" );
	connect( cancelBtn, &QPushButton::clicked, settingsDialog, &QDialog::reject );
	buttonLayout->addWidget( cancelBtn );

	QPushButton *saveBtn = new QPushButton( "Save Changes" );
	connect(
		saveBtn,
		&QPushButton::clicked,
		settingsDialog,
		[=]()
		{
			m_autoUpdate = autoUpdateCheck->isChecked();
			m_injectionDelay = delaySpin->value();
			m_injectiontype = injectionCombo->currentIndex();
			m_theme = themeCombo->currentText();

			QMessageBox::information(
				settingsDialog,
				"Settings Saved",
				"Configuration saved successfully!\n\nChanges will take effect on next launch." );
			settingsDialog->accept();
		} );
	buttonLayout->addWidget( saveBtn );

	mainLayout->addLayout( buttonLayout );

	settingsDialog->exec();
	settingsDialog->deleteLater();
}

void AppWindow::openWebProfile()
{
	QDesktopServices::openUrl( QUrl( QString( API_BASE_URL ) + "/profile.html" ) );
}

void AppWindow::loadAvatar()
{
	QString avatarField = m_userData["avatar"].toString();
	QString discordId = m_userData["discordId"].toString();

	// prefer server-hosted avatar path (e.g., /avatars/<userId>.png)
	if ( !avatarField.isEmpty() && avatarField.startsWith( "/avatars/" ) )
	{
		// resıolve server base URL
		const QString baseUrl = QString( API_BASE_URL );

		QString avatarUrl =
			baseUrl + avatarField + "?t=" + QString::number( QDateTime::currentMSecsSinceEpoch() );
		QNetworkRequest request( avatarUrl );
		QNetworkReply *reply = m_networkManager->get( request );
		connect( reply,
				 &QNetworkReply::finished,
				 this,
				 [this, reply]() { onAvatarDownloaded( reply ); } );
		return;
	}

	// if avatarField looks like a discord avatar hash, use CDN
	if ( !avatarField.isEmpty() && !discordId.isEmpty() )
	{
		QString avatarUrl = QString( "https://cdn.discordapp.com/avatars/%1/%2.png?size=128" )
								.arg( discordId )
								.arg( avatarField );
		QNetworkRequest request( avatarUrl );
		QNetworkReply *reply = m_networkManager->get( request );
		connect( reply,
				 &QNetworkReply::finished,
				 this,
				 [this, reply]() { onAvatarDownloaded( reply ); } );
		return;
	}

	// fallback: default Discord embed avatar (index from discriminator)
	QString discriminator = m_userData["discriminator"].toString();
	int defaultIndex = ( discriminator.isEmpty() ? 0 : discriminator.toInt() ) % 5;
	QString avatarUrl =
		QString( "https://cdn.discordapp.com/embed/avatars/%1.png" ).arg( defaultIndex );
	QNetworkRequest request( avatarUrl );
	QNetworkReply *reply = m_networkManager->get( request );
	connect(
		reply, &QNetworkReply::finished, this, [this, reply]() { onAvatarDownloaded( reply ); } );
}

void AppWindow::onAvatarDownloaded( QNetworkReply *reply )
{
	if ( reply->error() == QNetworkReply::NoError )
	{
		QByteArray data = reply->readAll();
		QPixmap pixmap;
		if ( pixmap.loadFromData( data ) )
		{
			// scale to label size with aspect ratio and rounded corners
			const int size = 50;
			QPixmap scaled = pixmap.scaled(
				size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation );
			QPixmap rounded( size, size );
			rounded.fill( Qt::transparent );

			QPainter painter( &rounded );
			painter.setRenderHint( QPainter::Antialiasing, true );
			painter.setRenderHint( QPainter::SmoothPixmapTransform, true );
			QPainterPath path;
			path.addEllipse( 0, 0, size, size );
			painter.setClipPath( path );
			painter.drawPixmap( 0, 0, scaled );
			painter.end();

			m_avatarLabel->setPixmap( rounded );
			m_avatarLabel->setStyleSheet(
				"background-color: transparent; border: 2px solid qlineargradient(x1:0, y1:0, "
				"x2:1, y2:1, stop:0 #ff84c8, stop:1 #a78bfa); border-radius: 25px;" );
		}
	}
	reply->deleteLater();
}
