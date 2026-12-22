# libanthy改変パッチ（性質別）

上流 netsphere-labs/anthy（9100h系、基準コミット `70c573d`）への
改変18ファイル・+428/−156行を、性質別に3分割したものです。
01→02→03 の順に適用すると現行 `../anthy-src/` の改変を
正確に再現します（2026-12-22検証済み、全18ファイル一致）。

## 01-porting.patch — X68000移植必須（5ファイル・23ハンク）

`ANTHY_X68K` / `ANTHY_X68K_DRIVER` / `ANTHY_X68K_NO_LEARN`
マクロ分岐による移植。マクロを定義しなければ上流挙動に戻ります。

- `src-diclib/conf.c` — HOME="."固定、getpwuid/gethostname/
  getpid回避、診断printfのstderr化
- `src-diclib/file_dic.c` — mmap→malloc+fread全体読み込み、
  ドライバが渡す辞書バッファの採用（DRIVER）、quit時free
- `src-main/context.c` — chmod回避
- `src-worddic/priv_dic.c` — ファイルロック無効化、chmod回避、
  学習オフ（NO_LEARN）で個人辞書走査・書き込みを省略
- `src-worddic/record.c` — 学習オフで記録走査を省略

あわせて `anthy-src/config.h`（手書き）を追加しています
（パッチ外の新規ファイル）。

## 02-upstream-bugfix.patch — 上流バグ修正（1ファイル・1ハンク）

- `src-worddic/wtype.c` — `anthy_get_wtype()` で構造体を
  memsetゼロ初期化する

wtype_tは29bitビットフィールドで、残り3bitはパディングです。
上流の `anthy_wtype_equal()` はunionで32bitワード比較するため、
未初期化パディングのせいで品詞一致が常に偽になり、文節分割が
1かな単位に崩壊します（コンパイラ/最適化依存の未定義動作）。
**このパッチを落とすと変換が壊れます。** 上流へ出せる性質の
修正です。なお03のインライン版 `anthy_wtype_equal()` は
パディングをマスクして比較するため、03適用時は二重に安全です。

## 03-speedup.patch — 高速化（13ファイル・31ハンク）

68000実機で長文変換46秒→4秒台にした高速化群。変換結果が
不変であることを全文節・全候補ダンプ照合で確認済みです。
移植必須ではないため、上流更新時は再適用の要否を判断できます。

- wtype名ハッシュキャッシュ（strcmp約246,000回/変換の削減）
- `anthy_wtype_equal` / getter群 / `anthy_dic_ntohl` の
  インライン化（diclib.cの実体は削除）
- smallocサイズクラス別フリーリスト（arena mallocのO(n²)解消）
- get_poissonのpowキャッシュ、xchar型キャッシュ
- seq_entの (品詞キー, 最大頻度) 一覧API追加
  （`anthy_get_seq_ent_wtype_freqs`）
- depルールの事前パース（`anthy_get_dep_rules`、wt_key保持）
- wordlist/latticeまわりの比較・走査の削減

## 分類の注意

- `anthy/wtype.h` の `anthy_wtype_equal` インライン化は
  高速化（03）に入れていますが、パディングマスクにより
  02のバグも単体で回避します。02だけでも正しく動きます
- 01のマクロ分岐は上流挙動を変えないため、ホストビルドでも
  そのまま使えます
