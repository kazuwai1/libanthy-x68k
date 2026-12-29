# libanthy for X68000 (MoFEP)

X68000/Human68k向け日本語入力FEP「MoFEP」の変換エンジンとして使う
libanthyの移植版です。

- 上流: [netsphere-labs/anthy](https://github.com/netsphere-labs/anthy)
  （EUC-JP版 anthy-9100h系、基準コミット `70c573d`）
- バージョン方針: 上流9100hベース＋移植版番号（例 `9100h-x68k.1`）
- MoFEP本体リポジトリからは git submodule として参照される想定です
  （`git clone --recursive` で取得される形）

## ライセンス

**LGPLv3条件で扱います。**

上流ソースのヘッダは大半がLGPLv2 or laterですが、
`anthy-src/src-worddic/textdic.c` だけがLGPLv3 or laterで、
ドライバ用ビルドに実際に静的リンクされます。そのため全体を
LGPLv3条件として扱うのが安全側です。

- `LICENSE.LGPL-3.0` — LGPLv3全文（上流 `COPYING.anthy`）
- `LICENSE.GPL-3.0` — GPLv3全文（LGPLv3が組み込む条文。
  上流ツリーに無いため別途同梱）
- `COPYING.upstream-notice` — 上流ルート `COPYING` の告知文
  （LGPLv2+/GPLv2+の短い告知。経緯として保持）
- 辞書データ（alt-cannadic）はGPLv2系で、別プロジェクト
  （辞書生成）で扱います。このリポジトリの `anthy-src/` は
  上流ツリーの形のまま保持しています

MoFEP本体（MIT）をこのライブラリと静的リンクした配布バイナリ
（.sys）には、LGPLv3のCombined Works条件（条文同梱、改変ソース
入手手段、再リンク用オブジェクト＋ビルド手順）が付きます。

## 改変内容

上流への改変は21ファイル・+673/−178行で、性質別に4つの
パッチとして `patches/` に固定しています。詳細と分類根拠は
[patches/README.md](patches/README.md) を参照してください。

1. `patches/01-porting.patch` — X68000移植必須
   （`ANTHY_X68K` / `ANTHY_X68K_DRIVER` / `ANTHY_X68K_NO_LEARN`
   マクロ分岐。mmap回避、HOME/conf固定、学習オフ等）
2. `patches/02-upstream-bugfix.patch` — 上流バグ修正
   （wtypeのパディング未初期化。**落とすと文節分割が壊れます**）
3. `patches/03-speedup.patch` — 高速化
   （変換結果不変をダンプ照合済み。移植必須ではありません）
4. `patches/04-user-learn.patch` — ユーザー辞書（MoFEP `/U`）と
   学習記録（`/L`）対応（遅延オープン、journal派生名、
   起動時テスト変換中の遅延オープン抑制）

加えて `anthy-src/config.h`（手書き、autoreconf不使用）を
追加しています。経緯の記録は [CHANGES.md](CHANGES.md) です。

パッチは上流基準コミットへ 01→02→03→04 の順に適用すると、
現行 `anthy-src/` の改変21ファイルを再現します
（01〜03は2026-12-22、04はMoFEP 0.2.1準備時と
0.3準備時の遅延オープン抑制追加後に検証）。

## ビルド

MoFEPドライバ用（ドライバ辞書バッファ＋ユーザー辞書／学習記録）:

```sh
./build-driver.sh
# -> x68k-obj-driver/libanthy.a
```

前提: elf2x68k（`$HOME/workspace/elf2x68k/m68k-xelf`）の
`m68k-xelf-gcc`。コンパイル対象は src-main / src-splitter /
src-worddic / src-ordering / src-diclib の全 `.c` で、
`-O2 -m68000 -DHAVE_CONFIG_H -DANTHY_X68K
-DANTHY_X68K_DRIVER` でビルドします。ユーザー辞書と学習記録の
パスは MoFEP が `anthy_x68k_set_paths()` で渡し、ファイルは
変換で必要になった時に遅延オープンされます。起動時テスト変換では
MoFEPが `anthy_x68k_set_lazy_suppress()` で抑制し、組み込み時の
パスではユーザー辞書・学習記録を開きません。

.a＋.hをパックしたZIPリリースは行いません。改変ソースの
入手手段はこのリポジトリの公開で満たし、再リンク用
オブジェクト＋ビルド手順はMoFEP側で用意します。
