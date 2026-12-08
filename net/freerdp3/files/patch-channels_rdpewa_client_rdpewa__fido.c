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
