PORTNAME=	outline
DISTVERSIONPREFIX=	v
DISTVERSION=	1.13.0
CATEGORIES=	www

MAINTAINER=	quentin.thebault@defenso.fr
COMMENT=	Knowledge base and wiki for teams
WWW=		https://www.getoutline.com/ \
		https://github.com/outline/outline

LICENSE=	BUSL11
LICENSE_NAME=	Business Source License 1.1
LICENSE_FILE=	${WRKSRC}/LICENSE
LICENSE_PERMS=	dist-mirror pkg-mirror pkg-sell auto-accept

ONLY_FOR_ARCHS=	amd64
ONLY_FOR_ARCHS_REASON=	the build tools rolldown and lightningcss only publish \
			native bindings for FreeBSD amd64

USES=		nodejs:22,build,run npm:yarn4
USE_GITHUB=	yes

USE_RC_SUBR=	outline

NPM_PREFETCH_ARCHS=	amd64

# @swc/core publishes no native binding for FreeBSD: files/packagejsons adds
# @swc/wasm, the same compiler built for WebAssembly, and build.js runs
# files/swc-wasm-build.js in place of the swc command line.
MAKE_ENV=	CI=1 \
		NODE_OPTIONS=--max-old-space-size=4096

SUB_FILES=	pkg-message
SUB_LIST=	OUTLINE_DATADIR=/var/db/${PORTNAME}

USERS=		${PORTNAME}
GROUPS=		${PORTNAME}

post-patch:
	${CP} ${FILESDIR}/swc-wasm-build.js ${WRKSRC}/

# The steps of "yarn build" after "yarn clean".  The offline install has
# already run the postinstall script, which applies patches/.
do-build:
	cd ${WRKSRC} && ${SETENV} ${MAKE_ENV} ${NPM_CMDNAME} vite:build
	cd ${WRKSRC} && ${SETENV} ${MAKE_ENV} ${NPM_CMDNAME} build:i18n
	cd ${WRKSRC} && ${SETENV} ${MAKE_ENV} ${NPM_CMDNAME} build:server
	cd ${WRKSRC} && ${SETENV} ${MAKE_ENV} \
		${NPM_CMDNAME} workspaces focus --production

# What the upstream Docker image ships.  Outline reads .env from its working
# directory and loads the database migrations from server/migrations.
do-install:
	${MKDIR} ${STAGEDIR}${WWWDIR} ${STAGEDIR}${ETCDIR} \
		${STAGEDIR}/var/db/${PORTNAME}/data
	cd ${WRKSRC} && ${PAX} -rw .sequelizerc build node_modules package.json \
		public server ${STAGEDIR}${WWWDIR}
	${SED} -e 's|^DATABASE_URL=.*|DATABASE_URL=postgres://outline@localhost:5432/outline|' \
		-e 's|^REDIS_URL=.*|REDIS_URL=redis://localhost:6379|' \
		-e 's|^FILE_STORAGE_LOCAL_ROOT_DIR=.*|FILE_STORAGE_LOCAL_ROOT_DIR=/var/db/${PORTNAME}/data|' \
		${WRKSRC}/.env.sample > ${STAGEDIR}${ETCDIR}/outline.env.sample
# outline.env only exists once installed from the sample, so the link
# cannot be made relative against the stage directory.
	${LN} -s ${ETCDIR}/outline.env ${STAGEDIR}${WWWDIR}/.env

post-install:
# The .bin wrappers only serve the command line, node-gyp is a build tool,
# and the yarn state records the build directory.
	@${FIND} ${STAGEDIR}${WWWDIR}/node_modules -type d -name .bin -prune \
		-exec ${RM} -r {} +
	@${RM} -r ${STAGEDIR}${WWWDIR}/node_modules/node-gyp \
		${STAGEDIR}${WWWDIR}/node_modules/.yarn-state.yml
	@${FIND} ${STAGEDIR}${WWWDIR}/node_modules -type l \
		! -exec ${TEST} -e {} \; -delete
	@${FIND} ${STAGEDIR}${WWWDIR} -type d -empty -delete
	@cd ${STAGEDIR}${PREFIX} && ${FIND} ${WWWDIR_REL} \
		\( -type f -o -type l \) | ${SORT} >> ${TMPPLIST}
	@${ECHO_CMD} "@sample(root,${GROUPS},640) ${ETCDIR_REL}/outline.env.sample" >> ${TMPPLIST}
	@${ECHO_CMD} "@dir(${USERS},${GROUPS},750) /var/db/${PORTNAME}" >> ${TMPPLIST}
	@${ECHO_CMD} "@dir(${USERS},${GROUPS},750) /var/db/${PORTNAME}/data" >> ${TMPPLIST}

.include <bsd.port.mk>
