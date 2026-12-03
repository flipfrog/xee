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

- **8bit PseudoColor の X サーバが必要。** 描画がカラーマップのプレーンマスク
  （`XAllocColorCells`）を使っているため、24bit TrueColor の画面では
  `cannot allocate color cells` で終了する。
  - Xvfb: `Xvfb :1 -screen 0 1100x1000x8`
  - XQuartz: 設定 → 出力 → 色 を「256色」にして再起動（未検証）
- フォント `7x14` と `k14`（JIS X 0208）を使う。無い場合は代替フォントを探す。
- かな漢字変換は SKK サーバ（環境変数 `SKKSERVER`、既定 `localhost:1178`）と
  `~/.skk-jisyo` を使う。サーバが無くても起動できる。
- 図形は「クリックで始点 → クリックで終点」で描く。
- `ee/testdatas/test.epc` などは DOS 版のデータで Shift_JIS。読み込むときは
  `iconv -f SHIFT_JIS -t EUC-JP` で変換する。
