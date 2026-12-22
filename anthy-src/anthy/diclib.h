#ifndef __diclib_h_included__
#define __diclib_h_included__

#include <stdint.h>

/* 全体の初期化、解放 */
int anthy_init_diclib(void);
void anthy_quit_diclib(void);

void* anthy_file_dic_get_section(const char* section_name);

/*
  utility
  gas17: 1変換で約46,500回呼ばれるためインライン化。
  辞書はビッグエンディアン形式なので、ビッグエンディアン
  (m68k)では恒等変換、リトルエンディアンではバイトスワップ。
 */
static inline uint32_t anthy_dic_ntohl(uint32_t a)
{
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
  return a;
#else
  return __builtin_bswap32(a);
#endif
}
static inline uint32_t anthy_dic_htonl(uint32_t a)
{
  return anthy_dic_ntohl(a);
}


#endif
