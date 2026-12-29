# CHANGES — libanthy X68000移植

現在の差分の一覧（性質別パッチ）: [patches/README.md](patches/README.md)
- `patches/01-porting.patch` 移植必須
- `patches/02-upstream-bugfix.patch` 上流バグ修正（落とすと壊れる）
- `patches/03-speedup.patch` 高速化（結果不変を照合済み）
- `patches/04-user-learn.patch` ユーザー辞書（/U）・学習記録（/L）対応

以下は移植作業の経緯記録です。

## 起動時テスト変換の遅延オープン抑制 (2026-12-29、MoFEP 0.3)

- `anthy_x68k_set_lazy_suppress()` を追加し、抑制中は `/U`
  ユーザー辞書の走査、`/L` 学習記録の遅延ロード、journal追記を
  行わないようにした
- MoFEPの `/V` 起動時テスト変換が、ドライブ名変更前の組み込み時
  パスでファイルを開いたり作成したりしないための修正
- 変更は `patches/04-user-learn.patch`（6ファイル・27ハンク）へ反映

## ユーザー辞書・学習記録対応 (2026-12-28、MoFEP 0.2.1)

- ドライバ用ビルドで `ANTHY_X68K_NO_LEARN` を外し、学習を有効化
- `anthy_x68k_set_paths()` でMoFEPの `/U`・`/L` パスを受け取り、
  組み込み時は記憶のみ、変換で必要になった時に遅延オープン
- `/U` はテキスト形式ユーザー辞書を参照のみで使う
  （CRLF対応、ファイルが無ければユーザー辞書なしで続行）
- `/L` はbase＋journal派生名（`LEARN.DAT` → `LEARN2.DAT`）で
  学習を記録し、再起動後も候補順へ反映。未指定時はメモリ上
  のみで学習し、ファイルは作成しない
- 変更は `patches/04-user-learn.patch`（6ファイル）に固定

---
# Anthy X68000移植 第一段階 (2026-12-18)

## 生成物
- フル辞書 `anthy-src/mkanthydic/anthy.dic` 20,706,200 B (word_dic+dep_dic+trans/cand/corpus等、コーパス反復3周)
- ミニ辞書 `anthy-src/mkanthydic/anthy-mini.dic` 695,476 B (gtankan+adjust+extra+utf8のみ、corpus系なし)
- `x68k-obj/libanthy.a` 342,364 B (elf2x68k, -O2 -m68000 -DANTHY_X68K)
- `anthy_test.x` 352,144 B / `test_main.c` / `run/` (run68x実行用: anthy_test.x + ミニ辞書をanthy.dicとして配置)
- ホスト用 `host-obj/libanthy_host.a`, `test_host`

