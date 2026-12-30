PORTNAME=	qcabt-firmware
DISTVERSION=	20261224
CATEGORIES=	comms
MASTER_SITES=	https://gitlab.com/kernel-firmware/linux-firmware/-/raw/${DISTVERSION}/qca/:fw \
		https://gitlab.com/kernel-firmware/linux-firmware/-/raw/${DISTVERSION}/LICENSES/:lic
DISTFILES=	${FW_FILES:=:fw} \
		LICENSE.QualcommAtheros-ath10k:lic
DIST_SUBDIR=	${PORTNAME}-${DISTVERSION}
EXTRACT_ONLY=	# empty

MAINTAINER=	quentin.thebault@defenso.fr
COMMENT=	Qualcomm USB bluetooth adaptor firmwares used by ath3kfw(8)
WWW=		https://gitlab.com/kernel-firmware/linux-firmware

LICENSE=	QCA
LICENSE_NAME=	Qualcomm Atheros firmware license
LICENSE_FILE=	${_DISTDIR}/LICENSE.QualcommAtheros-ath10k
LICENSE_PERMS=	dist-mirror pkg-mirror auto-accept

NO_ARCH=	yes
NO_BUILD=	yes
NO_WRKSUBDIR=	yes

FW_FILES=	nvm_usb_00130201.bin \
		nvm_usb_00130201_gf.bin \
		rampatch_usb_00130201.bin
PLIST_FILES=	${FW_FILES:S|^|${DATADIR}/|}

do-install:
	@${MKDIR} ${STAGEDIR}${DATADIR}
	${INSTALL_DATA} ${FW_FILES:S|^|${_DISTDIR}/|} ${STAGEDIR}${DATADIR}

.include <bsd.port.mk>
