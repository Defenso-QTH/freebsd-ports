PORTNAME=	earphones-switch
DISTVERSION=	1.0
CATEGORIES=	audio
DISTFILES=
EXTRACT_ONLY=

MAINTAINER=	quentin.thebault@defenso.fr
COMMENT=	Move the sound to Bluetooth earphones when they are on

LICENSE=	BSD2CLAUSE

RUN_DEPENDS=	virtual_oss_bluetooth>0:audio/virtual_oss_bluetooth

USE_RC_SUBR=	earphones

NO_ARCH=	yes
NO_BUILD=	yes

PLIST_FILES=	sbin/earphones-switch

do-install:
	${INSTALL_SCRIPT} ${FILESDIR}/earphones-switch.sh \
		${STAGEDIR}${PREFIX}/sbin/earphones-switch

.include <bsd.port.mk>
