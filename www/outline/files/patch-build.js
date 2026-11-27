--- build.js.orig
+++ build.js
@@ -52,9 +52,7 @@
   // Compile server, shared and plugins in a single SWC process, as process
   // startup costs far more than the compilation itself.
   console.log("Compiling…");
-  await execAsync(
-    `node_modules/.bin/swc ./server ./shared ./plugins -d ./build --extensions .ts,.tsx --ignore "**/*.test.ts,**/*.test.tsx,**/__mocks__/**,plugins/*/client/**" --quiet`
-  );
+  await execAsync("node ./swc-wasm-build.js");
 
   // Copy static files
   console.log("Copying static files…");
