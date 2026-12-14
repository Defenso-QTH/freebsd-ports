PORTNAME=	bhyve-nested-debug
DISTVERSION=	0.20261214
CATEGORIES=	sysutils

MAINTAINER=	quentin.thebault@defenso.fr
COMMENT=	Collect nested SVM diagnostics from a running bhyve virtual machine
WWW=		https://github.com/Defenso-QTH/freebsd-ports

LICENSE=	BSD2CLAUSE

# A diagnostic script for the nested SVM work on 15.1-build, packaged so it
# can be installed with pkg on the test host instead of typed in by hand.

# No distfile: the script is carried in files/.
DISTFILES=	# empty
EXTRACT_ONLY=	# empty

NO_ARCH=	yes
NO_BUILD=	yes

PLIST_FILES=	bin/bhyve-nested-debug

do-install:
	${INSTALL_SCRIPT} ${FILESDIR}/bhyve-nested-debug.sh \
		${STAGEDIR}${PREFIX}/bin/bhyve-nested-debug

.include <bsd.port.mk>
