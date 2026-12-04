# xee
very old eepic editor

1994年頃に Linux 上で開発し、SunOS/Solaris にも移植した X Window 用の図形エディタ
（DOS 版 ee の X 版）。描いた図形を TeX(eepic) や xfig 形式に変換できる。

## ビルド

必要なもの: C++ コンパイラ、make、pkg-config、iconv、libX11、libXpm

```sh
# macOS (Homebrew)
brew install libx11 libxpm pkg-config
# Debian/Ubuntu
sudo apt install g++ make pkg-config libx11-dev libxpm-dev xfonts-base

make
```

ソースは UTF-8 で管理しているが、プログラム内部は EUC-JP 前提で動作する。
ビルド時に iconv でソースを EUC-JP に変換して `obj/` に置き、それをコンパイルする
（`config.mk` 参照）。`.epc` ファイルや TeX 出力も EUC-JP になる。

## 実行

```sh
cd ee && ./xee [file.epc]
```

- 24bit TrueColor と 8bit PseudoColor のどちらの X サーバでも動く。
  描画はもともと 8bit PseudoColor のカラーセルのビットプレーンを使う方式で、
  TrueColor では `classlib/vcanvas.cc` がキャンバスを画面外の仮想フレーム
  バッファに描かせ、色に変換してウィンドウへ転送する。
- macOS では XQuartz を入れて、その上で実行する。
- フォント `7x14` と `k14`（JIS X 0208）を使う。無い場合は代替フォントを探す。
- かな漢字変換は SKK サーバ（環境変数 `SKKSERVER`、既定 `localhost:1178`）と
  `~/.skk-jisyo` を使う。サーバが無くても起動できる。
- 図形は「クリックで始点 → クリックで終点」で描く。
- `ee/testdatas/test.epc` などは DOS 版のデータで Shift_JIS。読み込むときは
  `iconv -f SHIFT_JIS -t EUC-JP` で変換する。

## SKK サーバ（かな漢字変換）

`skkserv/Dockerfile` で、SKK サーバ（dbskkd-cdb）と辞書（SKK-JISYO.L）の
コンテナを作れる。辞書は EUC-JP で、xee の内部の文字コードと同じ。

```sh
docker build -t xee-skkserv skkserv
docker run -d --name xee-skkserv -p 127.0.0.1:1178:1178 xee-skkserv

cd ee && ./xee          # SKKSERVER を指定しなければ localhost:1178 に繋ぐ
```

- 止めるときは `docker rm -f xee-skkserv`。
- サーバに繋がらないと、起動時に標準エラー出力へ
  `xee: cannot connect to SKK server ...` と出て、ローカル辞書だけで変換する。
- ローカル辞書 `~/.skk-jisyo` も EUC-JP で書く。今の ddskk などは UTF-8 で
  保存することがあるので、そのときは `iconv -f UTF-8 -t EUC-JP` で変換する。
- 文字列ツールで入力するとき、`Ctrl-J` でかなモードに、`l` で英字モードに切り替える。
  大文字で始めると変換の対象になり、スペースで変換、Return で確定する。
