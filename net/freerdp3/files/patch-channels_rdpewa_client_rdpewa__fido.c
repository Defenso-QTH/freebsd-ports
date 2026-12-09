--- channels/rdpewa/client/rdpewa_fido.c.orig
+++ channels/rdpewa/client/rdpewa_fido.c
@@ -85,6 +85,14 @@
 	return (result == FIDO_ERR_UV_BLOCKED) || (result == FIDO_ERR_UV_INVALID);
 }
 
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
@@ -648,7 +656,7 @@
 	if (r != FIDO_OK)
 	{
 		WLog_ERR(TAG, "fido_dev_make_cred failed: %s", fido_strerr(r));
-		ret = rdpewa_cbor_encode_webauthn_response(E_FAIL, 0x01, nullptr, 0, &devInfo);
+		ret = rdpewa_fido_error_response(r, &devInfo);
 		goto out;
 	}
 
@@ -770,6 +778,7 @@
 	fido_assert_t* assert = nullptr;
 	wStream* ret = nullptr;
 	bool uv = false;
+	bool up = true;
 
 	WINPR_ASSERT(ctapData);
 
@@ -867,9 +876,10 @@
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
@@ -944,7 +954,9 @@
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
@@ -986,7 +998,7 @@
 	if (r != FIDO_OK)
 	{
 		WLog_ERR(TAG, "fido_dev_get_assert failed: %s", fido_strerr(r));
-		ret = rdpewa_cbor_encode_webauthn_response(E_FAIL, 0x01, nullptr, 0, &devInfo);
+		ret = rdpewa_fido_error_response(r, &devInfo);
 		goto out;
 	}
 
