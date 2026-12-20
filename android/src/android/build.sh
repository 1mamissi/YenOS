#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
sh src/android/native.sh
mkdir -p build/classes build/dex build/app/assets
cp src/bridge/home.html build/app/assets/demo.html
cp -r src/android/res src/android/AndroidManifest.xml src/android/apktool.yml build/app/
java -m jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -classpath "$ANDROID" -d build/classes src/android/*.java
java -cp "$R8" com.android.tools.r8.D8 --lib "$ANDROID" --min-api 29 --output build/dex build/classes/studio/sid/yen/*.class
java -jar "$APKTOOL" b -f build/app -o build/unsigned.apk
python3 src/android/align.py
java -jar "$SIGNER" sign --v2-signing-enabled true --v3-signing-enabled true --v4-signing-enabled false --ks "$KEY" --ks-pass "file:$PASSFILE" --out YenOS-Lab-0.5.apk build/aligned.apk
java -jar "$SIGNER" verify --verbose YenOS-Lab-0.5.apk
