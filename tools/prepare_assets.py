"""Orijinal oyun zip'ini indirir ve yeni motorun kullandığı biçime çevirir.
Gerekenler: Python 3.9+, ffmpeg, Pillow, fonttools.
kullanım: python tools/prepare_assets.py --out dist/game [--zip yerel.zip]
"""
import argparse, os, shutil, subprocess, sys, tempfile, unicodedata, urllib.request, zipfile
from pathlib import Path
from PIL import Image

ZIP_URL = "https://github.com/DestroyHolding/-/releases/download/%C3%9C%C5%9F/GULYABANI.Copy.zip"
FONT_JA = "https://raw.githubusercontent.com/google/fonts/main/ofl/notosansjp/NotoSansJP%5Bwght%5D.ttf"
ROOT = Path(__file__).resolve().parent.parent

def norm(s):
    return unicodedata.normalize("NFC", s.replace("\\", "/")).casefold()

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="dist/game")
    ap.add_argument("--zip")
    a = ap.parse_args()
    out = Path(a.out)
    tmp = Path(tempfile.mkdtemp())
    zpath = a.zip
    if not zpath:
        zpath = tmp / "orig.zip"
        print("indiriliyor:", ZIP_URL)
        urllib.request.urlretrieve(ZIP_URL, zpath)
    src = tmp / "src"
    with zipfile.ZipFile(zpath) as z:
        z.extractall(src)
    files = {norm(str(p.relative_to(src))): p for p in src.rglob("*") if p.is_file()}
    missing = []

    def find(rel):
        p = files.get(norm(rel))
        if not p:
            missing.append(rel)
        return p

    for d in ("img/hand", "img/reload", "audio", "video"):
        (out / d).mkdir(parents=True, exist_ok=True)

    def image(rel, name):
        p = find(rel)
        if p:
            Image.open(p).convert("RGBA").save(out / "img" / name)

    for n in ("idle walkleft walkright runleft runright door indoor outdoor drawer cabinet wardrobe "
              "wardrobeexit1 wardrobeexit2 wardrobeexit3 walllight icon").split():
        image(f"assets/{n}.png", f"{n}.png")
    for i in (1, 2):
        image(f"assets/jumpscare/jumpscare{i}.png", f"jumpscare{i}.png")
    for i in range(1, 6):
        image(f"cutscenes/cutscene{i}.png", f"cutscene{i}.png")
    for i in range(16):
        image("assets/hand/hand.png" if i == 0 else f"assets/hand/hand {i + 1 if i < 15 else 15}.png", f"hand/{i}.png")
    for i in range(54):
        image(f"assets/hand/reloadanim/hand{i or ''}.png", f"reload/{i}.png")

    audio = {n: f"sesler/{n}" for n in (
        "ambient.mp3 ambient2.mp3 gulyabaniayaksesi.mp3 hiding.mp3 hiding2.mp3 jumpscare1.mp3 jumpscare2.mp3 "
        "jumpscare3.mp3 jumpscare4.mp3 key1.mp3 key2.mp3 kovalamaca.mp3 lamp.mp3 lockeddoor.mp3 opendoor.mp3 "
        "opendoorlock.mp3 opendrawer.mp3 openwardrobe.mp3 reload.mp3").split()}
    audio.update({"menu.mp3": "sesler/GULYABANİ MAIN MENU.mp3", "narration.mp3": "hikayeanlatimi.mp3",
                  "death.mp3": "sesler/breath/death.mp3", "escape.mp3": "sesler/breath/escapist.mp3",
                  "breath_tired.mp3": "sesler/breath/escape1.mp3", "breath_hide.mp3": "sesler/breath/hiding.mp3"})
    audio.update({f"whisper{i}.mp3": f"sesler/Uzak Fısıltı/{i}.mp3" for i in range(1, 15)})
    for name, rel in audio.items():
        p = find(rel)
        if p:
            shutil.copyfile(p, out / "audio" / name)

    ff = shutil.which("ffmpeg")
    if not ff:
        sys.exit("ffmpeg bulunamadı")
    videos = {"logo": "anim/Destroy Logo Animation.mp4",
              "mainmenu": "anim/mainmenu.mp4", "cutscene": "cutscenes/1.mp4"}
    for name, rel in videos.items():
        p = find(rel)
        if not p:
            continue
        print("video:", name)
        subprocess.run([ff, "-y", "-loglevel", "error", "-i", str(p), "-an", "-vf",
                        "scale=w='min(1280,iw)':h=-2,fps=30,format=yuv420p", "-c:v", "mpeg1video", "-q:v", "4",
                        "-f", "mpeg", str(out / "video" / f"{name}.mpg")], check=True)
        if name != "mainmenu":  # menü videosu sessiz oynar, müziği ayrıdır
            r = subprocess.run([ff, "-y", "-loglevel", "error", "-i", str(p), "-vn", "-c:a", "libvorbis", "-q:a", "5",
                                str(out / "audio" / f"{name}.ogg")])
            if r.returncode:
                print("  (ses kanalı yok)")

    shutil.copytree(ROOT / "data", out / "data", dirs_exist_ok=True)
    try:
        var = tmp / "ja.ttf"
        urllib.request.urlretrieve(FONT_JA, var)
        # değişken yazı tipinden okunaklı (500) ağırlığı sabitle
        from fontTools.ttLib import TTFont
        from fontTools.varLib.instancer import instantiateVariableFont
        instantiateVariableFont(TTFont(var), {"wght": 500}).save(out / "data/fonts/NotoSansJP.ttf")
    except Exception as e:
        print("uyarı: Japonca yazı tipi indirilemedi:", e)

    # Windows simgesi ve Store görselleri
    ico = find("build/icon.ico")
    if ico:
        shutil.copyfile(ico, ROOT / "packaging/icon.ico")
    store = ROOT / "packaging/store"
    store.mkdir(parents=True, exist_ok=True)
    for n in ("Square150x150Logo", "Square44x44Logo", "StoreLogo", "Wide310x150Logo"):
        p = find(f"build/{n}.png")
        if p:
            shutil.copyfile(p, store / f"{n}.png")
    shutil.rmtree(tmp, ignore_errors=True)
    if missing:
        sys.exit("eksik dosyalar:\n  " + "\n  ".join(missing))
    print("varlıklar hazır:", out)

if __name__ == "__main__":
    main()
