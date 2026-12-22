/*
 * 品詞型を管理する
 * 中身はwtype_tの内部のレイアウトに強く依存する。
 *
 * Copyright (C) 2000-2007 TABATA Yusuke
 */
/*
  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307  USA
 */
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <anthy/wtype.h>
#include "dic_main.h"

wtype_t anthy_wt_none, anthy_wt_all;

wtype_t anthy_wtype_noun, anthy_wtype_num_noun;
wtype_t anthy_wtype_a_tail_of_v_renyou;

struct wttable {
  const char *name;
  int pos;
  int cos;
  int scos;
  int cc;
  int ct;/*カ変など*/
  int flags;
};

/* 辞書中の品詞の名前を品詞に変換するテーブル */
// static struct wttable wt_name_tab[]
#include "wtab.h"


static wtype_t
anthy_get_wtype (int pos, int cos, int scos, int cc, int ct, int wf)
{
  wtype_t w;

  memset(&w, 0, sizeof(w));
  w.pos = pos;
  w.cos = cos;
  w.scos = scos;
  w.cc = cc;
  w.ct = ct;
  w.wf = wf;

  return w;
}

static struct wttable *
find_wttab(struct wttable *array, const char *name)
{
  assert(array);
  assert(name);

  struct wttable *w;
  for (w = array; w->name; w++) {
    if (!strcmp(w->name, name)) {
      return w;
    }
  }
  return NULL;
}

void
anthy_init_wtypes(void)
{
  anthy_wt_all = anthy_get_wtype (POS_NONE, COS_NONE, SCOS_NONE,
				  CC_NONE, CT_NONE, WF_NONE);

  anthy_wt_none = anthy_get_wtype (POS_INVAL, COS_NONE, SCOS_NONE,
				   CC_NONE, CT_NONE, WF_NONE);

  /* {"名詞35",POS_NOUN,COS_NONE,SCOS_T35,CC_NONE,CT_NONE,WF_INDEP} */
  anthy_type_to_wtype ("#T", &anthy_wtype_noun);

  /* {"数詞",POS_NUMBER,COS_NN,SCOS_NONE,CC_NONE,CT_NONE,WF_INDEP} */
  anthy_type_to_wtype ("#NN", &anthy_wtype_num_noun); /* exported for ext_ent.c */

  /* {"形容詞化接尾語",POS_D2KY,COS_NONE,SCOS_A1,CC_NONE,CT_HEAD,WF_INDEP} */
  /* {"#D2KY",POS_D2KY,COS_SUFFIX,SCOS_A1,CC_A_KU,CT_HEAD,WF_INDEP} # "形容詞化接尾語(しづらい,がたい)" */
  anthy_type_to_wtype ("#D2KY", &anthy_wtype_a_tail_of_v_renyou); /* exported for metaword.c */
}

/**
 * Search 品詞 (word class).
 * @param s  word class name. Ex. "#K5"
 * @param [out] t  found word class.
 * @return word class name (= s). If failed, NULL.
 */
/* gas17: anthy_type_to_wtype は1変換で約2,840回呼ばれ、
 * 162エントリの線形探索で strcmp が約246,000回/変換に達していた
 * (68000では支配的)。名前は最大7文字なので、名前をキーにした
 * 小さなハッシュキャッシュで引く。結果(戻り値・*t)は従来と同一。
 * wt_name_tab は静的テーブルで内容は変わらないため無効化不要。 */
#define WT_CACHE_SIZE 512
struct wt_cache_ent {
  unsigned int key0, key1; /* 名前をパックしたキー (0,0 = 空き) */
  const char *result;	/* w->name、または見つからなければNULL */
  wtype_t wt;
};
static struct wt_cache_ent wt_cache[WT_CACHE_SIZE];

const char *
anthy_type_to_wtype(const char *s, wtype_t *t)
{
  assert(s);
  assert(t);

  struct wttable *w;
  if (s[0] != '#') {
    *t = anthy_wt_none;
    return NULL;
  }
  /* キャッシュ参照 (名前が8文字以上なら従来経路)。
   * 直接マップだと頻出名同士の衝突で毎回追い出し合うため、
   * 空きスロットまでプロービングする (名前は最大162種) */
  {
    unsigned int h = 0, key0 = 0, key1 = 0;
    int i;
    for (i = 0; s[i]; i++) {
      if (i >= 7) {
	h = WT_CACHE_SIZE;	/* 長すぎる: キャッシュ不使用 */
	break;
      }
      h = h * 33 + (unsigned char)s[i];
      if (i < 4)
	key0 = (key0 << 8) | (unsigned char)s[i];
      else
	key1 = (key1 << 8) | (unsigned char)s[i];
    }
    if (h != WT_CACHE_SIZE) {
      struct wt_cache_ent *e = NULL;
      unsigned int probe;
      for (probe = 0; probe < WT_CACHE_SIZE; probe++) {
	e = &wt_cache[(h + probe) & (WT_CACHE_SIZE - 1)];
	if (!e->key0 && !e->key1) {
	  break;		/* 空き: ここへ登録 */
	}
	if (e->key0 == key0 && e->key1 == key1) {
	  *t = e->wt;
	  return e->result;
	}
      }
      if (probe == WT_CACHE_SIZE) {
	e = NULL;		/* 満杯: キャッシュ不使用 */
      }
      w = find_wttab(wt_name_tab, s);
      if (!w) {
	*t = anthy_wt_all;
	if (e) e->result = NULL;
      } else {
	*t = anthy_get_wtype(w->pos, w->cos, w->scos, w->cc, w->ct,
			     w->flags);
	if (e) e->result = w->name;
      }
      if (e) {
	e->key0 = key0;
	e->key1 = key1;
	e->wt = *t;
	return e->result;
      }
      return w ? w->name : NULL;
    }
  }
  w = find_wttab(wt_name_tab, s);
  if (!w) {
    *t = anthy_wt_all;
    return NULL;
  }
  *t = anthy_get_wtype(w->pos, w->cos, w->scos, w->cc, w->ct, w->flags);
  return w->name;
}

/* anthy_wtype_equal と anthy_wtype_get_* は wtype.h で
 * static inline 化した (gas17) */

void
anthy_print_wtype(wtype_t w)
{
  printf("(POS=%d,COS=%d,SCOS=%d,CC=%d,CT=%d,flags=%d)\n",
	 anthy_wtype_get_pos(w),
	 anthy_wtype_get_cos(w),
	 anthy_wtype_get_scos(w),
	 anthy_wtype_get_cc(w),
	 anthy_wtype_get_ct(w),
	 anthy_wtype_get_wf(w));
}
