PORTNAME=	defenso-splash
DISTVERSION=	1.0
CATEGORIES=	sysutils
DISTFILES=
EXTRACT_ONLY=

MAINTAINER=	quentin.thebault@defenso.fr
COMMENT=	Animated boot splash screens with the Defenso logo
WWW=		https://defenso.fr/

NO_ARCH=	yes
NO_BUILD=	yes

PLIST_FILES=	sbin/defenso-splash \
		/boot/images/defenso-gear.png \
		/boot/images/defenso-reveal.png

do-install:
	${INSTALL_SCRIPT} ${FILESDIR}/defenso-splash.sh \
		${STAGEDIR}${PREFIX}/sbin/defenso-splash
	@${MKDIR} ${STAGEDIR}/boot/images
	${INSTALL_DATA} ${FILESDIR}/defenso-gear.png \
		${FILESDIR}/defenso-reveal.png ${STAGEDIR}/boot/images

.include <bsd.port.mk>
