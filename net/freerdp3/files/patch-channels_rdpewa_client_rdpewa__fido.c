--- channels/rdpewa/client/rdpewa_fido.c.orig
+++ channels/rdpewa/client/rdpewa_fido.c
@@ -63,21 +63,38 @@ static bool rdpewa_fido_get_pin(rdpContext* context, char** pin)
 	*pin = nullptr;
 
 	freerdp* instance = context->instance;
-	char* u = nullptr;
-	char* p = nullptr;
-	char* d = nullptr;
-	const bool rc = instance && instance->AuthenticateEx &&
-	                instance->AuthenticateEx(instance, &u, &p, &d, AUTH_FIDO_PIN) && p;
-	free(u);
-	free(d);
-	if (!rc)
+	if (!instance || !instance->AuthenticateEx)
+		return false;
+
+	/* An empty PIN is not a valid PIN, libfido2 rejects it with FIDO_ERR_INVALID_ARGUMENT.
+	 * The prompt can be accepted empty by mistake, or by the release of a key that was
+	 * pressed before it opened, so ask again. */
+	for (size_t attempt = 0; attempt < 3; attempt++)
 	{
+		char* u = nullptr;
+		char* p = nullptr;
+		char* d = nullptr;
+		const bool rc = instance->AuthenticateEx(instance, &u, &p, &d, AUTH_FIDO_PIN) && p;
+		free(u);
+		free(d);
+		if (!rc)
+		{
+			winpr_zfree(p);
+			return false;
+		}
+
+		if (p[0] != '\0')
+		{
+			*pin = p;
+			return true;
+		}
+
 		winpr_zfree(p);
-		return false;
+		WLog_WARN(TAG, "Empty FIDO2 PIN entered, asking again");
 	}
 
-	*pin = p;
-	return true;
+	WLog_ERR(TAG, "No FIDO2 PIN entered, cancelling the request");
+	return false;
 }
 
 static bool rdpewa_fido_uv_failed(int result)
@@ -85,6 +102,18 @@ static bool rdpewa_fido_uv_failed(int result)
 	return (result == FIDO_ERR_UV_BLOCKED) || (result == FIDO_ERR_UV_INVALID);
 }
 
+/* libfido2 reports a CTAP status returned by the authenticator as a positive error code, its
+ * own errors are negative. [MS-RDPEWA] 2.2.2: the HRESULT is the result of the RPC command,
+ * the authenticator status goes in the first byte of the response, so that the server learns
+ * why the authenticator refused, for example CTAP2_ERR_CREDENTIAL_EXCLUDED. */
+WINPR_ATTR_MALLOC(Stream_Free, 1)
+static wStream* rdpewa_fido_error_response(int r, const RDPEWA_DEVICE_INFO* devInfo)
+{
+	if ((r > 0) && (r <= UINT8_MAX))
+		return rdpewa_cbor_encode_webauthn_response(S_OK, (BYTE)r, nullptr, 0, devInfo);
+	return rdpewa_cbor_encode_webauthn_response(E_FAIL, 0x01, nullptr, 0, devInfo);
+}
+
 static DWORD WINAPI rdpewa_fido_makecred_thread(LPVOID arg)
 {
 	RDPEWA_FIDO_ASYNC* a = (RDPEWA_FIDO_ASYNC*)arg;
@@ -648,7 +677,7 @@ static wStream* rdpewa_fido_make_credential(rdpContext* context, const BYTE* cta
 	if (r != FIDO_OK)
 	{
 		WLog_ERR(TAG, "fido_dev_make_cred failed: %s", fido_strerr(r));
-		ret = rdpewa_cbor_encode_webauthn_response(E_FAIL, 0x01, nullptr, 0, &devInfo);
+		ret = rdpewa_fido_error_response(r, &devInfo);
 		goto out;
 	}
 
@@ -770,6 +799,7 @@ static wStream* rdpewa_fido_get_assertion(rdpContext* context, const BYTE* ctapD
 	fido_assert_t* assert = nullptr;
 	wStream* ret = nullptr;
 	bool uv = false;
+	bool up = true;
 
 	WINPR_ASSERT(ctapData);
 
@@ -867,9 +897,10 @@ static wStream* rdpewa_fido_get_assertion(rdpContext* context, const BYTE* ctapD
 							continue;
 
 						if (okl == 2 && memcmp(ok, "up", 2) == 0)
-							fido_assert_set_up(assert, cbor_get_bool(oPairs[j].value)
-							                               ? FIDO_OPT_TRUE
-							                               : FIDO_OPT_FALSE);
+						{
+							up = cbor_get_bool(oPairs[j].value);
+							fido_assert_set_up(assert, up ? FIDO_OPT_TRUE : FIDO_OPT_FALSE);
+						}
 						else if (okl == 2 && memcmp(ok, "uv", 2) == 0)
 						{
 							uv = cbor_get_bool(oPairs[j].value);
@@ -944,7 +975,9 @@ static wStream* rdpewa_fido_get_assertion(rdpContext* context, const BYTE* ctapD
 	{
 		char* pin = nullptr;
 		const bool useUv = uv && fido_dev_has_uv(dev);
-		if (fido_dev_has_pin(dev) && !useUv && !rdpewa_fido_get_pin(context, &pin))
+		/* A request without user presence is a silent probe, such as the browser checking the
+		 * exclude list before a registration: the key answers it without a PIN. */
+		if (up && fido_dev_has_pin(dev) && !useUv && !rdpewa_fido_get_pin(context, &pin))
 		{
 			ret = rdpewa_cbor_encode_webauthn_response(E_FAIL, 0x01, nullptr, 0, &devInfo);
 			goto out;
@@ -986,7 +1019,7 @@ static wStream* rdpewa_fido_get_assertion(rdpContext* context, const BYTE* ctapD
 	if (r != FIDO_OK)
 	{
 		WLog_ERR(TAG, "fido_dev_get_assert failed: %s", fido_strerr(r));
-		ret = rdpewa_cbor_encode_webauthn_response(E_FAIL, 0x01, nullptr, 0, &devInfo);
+		ret = rdpewa_fido_error_response(r, &devInfo);
 		goto out;
 	}
 
