--- sbc_encode.c.orig
+++ sbc_encode.c
@@ -400,7 +400,7 @@
 				    (delta[chan][sb] + sbc->samples[block][chan][sb]));
 				audioout /= (1LL << 32);
 
-				audioout = roundf(audioout);
+				audioout = floorf(audioout);
 
 				/* range check */
 				if (audioout > mask[chan][sb])