## 辞書生成 (autoreconfなし・手作業)
config.hを手書きし、src-main/src-splitter/src-worddic/src-ordering/src-diclibをgccで直接コンパイル。
ツール: mkworddic (mkdic/writewords/mkudic/calcfreq), mkdepgraph (depgraph/で実行、INDEPWORD_INPUT_FILENAME="indepword-wt.txt"),
mkfiledic, calctrans, proccorpus (+src-util/convdb.c)。
手順: dict.args (@top_srcdir@→..) で anthy.wdic → all.depword連結 → mkdepgraph → mkfiledic -i でdic0 →
proccorpus -d dic corpus/*.txt > parsed_data → calctrans で corpus_info/weak_words → calctrans -c → mkfiledic で anthy.dic。
反復3周実施 (proccorpus 1周約60秒)。

## anthy-src内変更ファイル
- `config.h` (新規): PACKAGE/VERSION/CONF_DIR="."
- `src-diclib/file_dic.c`: ANTHY_X68K時 mmap→malloc+fread全体読み込み、quit時free。診断printf入り。
- `src-diclib/conf.c`: ANTHY_X68K時 HOME=".", DIC_FILE="anthy.dic" 固定、getpwuid/gethostname/getpid回避。
- `src-worddic/priv_dic.c`: ANTHY_X68K時 ファイルロック無効化、chmod回避。
- `src-main/context.c`: ANTHY_X68K時 chmod回避。
- `mkworddic/dict.args`, `mkworddic/dict-mini.args` (生成用)

## 実行結果
- ホスト: 「かんじ」→1文節 感じ/幹事/漢字... (フル辞書)。長文「きょうはいいてんきですね」は文節分割が粗い (要調査)。
- run68x: フル辞書20MBはmalloc失敗でanthy_init失敗。ミニ辞書695KBでは起動し変換動作 (候補数はホストdic0と一致、EUC-JP出力)。
  学習辞書まわりで opendir/DOSCALL FILES未実装の警告が出るが動作継続。
- 辞書の渡し方: run68xはカレントディレクトリのホストファイルをそのまま開ける (fopen "anthy.dic")。

## 詰まった点・次課題
- フル辞書20MBはX68k RAMに載らない。辞書縮小が必須 (gcanna.ctdが支配的)。
- 長文の文節分割が粗い。コーパス反復不足かEUC入力処理か要切り分け。
- 学習辞書 (priv_dic/record) のパス・opendir依存の整理。

## 訂正・追加確認 (2026-12-18 22:44)
- 上記「かんじ変換動作確認」は言い過ぎだった。ホストで再確認すると、フル辞書・ミニ辞書とも「かんじ」は3文節（か/ん/じ、第一候補 価/ん/路 等）に分かれ、「きょうはいいてんきですね」も1かな単位に崩れる。文節を強制的に伸ばす（anthy_resize_segment +1 を2回）と「かんじ」候補22件は出るが第一候補は莞爾で、感じ/漢字は上位に来ない。つまり単語エントリ自体は辞書内にあるが、文節分割・候補順序付け（depグラフ／頻度／スコアリング）のどこかが崩れている。dic0（コーパス反復前）でも同じなので、コーパス反復不足が主因ではない。
- 辞書セクション内訳（ヘッダ解析）: フル辞書20,706,200 Bのうち word_dic 20,575,552 B（99.4%）、dep_dic 58,944 B、corpus_bucket 65,600 B、その他は数KB。ミニ辞書695,476 Bは word_dic 636,480 B + dep_dic 58,932 B。縮小はコーパス系を落としても効かず、単語エントリ（gcanna 138,637行 + compound 76,757行等）の選別が本丸。
- 次の順序: まず文節分割が崩れる原因を切り分けて「かんじ」→1文節・感じ/漢字が上位、をホストで確認する。その後に辞書縮小。

## 文節分割崩壊の切り分け・修正 (2026-12-18 23時台)
- 項目1: config.h/固定化設定に文節分割・スコア用パラメータは存在しない (anthy_conf_get_strはCONFFILE/DIC_FILE/ANTHYDIR/ZIPDICT/HOME/SESSION-IDのみ。ANTHYDIR/ZIPDICT未設定は変換に無関係)。HAVE_*マクロもソース中で未使用。
- 項目2: 辞書生成手順はMakefile.am (maintainer mode) と一致。セクションは全て非ゼロ (word_dic 20.5MB, dep_dic 58,944B/127ルール/377ノード, trans_info 2,816B, cand_info 2,624B, corpus_bucket 65,600B, corpus_array 344B, weak_words 128B)。単語引き・hash・depグラフ終端も正常。
- 真因: src-worddic/wtype.c の anthy_wtype_equal() が29bitビットフィールド構造体をunionで整数比較しており、未初期化パディングビットのせいで品詞一致が常に偽になっていた。そのため make_word_list で全ルールのfreqが0となり自立語word_listが生成されず、1かな単位に崩壊していた (コンパイラ/最適化依存の未定義動作)。
- 修正: anthy_get_wtype() でmemsetゼロ初期化 + anthy_wtype_equal() をフィールド別比較に変更。host-obj/libanthy_host.a と test_host を更新済み。x68k側libanthy.aは未再ビルド。
- 再確認 (ホスト、フル辞書): 「かんじ」→1文節、感じ/幹事/漢字/監事...。「きょうはいいてんきですね」→3文節 (教派|謂|天気ですね、今日は/いいは第2候補)。分割は正常化、第一候補の順序はまだ粗い。
- 残課題: parsed_dataにデバッグprintf (CONFFILE/DIC_FILE/dep_word等) が混入しており、corpus反復で学習したtrans/cand情報が汚れている可能性。printfをstderr化/除去して辞書再生成すると候補順序が改善するか要確認。ミニ辞書は単語・corpus不足で長文は崩れる (想定内)。次は辞書縮小。

## printf混入修正・辞書縮小・x68k再ビルド (2026-12-18 23時台)
- src-diclib/conf.c・file_dic.c の診断printf (CONFFILE/DIC_FILE/dic fopen等) をstderr化。parsed_data先頭の混入2行が消えたことを確認 (dep_word/segments行はproccorpusの正規出力)。
- フル辞書再生成 (コーパス反復3周、wtype修正後): 22,112,448 B。候補順序: 「かんじ」感じ/漢字/幹事 (旧: 感じ/幹事/漢字) と改善。「きょうはいいてんきですね」3文節 今日|配位|天気ですね (旧: 教派|謂|天気ですね)。第一文節は改善、はいい部分は依然崩れる。
- 重要: コーパス学習セクション (trans_info/cand_info/corpus_array/bucket/weak_words) が計約1.34MBある (旧辞書では学習が崩れていて数十KBだった)。縮小辞書にコーパス反復2周を付けると+約1.34MBで、テスト文の品質差は確認できなかったため、縮小案はコーパスなし (dic0形式) を採用。コーパスセクションの剪定は今後の課題。
- 縮小方式: compound.t (76,757行) と g_fname.t (人名10,474行) を除外し、gcanna.ctd を品詞グループ単位で頻度選別 (1行に複数品詞グループがあるため単純な候補数切り捨ては不可と判明)。gcannaf/gtankan/adjust/extra/utf8は維持。
  - g300 (freq>=300): dic 1,324,148 B。「かんじ」感じ/漢字、「きょうは…」3文節 今日は|いい|天気ですね。
  - gmix (freq>=300 + freq=250かつT35/T30以外): dic 1,504,052 B。「かんじ」感じ/漢字/幹事、「きょうはいいてんきですね」3文節 今日は|いい|天気ですね (完全一致)、「わたしはがくせいです」私は|学生です、「とうきょうにいきます」東京に|行きます。**採用** → `anthy-1.5m.dic`。
  - g250x (freq>=300 + freq=250かつT35以外): dic 1,747,508 B。品質はgmixと同等だが目標超過。
  - 参考: 候補数切り捨て案 v300c3 は1,442,868 Bだが「かんじ」候補が感じのみに減るため不採用。
- 生成物: `anthy-1.5m.dic` 1,504,052 B、生成用 `anthy-src/mkworddic/gcanna-gmix.ctd`・`dict-gmix.args`・`anthy-gmix.wdic`。再現用 `build.sh` (host+x68kビルド、wtype修正込み) と `dicgen.sh` (コーパス反復) を追加。
- x68k: libanthy.a 342,740 B / anthy_test.x 352,426 B を再ビルド。run68xで anthy-1.5m.dic を読み「かんじ」1文節 感じ/漢字/幹事/かんじ/カンジ を確認。
- 残課題: コーパスセクション剪定 (約1.34MB→どこまで落とせるか)、学習辞書opendir警告、実機RAMでの常駐サイズ検討、SJISブリッジ。

## コーパス剪定評価・SJISブリッジ・メモリ計測 (2026-12-18 深夜)
- コーパス剪定: corpus_info の trans_info/cand_info 行を重み(weight)で剪定。w>=2で1.07MB→256KB (重み86%保持)、w>=5で90KB (77%)、w>=10で48KB。corpus_bucket/array+weak_wordsは295KBで内部剪定は索引破壊のため対象外 (付ける/付けないの二択)。
- 評価: 日常文12文、第一候補連結の期待文一致数。base(コーパスなし)1,504,052B=9/12、full+1.37MB=9/12、trans/cand全量=10/12、corp(bucket/array/weakのみ)+295KB=9/12、tcw2(+262KB)=10/12、**tcw5(+92KB、計1,595,904B)=10/12**、tcw10(+49KB)=9/12、tcw2corp=9/12、tcw5corp=9/12 (文節分割も1文悪化)。
  - 結論: コーパス付加の効果は小さく「電話をかけて」が書けて→かけてに直る程度で、「いきます」は生きます/いきますのまま。付けるならtcw5が最小コストで最良。候補として `anthy-1.6m-tcw5.dic` を別置 (anthy-1.5m.dicは置き換えていない)。詳細 `corpus-eval/results.txt`、生成物 `corpus-eval/dic-*.dic`。
  - 注意: コーパスセクションはフル辞書で学習したものを流用。gmix辞書で再学習すれば結果が変わる可能性あり。
- SJISブリッジ: `anthy_bridge.c/h` 新規。JIS X 0208は区点計算変換 (全コードポイントでPython codecsと照合済み)、半角カナは0x8E付け外し、ASCII素通し、未対応/不正は'?'。test_mainをSJIS入出力化 (引数もSJIS)。
  - ホスト: roundtrip OK (漢字かんじｶﾝｼﾞABC)、「かんじ」感じ/漢字/幹事/かんじ/カンジ、「きょうはいいてんきですね」今日は|いい|天気ですね をSJISで確認。
  - run68x: roundtrip OK、「かんじ」同上をSJISで確認 (引数渡しは未確認、デフォルト入力で確認)。
- メモリ計測: test_mainにDOS _MALLOC(-1)表示追加 (戻り値raw=0x81xxxxxx、下位24bitが最大確保可能ブロック)。run68x+anthy-1.5m.dic:
  - start 11,984,576 B → anthy_init後 10,518,512 B (差1,466,064 B、辞書1.5MB分) → set_string後 10,469,360 B (差49,152 B) → anthy_quit後も同値 (最大ブロックは戻らない)。
  - run68xのメモリ量は実機と異なるため、差分のみ参考。常駐化時は辞書1.5MB+作業領域約50KB+コード342KBが目安。
- 残課題: gmix辞書でのコーパス再学習評価、学習辞書固定ファイル名化、実機でのメモリ/速度確認、GAS化・ドライバ組み込み。

## 実機確認用テスト一式 (2026-12-19)
- test_mainに速度計測追加 (長文set_string x100、_dos_gettim2 1/100秒単位)。run68x参考値 257cs (約25.7ms/回)。
- `anthy-x68k-test.zip` 1,403,597 B (MD5 42c13e07c7bc1a75abc4970fa08685ae、114ファイル) を配置。中身: anthy_test.x (354,048 B) + anthy.dic (1.5m) + anthy-tcw5.dic + README.md/txt (SJIS) + src/ (anthy-src変更込み必要部分、test_main.c、anthy_bridge、build-x68k.sh、CHANGES.md)。
- 同梱ソースのビルド検証済み (zip展開→build-x68k.sh→anthy_test.x/libanthy.a生成)。辞書生成用データ (alt-cannadic/mkworddic生成物等) は含めていない。

## XM6ハング切り分け版 anthy_test2.x (2026-12-19)
- 症状: XM6 (68040エミュ) で anthy_test.x が候補表示 (cand4) 後、done まで進まず Ctrl+C も効かない。メモリ表示・候補は正常。
- `test_main2.c` 新規 (test_main.cベース): 候補表示以降の各段階にマーカーprintf+fflush。
  - M01 候補表示後 / M02 gettim2(t0)前 / M03 gettim2後 (t0値表示) / M04 ベンチ10回ごと進捗 / M05 ベンチループ後・gettim2(t1)前 / M06 gettim2後 (t1値) / M07 release_context前 / M08 release後 / M09 anthy_quit前 / M10 quit後 / M11 終了前 → done
  - 引数オプション (順序任意、非オプション第1引数=辞書、第2引数=読み): `nobench` (速度計測スキップ)、`bench=N` (回数指定)、`noquit` (anthy_quitスキップ)
- `anthy_test2.x` 355,118 B (MD5 4c620db02e842ff2fbae1cc62a936fc0)。既存 x68k-obj/libanthy.a とリンク。
- run68x確認: nobench で M01→M11→done 完走。bench=10 でも M01→M11→done 完走 (bench 6cs、壁時計6.3秒。set_string毎に学習辞書opendir警告が大量に出るため)。
- 原因候補:
  1. ベンチ100回の set_string が毎回 anthy_ask_scan 経由で学習辞書ディレクトリを opendir/stat する (word_dic.c do_gang_load_dic→priv_dic.c anthy_ask_scan)。XM6実FSでは _FILES 検索が遅い/止まる可能性。初回set_stringは通っているので単発opendir自体は致命的でないが、100回×2箇所の走査が実質ハングに見える可能性。
  2. _dos_gettim2 のXM6/Human68k実装差 (M02で止まればこれ)。
  3. anthy_quit 内の解放処理 (quit_contexts/personality/splitter/dic→allocator)。opendirはquit経路には無い。M09で止まればこれ。
  4. 68040固有: -m68000コード自体は候補表示まで動作。ベンチ結果printfの浮動小数点 (%.1f) はM06後・bench行前で止まれば候補。
- 切り分け手順 (XM6): `anthy_test2.x nobench` → `anthy_test2.x bench=1` → `anthy_test2.x bench=10` → 必要なら `noquit` 併用。最後に表示されたマーカーで箇所特定。

## 学習オフ版 anthy_test3.x (2026-12-19)
- 背景: XM6実測 長文変換 68040約201ms/回、MC68000 10MHz約2.17秒/回 (学習辞書走査込み)。set_string毎の学習辞書走査を切って純粋な変換速度を測る。
- 変更 (コンパイル時マクロ ANTHY_X68K_NO_LEARN で切り替え可能、マクロなしビルドもコンパイル確認済み):
  - `src-worddic/priv_dic.c`: anthy_ask_scan 即return (個人辞書/インポート辞書のopendir/stat走査なし)、anthy_copy_words_from_private_dic (未知語学習引き) スキップ、anthy_add_unknown_word/anthy_forget_unused_unknown_word スキップ、anthy_check_user_dir スキップ。
  - `src-worddic/record.c`: anthy_create_record で常時 is_anon=1 とし recordファイル読み込み (check_record_encoding/read_base/read_journal) をスキップ。is_anonにより sync_add/commit系もファイルに触れない。anthy_reload_record 即return (set_string毎のstat再読み込みなし)。
  - 注意: 候補履歴 (CAND_HISTORY等) のメモリ内学習は残る (ファイルには書かない)。個人辞書の単語も使われない。
- 生成物: `anthy_test3.x` 353,464 B (MD5 c5a8fb399cd523395da913b15f302371)、`test_main3.c` (test2ベース+学習オフ表示+長文文節表示)、学習オフ版ライブラリ `x68k-obj-nolearn/libanthy.a` 340,276 B (既存 x68k-obj/libanthy.a は学習ありのまま保持)。
- run68x確認 (anthy-1.5m.dic): opendir/DOSCALL FILES警告ゼロ (学習あり版はbench=10で22回)。変換結果は学習あり版と同一: 「かんじ」1文節 感じ/漢字/幹事/かんじ/カンジ、長文3文節 今日は|いい|天気ですね。M01→M11→done完走。
- run68x bench参考値: bench=100 で257cs (学習あり版anthy_test.xの257csと同値)。run68xではDOSCALL FILES未実装で即戻るため走査コストがほぼゼロで、gettim2値もホスト負荷で変動する (bench=10で6cs〜202cs)。壁時計もエミュレータ実行速度支配 (約0.62秒/回) で比較にならない。ホストnative学習オフ版は辞書読み込み込みでbench=100が0.21秒。
  - つまり高速化の効果はXM6/実機でしか測れない。XM6手順: `anthy_test3.x bench=1` → `bench=10` → `bench=100` (辞書はカレントのanthy.dic、引数で辞書/読み指定可、nobench/noquitも可)。68000 10MHzで2.17秒/回→どこまで下がるか、68040で201ms/回→同、が判定材料。

## ドライバ用libanthy（2026-12-20、myfep gas11）
- `build-driver.sh` 新規: -DANTHY_X68K -DANTHY_X68K_NO_LEARN
  -DANTHY_X68K_DRIVER で `x68k-obj-driver/libanthy.a`（339,392 B）を生成。
- `src-diclib/file_dic.c` にANTHY_X68K_DRIVER分岐追加:
  myfep cmd_initが読み込んだ dic_buf/dic_size をそのまま採用
  （fopen/mallocコピーなし、quit時freeなし）。
- myfep側はnewlibをリンクせず myfep_shim.c（アリーナmalloc等）で
  libcシンボルを提供。run68xハーネスで「かんじ」→感じ seg=1 cand=3、
  arena_used=53096、fail=0、abort=0 を確認。詳細はmyfep/GAS_README.md。

## 変換高速化 (2026-12-20、myfep gas16)
- 実測46秒/変換（68000 10MHz、ドライバ版）vs anthy_test3.x
  2.17秒/回の差は、myfep_shim.c旧アリーナmallocの
  first-fit線形走査+free時前ブロック線形走査によるO(n^2)が真因。
  1変換あたりmalloc約2,416回/free約2,485回/realloc約685回。
  qsort（挿入ソート、551回・nmemb最大76）は無罪。
  ホスト再現: shim 16.6ms vs glibc 2.1ms/変換。
- myfep_shim.cをサイズクラス別フリーリスト+バンプ確保に置換。
  ホスト2.1ms/変換（glibc同等）、run68xハーネス壁時計
  旧shim18.7秒→新8.6秒（長文×20、ドライバ構成）。
- src-splitter/lattice.c get_poissonに(lambda,r)キャッシュ追加。
  lambda=20.0固定・r=2..6で変換ごと509回のsoft-double
  pow/expが初回5回のみに。値は直接計算と同一、変換結果不変。
- x68k-obj-driver/libanthy.a再ビルド 339,900B。
  詳細はmyfep/GAS_README.md gas16節。

## 変換高速化第2弾 (2026-12-20、myfep gas17)
- gas16実測約15秒/変換 (68000 10MHz) の残りボトルネックを
  ホスト計測 (--wrap + gprof) で切り分け。最大要因は
  anthy_type_to_wtype の162エントリ線形探索による
  strcmp 246,543回/変換。次いで anthy_wtype_equal
  47,326回、anthy_dic_ntohl 46,506回、smallocの
  全ページ線形走査、get_xchar_typeの表線形探索など。
- 対策: wtype名ハッシュキャッシュ (プロービング方式。
  直接マップは頻出名の衝突で無効化されることを確認)、
  wtype_equal/getter/dic_ntohlのインライン化、
  smallocフリーリスト化、xchar_type結果キャッシュ、
  find_gang_elmのxstr直接比較。あわせてmyfep側shimの
  qsortクイックソート化・realloc成長・runtimeワード化。
- ホスト長文変換 約2.1ms→0.72〜0.79ms、strcmp
  246,543→約5,270回/変換。文10種×2回の全文節・全候補
  ダンプが旧libと完全一致 (変換結果不変)。
- run68xハーネス (かんじ+長文×20) 壁時計15.3秒→4.1秒。
- x68k-obj-driver/libanthy.a再ビルド 337,402B。
  詳細はmyfep/GAS_README.md gas17節。

## 変換高速化第3弾 (2026-12-20、myfep gas20)
- gas19実測約5秒/変換 (68000 10MHz) の残りをホスト計測で
  切り分け。最大要因は anthy_get_seq_ent_wtype_freq の
  dic_ents走査約112,000回/変換 (make_word_listが全depルール
  127件×dic_ents平均44件を走査。異なる品詞は平均4.5種)。
  次いで anthy_get_nth_dep_rule の品詞名引き直し約2,667回/変換。
- 対策: word_dic.cに anthy_get_seq_ent_wtype_freqs (品詞キー→
  order==0最大頻度の一覧) を追加し make_word_list は引き当てに
  変更 (ext_ent・超過時は従来経路)。depgraph.cはdepルールを
  初回に全件パースして保持 (anthy_get_dep_rules、wt_key付き)。
  wtype.hに anthy_wtype_key インライン追加。
- ホスト長文変換 0.52ms→0.38ms/変換、run68xハーネス
  (長文×20) 3.42秒→2.90秒。文11種×2回の全文節・全候補
  ダンプが旧libと完全一致 (変換結果不変)。
- 残りは match_nodes・gang load/fill等の本質的処理が中心。
  seq_entの変換またぎキャッシュはアリーナ/無効化設計が
  要るため見送り。
- x68k-obj-driver/libanthy.a再ビルド 338,236B。
  詳細はmyfep/GAS_README.md gas20節。
