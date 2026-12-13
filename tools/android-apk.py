"""Build a NativeActivity APK with engine shaders and project assets."""
import json
import os
import re
import subprocess
import sys
import zipfile
from pathlib import Path
from xml.sax.saxutils import escape


def run(*args):
    subprocess.run(list(map(str, args)), check=True)


def version(path):
    return tuple(map(int, re.findall(r"\d+", path.name)))


sdk, project, build = map(Path, sys.argv[1:4])
name = sys.argv[4]
tools = max((p for p in (sdk / "build-tools").iterdir()
             if re.fullmatch(r"[\d.]+", p.name)), key=version)
platform = max((p for p in (sdk / "platforms").glob("android-*")
                if re.fullmatch(r"android-\d+", p.name)), key=version)
package = os.environ.get("AZORA_ANDROID_PACKAGE", "org.azora.game_" + name.lower().replace("-", "_"))
if not re.fullmatch(r"[a-zA-Z]\w*(\.[a-zA-Z]\w*)+", package):
    sys.exit(f"Invalid Android application id {package}")
settings = project / "azora.azon"
orientation = "unspecified"
if settings.exists():
    try:
        config = json.loads(settings.read_text(encoding="utf-8"))
    except json.JSONDecodeError:
        import azon
        config = azon.load(settings)
    orientation = config.get("project", {}).get("androidOrientation", orientation)
    if orientation not in ("landscape", "sensorLandscape", "sensorPortrait", "portrait", "unspecified"):
        sys.exit(f"Invalid androidOrientation: {orientation}")
manifest = build / "AndroidManifest.xml"
manifest.write_text(f"""<manifest xmlns:android="http://schemas.android.com/apk/res/android"
    package="{package}" android:versionCode="1" android:versionName="1.0">
    <uses-sdk android:minSdkVersion="29" android:targetSdkVersion="{version(platform)[0]}"/>
    <uses-feature android:name="android.hardware.vulkan.version" android:version="0x00400000" android:required="true"/>
    <application android:hasCode="false" android:extractNativeLibs="true" android:label="{escape(name)}"
        android:theme="@android:style/Theme.Material.NoActionBar.Fullscreen">
        <activity android:name="android.app.NativeActivity" android:exported="true" android:screenOrientation="{orientation}"
            android:configChanges="orientation|screenSize|keyboardHidden|density|uiMode">
            <meta-data android:name="android.app.lib_name" android:value="azora"/>
            <intent-filter>
                <action android:name="android.intent.action.MAIN"/>
                <category android:name="android.intent.category.LAUNCHER"/>
            </intent-filter>
        </activity>
    </application>
</manifest>""", encoding="utf-8")
unsigned = build / "unsigned.apk"
aligned = build / "aligned.apk"
run(tools / "aapt", "package", "-f", "-M", manifest, "-I", platform / "android.jar", "-F", unsigned)

assets = {}
for path in sorted((build / "shaders/spirv").rglob("*")):
    if path.name.endswith((".vk", ".spv.stamp", ".spv.stamp.bindings")):
        assets[path.relative_to(build).as_posix()] = path

# Only bundle known game data. Exclude source trees, build caches and signing keys.
extensions = set(".azscene .azcol .azmesh .azskin .azanim .azmodel .aztexture .aztex .azmat .azn .azterrain .azheight .azsprite .azmap .azfont .azasset .pgm .png .jpg .jpeg .wav .ogg .mp3 .mod .gltf .glb .obj .ttf .otf".split())
for root, folders, files in os.walk(project):
    folders[:] = sorted(f for f in folders if not f.startswith(".") and f not in ("src", "build", "shaders"))
    for file in sorted(files):
        path = Path(root, file)
        if file.startswith(".") or path.is_symlink() or "\n" in file:
            continue
        if path.suffix.lower() in extensions or file == "azora.azon":
            assets[path.relative_to(project).as_posix()] = path
with zipfile.ZipFile(unsigned, "a", compression=zipfile.ZIP_DEFLATED) as apk:
    apk.write(build / "libazora.so", "lib/arm64-v8a/libazora.so")
    for relative, path in assets.items():
        apk.write(path, "assets/" + relative)
    apk.writestr("assets/azora-files", "\n".join(assets))
run(tools / "zipalign", "-f", "4", unsigned, aligned)
if os.environ["ACTION"] == "release":
    print(f"Unsigned release APK for signing with your own key: {aligned}")
else:
    key = build / "debug.keystore"
    if not key.exists():
        run("keytool", "-genkeypair", "-keystore", key, "-storepass", "android", "-keypass", "android",
            "-alias", "androiddebugkey", "-dname", "CN=Android Debug", "-keyalg", "RSA", "-validity", "10000")
    output = build / (name + ".apk")
    run(tools / "apksigner", "sign", "--ks", key, "--ks-pass", "pass:android", "--out", output, aligned)
    run(tools / "apksigner", "verify", output)
    print(f"Debug APK: {output}")
    if os.environ["ACTION"] == "run":
        adb = sdk / "platform-tools/adb"
        serial = os.environ.get("ANDROID_SERIAL")
        target = [adb, "-s", serial] if serial else [adb]
        run(*target, "install", "-r", output)
        run(*target, "shell", "am", "start", "-W", "-S", "-n", package + "/android.app.NativeActivity")
        # A successful Activity start alone does not mean the native renderer started.
        import time
        for _ in range(45):
            pid = subprocess.run([*target, "shell", "pidof", package], capture_output=True, text=True).stdout.strip()
            if pid.isdigit():
                logs = subprocess.run([*target, "logcat", "-d", "--pid=" + pid, "-s", "AzoraVulkan:I", "-v", "raw"],
                                      capture_output=True, text=True).stdout
                if "First frame presented" in logs:
                    print(logs.strip())
                    break
            time.sleep(1)
        else:
            sys.exit("Android did not confirm presentation of the first Vulkan frame. Check the device and logcat.")
