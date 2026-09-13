# Open Watcom v2 — 直せなかった不具合と制約

[ccw_bugfix_jp.md](ccw_bugfix_jp.md) が「直したもの」の記録なのに対して、こちらは
**直せなかった／直していないもの**の一覧です。使うときに踏みやすい順ではなく、
分野ごとに並べています。

- 対象ソースは Open Watcom v2 の master の
  `39349919cd52aa0fb37b896c79b1331f1dc00b7e`（2026-08-31）と、
  それに [ccw_bugfix_jp.md](ccw_bugfix_jp.md) の修正を当てたビルドです。
- 以下の症状・エラー番号・実測値は、すべて次の構成で採ったものです。
  ほかの構成では違う結果になることがあります。

  | 項目 | 値 |
  | --- | --- |
  | ホスト | Windows 10 x64（`binnt64` の 64bit 版ツールを使用） |
  | ターゲット | 32bit x86 / Win32 (`-bt=nt`) |
  | コンパイラ | `wcc386`（C） / `wpp386`（C++） |
  | リンカ | `wlink option quiet system nt` |
  | 共通オプション | `-zq -bt=nt`。ほかに要るものは各項目に明記 |
  | 比較対象 | 上の修正を当てていない同ソースのビルド（2026-08-31 ビルド） |

- 扱うのは**コンパイラ・コード生成・C ランタイム・ツール**の話だけです。
  付属の C++ 標準ライブラリについては未完成状態なため触れません。
- 各項目には、分かっている範囲で**回避策**を書いています。
- 各項目の見出しの直後に **確度** を置きました。意味は次の 2 つだけです。

  | 表示 | 意味 |
  | --- | --- |
  | **確度**: 最小形で再現 | 本文に載せたコードを上の構成でそのままビルドすると必ず出ます |
  | **確度**: 最小形が作れていない | 実際のコードで遭遇したものの、切り詰めると消えてしまい、原因も再現条件も特定できていません。症状の見え方の参考としてだけ読んでください |

なぜ直さなかったかは項目によっていろいろで、おおむね次のどれかです。

- 手に負えなかった（コンパイラ内部の型表現やオーバーロード解決の作りに
  踏み込む必要があり、局所修正では届かない）
- 最小形が作れず、直したかどうかを確かめる手段がない
- 言語仕様の話であって不具合ではない（C++03 相当なので機能が無い、など）
- 直すと既存のコードやバイナリとの互換性を壊す（errno の番号など）

---

## 目次

### 今回の修正で残した部分

- [`-fpc` での関係演算子とゼロの比較](#-fpc-での関係演算子とゼロの比較)
- [placement new のコンストラクタが投げたときに placement delete が呼ばれない](#placement-new-のコンストラクタが投げたときに-placement-delete-が呼ばれない)
- [クラステンプレートの中の friend テンプレート](#クラステンプレートの中の-friend-テンプレート)
- [`-j` でビルドしたプログラムから見た `localeconv()`](#-j-でビルドしたプログラムから見た-localeconv)

### C++ — テンプレートとオーバーロード解決

- [要素数付き配列型 `T[N]` がテンプレートにマッチしない](#要素数付き配列型-tn-がテンプレートにマッチしない)
- [オーバーロードの順位付けが全般に弱い](#オーバーロードの順位付けが全般に弱い)
- [同じクラステンプレートの別特殊化への変換演算子が消える](#同じクラステンプレートの別特殊化への変換演算子が消える)
- [クラステンプレートのメンバテンプレートをクラス外に定義できない](#クラステンプレートのメンバテンプレートをクラス外に定義できない)
- [依存名の解決に残っている穴](#依存名の解決に残っている穴)
- [候補を見るだけでテンプレートが実体化され、失敗するとそこでエラーになる](#候補を見るだけでテンプレートが実体化され失敗するとそこでエラーになる)
- [コピー初期化のときにアクセス検査が行われない](#コピー初期化のときにアクセス検査が行われない)
- [`.template` 曖昧解消子が使えない](#template-曖昧解消子が使えない)

### C++ — 例外まわりで未確認のもの

- [inline 関数の中から throw するとクラッシュする（構成依存）](#inline-関数の中から-throw-するとクラッシュする構成依存)
- [先頭の無名パラメータがオーバーロード解決を壊す（構成依存）](#先頭の無名パラメータがオーバーロード解決を壊す構成依存)
- [テンプレートコンストラクタに既定引数を足すと値が壊れる（構成依存）](#テンプレートコンストラクタに既定引数を足すと値が壊れる構成依存)

### C++ — その他

- [テンプレートの static メンバがライブラリと exe で別実体になった（未確認）](#テンプレートの-static-メンバがライブラリと-exe-で別実体になった未確認)
- [グローバル初期化子からテンプレートの static メンバを参照できない](#グローバル初期化子からテンプレートの-static-メンバを参照できない)
- [ワイド文字列リテラルが 2 バイト境界に置かれないことがある](#ワイド文字列リテラルが-2-バイト境界に置かれないことがある)
- [`near` / `far` / `huge` が今も予約語](#near--far--huge-が今も予約語)
- [`<stdlib.h>` が `__min` / `__max` / `min` / `max` をマクロにする](#stdlibh-が-__min--__max--min--max-をマクロにする)

### C ライブラリ

- [ワイド書式の `%s` `%c` `%[...]` がナローとの変換をしない](#ワイド書式の-s-c--がナローとの変換をしない)
- [`memset_s` の実体が無い](#memset_s-の実体が無い)
- [errno の番号が POSIX / MSVC と全く違う](#errno-の番号が-posix--msvc-と全く違う)
- [ロケール機構は事実上の飾り](#ロケール機構は事実上の飾り)
- [`sqrt(-1.0)` が 0.0 を返す](#sqrt-10-が-00-を返す)

### ヘッダ・ツール

- [`<complex.h>` は張りぼて](#complexh-は張りぼて)
- [`<stdlib.h>` などが `errno` マクロだけを定義する](#stdlibh-などが-errno-マクロだけを定義する)
- [`wcl386` が同じコマンドラインの `.obj` を落とす（再現条件不明）](#wcl386-が同じコマンドラインの-obj-を落とす再現条件不明)
- [強制 include の下で `<windows.h>` を通すとハングすることがある](#強制-include-の下で-windowsh-を通すとハングすることがある)

### 言語仕様上の制約（バグではないもの）

- [C++03 相当で、無い機能](#c03-相当で無い機能)
- [`__declspec(selectany)` が無い](#__declspecselectany-が無い)
- [`__cplusplus` が 1](#__cplusplus-が-1)
- [型特性 intrinsic と `_Generic` が無い](#型特性-intrinsic-と-_generic-が無い)
- [`__builtin_LINE` / `__builtin_FILE` が無い](#__builtin_line--__builtin_file-が無い)
- [`obj.method(f())` の評価順](#objmethodf-の評価順)

---

## 今回の修正で残した部分

### `-fpc` での関係演算子とゼロの比較

**確度**: 最小形で再現

[ccw_bugfix_jp.md の 007](ccw_bugfix_jp.md#007-8087-なし--fpc-でのゼロ比較が符号ビットを見てしまう)
で直したのは `==` と `!=` だけです。`<` `<=` `>` `>=` と定数 0 との比較は
従来のまま 1 回の整数比較で、次の値で誤答します。

- 負のゼロ（`-0.0 < 0.0` が真になる、など）
- `double` の非常に小さい非正規化数（上位 32bit がすべて 0 のもの）

```c
/* wcc386 -zq -bt=nt -fpc */
volatile double nz = -0.0;
double d;  unsigned char sub[8] = { 1,0,0,0, 0,0,0,0 };  memcpy( &d, sub, 8 );

nz <  0.0   /* 1 が返る（正しくは 0） */
nz >= 0.0   /* 0 が返る（正しくは 1） */
d  >  0.0   /* 0 が返る（正しくは 1） */
```

関係演算子まで含めて一般化した修正も試しましたが、`-ox -fpc` の組み合わせで
コードジェネレータ自体が落ちるようになったため取り下げました。

**回避策**: `-fpc` でこれらの値を扱うなら、比較ではなくビットパターンを見る。
あるいは `-fpi` 系（既定）を使う。

### placement new のコンストラクタが投げたときに placement delete が呼ばれない

**確度**: 最小形で再現

[ccw_bugfix_jp.md の 030](ccw_bugfix_jp.md#030-配置形式の-operator-delete-が宣言できない)
で、配置形式の `operator delete` を**宣言できる**ようにしました。しかし、
配置形式の `new` 式のコンストラクタが例外を投げたときに、対応する placement delete を
コンパイラが自動で呼ぶ処理は入っていません。

```cpp
/* wpp386 -zq -bt=nt -xs */
#include <stdio.h>
#include <stddef.h>

struct my_nothrow_t { };
static const my_nothrow_t my_nothrow = my_nothrow_t();
static int placement_delete_calls = 0;

void *operator new( size_t n, const my_nothrow_t & ) throw();
void  operator delete( void *, const my_nothrow_t & ) throw();
void *operator new( size_t n, const my_nothrow_t & ) throw() { return operator new( n ); }
void  operator delete( void *p, const my_nothrow_t & ) throw()
{ ++placement_delete_calls; operator delete( p ); }

struct T { T() { throw 1; } };

int main()
{
    try { new (my_nothrow) T; } catch( int ) { printf( "caught\n" ); }
    printf( "placement delete calls = %d\n", placement_delete_calls );  /* 0 が出る */
    return 0;
}
```

漏れたぶんを**後から明示的に解放することはできません**。`new (my_nothrow) T` が
例外で終わると、placement `operator new` が返したポインタは式の値として取り出せず、
呼び出し側のどこにも残らないためです。030 で宣言できるようにしたのは
「`operator new` / `operator delete` を自分で対にして呼ぶ」書き方を通すためのもので、
`new` 式の後始末が効くようになったわけではありません。

なお、標準の `std::nothrow_t` を使う形はここでは試せません。付属の C++ 標準
ライブラリが未完成で、`<new>` を読んでも `std::nothrow` が見つからない
(E926) ためです。上のように自前の型を用意する必要があります。

**回避策**: 配置形式の `new` 式の対象に、コンストラクタが投げうるクラスを置かない。
必要なら `new` 式を使わず、確保と構築を分けて自分で後始末する。ポインタが手元に
残るので、この形なら解放できます。

```cpp
inline void *operator new( size_t, void *p ) throw() { return p; }  /* <new> が使えないので自前 */

void *raw = operator new( sizeof( T ), my_nothrow );
try {
    new (raw) T;
} catch( ... ) {
    operator delete( raw, my_nothrow );   /* ここは確かに呼ばれる */
    throw;
}
```

### クラステンプレートの中の friend テンプレート

**確度**: 最小形で再現

[ccw_bugfix_jp.md の 023](ccw_bugfix_jp.md#023-クラス内で定義した-friend-テンプレートが使えない)
で「普通のクラスの中で定義した friend テンプレート」は通るようになりましたが、
**クラステンプレート**の中に置いたものはまだコンパイルできません。実体化のときの
読み直しに、外側のクラスの束縛が渡っていないためです。

```cpp
template <class C> struct Box {
    C v;
    template <class U> friend Box<U> wrap( U x ) { Box<U> b; b.v = x; return b; }
};
int main() { Box<int> b = wrap( 3 ); return b.v; }
/* Error! E029: symbol 'U' has not been declared
   Note!  N634: template function instantiation for 'wrap' was in: ... */
```

外側の `C` に触れない friend テンプレート（`template <class U> friend U twice( U )` など）
なら通るので、外側のクラスの束縛が渡っていないことが原因と見ています。

**回避策**: クラス外のフリー関数テンプレートにする。

### `-j` でビルドしたプログラムから見た `localeconv()`

**確度**: 最小形で再現

[ccw_bugfix_jp.md の 034](ccw_bugfix_jp.md#034-c-ロケールの-lconv-が-char_max-にならない)
は「既定の構成（`char` が符号なし）でビルドしたプログラム」に合わせた修正です。
`-j` を付けて `char` を符号付きにしたプログラムからは、今度は以前と同じずれが
見えます。1 つのライブラリで両方を満たすことは原理的にできないので、
既定の側に寄せています。

実測値は次のとおりです。ライブラリが書き込むバイトはどちらも `0xff` で同じですが、
`char` の符号が違うので読み出した値と `CHAR_MAX` が食い違います。

| ビルド | `CHAR_MAX` | `lc->frac_digits` をそのまま読んだ値 | `(unsigned char)lc->frac_digits` |
| --- | --- | --- | --- |
| 既定（`char` は符号なし） | 255 | 255 | 255 |
| `-j`（`char` は符号付き） | 127 | **-1** | 255 |

**回避策**: `CHAR_MAX` とも `255` とも直接比べず、`unsigned char` に直してから
`UCHAR_MAX`（= 255）と比べる。この書き方なら `-j` の有無によらず成立します。

```c
#include <limits.h>
struct lconv *lc = localeconv();

if( (unsigned char)lc->frac_digits == UCHAR_MAX ) { /* 未設定 */ }
```

`-j` を付けたまま `lc->frac_digits == CHAR_MAX`（127 と比較）や
`lc->frac_digits == 255`（-1 と 255 の比較）と書くと、どちらも一致しません。
あるいは `lconv` の未設定メンバに頼らない。

---

## C++ — テンプレートとオーバーロード解決

### 要素数付き配列型 `T[N]` がテンプレートにマッチしない

**確度**: 最小形で再現

**症状**
`T[N]` の形（要素数のある配列型）が、部分特殊化にも引数推論にも引っかかりません。

部分特殊化の側は、コンパイル自体は通るのに主テンプレートが選ばれます。

```cpp
#include <stdio.h>
template <class T>         struct X       { enum { v = 0 }; };   /* 主テンプレートは 1 引数 */
template <class T, int N>  struct X<T[N]> { enum { v = 1 }; };
template <class T>         struct Y       { enum { v = 0 }; };
template <class T>         struct Y<T[]>  { enum { v = 1 }; };

int main() {
    printf( "%d\n", (int)X<char[4]>::v );   /* 0 が出る（正しくは 1） */
    printf( "%d\n", (int)Y<char[]>::v );    /* 1 が出る（こちらは正しい） */
    return 0;
}
```

引数推論の側は、呼び出したところでエラーになります。

```cpp
template <class T, unsigned N> T *first( T (&a)[N] ) { return a; }
int main() { char buf[4]; return *first( buf ); }
/* Error! E189: overloaded function cannot be selected for arguments used in call
   Note!  N652: rejected function template: ?1 * first( ?1 (& )[1]) */
```

このとおり、要素数**なし**の `T[]` はマッチしますが、`char[4]` と `char[]` は
別の型なので代わりにはなりません。

**影響**
配列の要素数をテンプレートで受け取る書き方が一通り使えません。
「ポインタを取るオーバーロードで配列だけ捕まえる」書き方も、後述の順位付けの
弱さのために曖昧になります。

**直せていない理由**
コンパイラ内部の型表現に「要素数付き配列」をテンプレート照合の対象として
持たせるところから必要で、局所的な修正では届きませんでした。

**回避策**: 要素数をテンプレートで受け取らず、別の引数として渡す。

### オーバーロードの順位付けが全般に弱い

規格なら順位が付くはずの候補を「曖昧」(E227 / E293 / E904) と診断する傾向が
あります。[ccw_bugfix_jp.md](ccw_bugfix_jp.md) の 019（cv 修飾）・021（右辺の名前空間）・
031（既定引数とテンプレート）は個別に直せましたが、次のものは残っています。
これらは別々の仕組みなので、症状ごとに分けて書きます。

#### (a) 関数テンプレートどうしの部分順序付け

**確度**: 最小形で再現

より特殊な関数テンプレートが汎用の関数テンプレートに勝てず、曖昧になります。

```cpp
template <class T> int f( T )   { return 1; }   /* 汎用 */
template <class T> int f( T * ) { return 2; }   /* より特殊。規格ではこちらが選ばれる */
int main() { int i = 0; return f( &i ); }
/* Error! E227: overloaded function is ambiguous for arguments used in call
   Note!  N650: ambiguous function template: int f( int * )
   Note!  N650: ambiguous function template: int f( int * ) */
```

**回避策**: 順序付けに頼らず、引数の型で区別できる別名の関数に分ける。
どうしても同名にしたいなら、実装をヘルパのクラステンプレートに移し、
その明示的特殊化で振り分ける（下の (c) と同じ形）。

```cpp
template <class T> struct FImpl        { static int go( T )   { return 1; } };
template <class T> struct FImpl<T *>   { static int go( T * ) { return 2; } };
template <class T> int f( T x ) { return FImpl<T>::go( x ); }
```

#### (b) 通常の関数と関数テンプレートの順位

**確度**: 最小形が作れていない

ある型専用に書いた**通常の関数**が、同名の汎用の関数テンプレートと曖昧になる
ことがあります（規格では、変換の順位が同じなら通常の関数が勝ちます）。
実際のコードで E227 として遭遇しましたが、切り詰めると再現しません。
031 で直したのは同じ場所の別ケースなので、残りがどこまでかを絞り込めていません。

**回避策**: ある型専用のオーバーロードを汎用版と同名で並べない。

#### (c) クラステンプレートの部分特殊化

**確度**: 最小形が作れていない

再帰的なメタ関数の基底ケースを部分特殊化で書くと、E904
(`partial template specialization for '...' ambiguous`) になることがあります。
実際のコードで遭遇しましたが、最小形では出せていません。

**回避策**: 同じ主テンプレートに対する部分特殊化を 2 つ以上並べない。分岐は
「タグを 1 つの非型引数にまとめ、その**明示的**特殊化で振り分ける」形に平らにする。
C++03 には `if constexpr` が無いので、判定は次のようにクラステンプレートの
明示的特殊化で書きます。

```cpp
/* 部分特殊化を並べる代わりに、真偽値ひとつで明示的特殊化する */
template <bool B> struct Branch;
template <> struct Branch<true>  { template <class T> static int go( T ) { return 1; } };
template <> struct Branch<false> { template <class T> static int go( T ) { return 0; } };

template <class T> struct IsPtr      { enum { value = false }; };
template <class T> struct IsPtr<T *> { enum { value = true  }; };   /* 部分特殊化は 1 つだけ */

template <class T> int g( T x ) { return Branch< IsPtr<T>::value >::go( x ); }
```

#### (d) ユーザ定義の変換演算子による振り分け

**確度**: 最小形が作れていない

変換演算子を通した候補どうしに順位が付かず E227 になることがあります。
これも実際のコードでのみ遭遇しています。

**回避策**: 変換演算子を通した暗黙変換で候補を振り分けない。明示的な変換関数を
呼んでから渡す。

#### 直せていない理由（(a)〜(d) 共通）

順位付けの仕組みそのものの作りに関わり、1 か所を直すと別のところが曖昧に
なる、という形で切り分けができませんでした。

### 同じクラステンプレートの別特殊化への変換演算子が消える

**確度**: 最小形で再現

**症状**
`X<A,B>` の中に書いた `operator X<A2,B2>()` が、「自分自身への変換」と
みなされて捨てられます。

```cpp
template <class A, class B> struct X {
    template <class C, class D> operator X<C,D>() const { return X<C,D>(); }
};
int main() { X<int,char> a; X<char,int> b = a; return 0; }
/* Error! E400: cannot convert right expression for initialization
   Note!  N630: source conversion type is 'X<int,char> (lvalue)'
   Note!  N631: target conversion type is 'X<char,int>' */
```

- メンバテンプレートの形 … 黙って存在しない扱いになり、使うと E400。
  明示的に `r.operator X<C,D>()` と書いても E375。
- 非テンプレートの形 … W446「自分のクラスまたは基底クラスへの変換はできない」
  という警告が出て、正体が分かります。

変換先が**別の**クラステンプレートなら正常なので、「同じテンプレートの別の
特殊化」を別の型と見なせていないのが原因です。

**回避策**: 変換演算子ではなく変換コンストラクタを使う。ただしユーザ宣言の
コンストラクタを持つと集成体でなくなるので（`X x = {a, b};` が書けなくなる）、
どちらを取るかの選択になります。

### クラステンプレートのメンバテンプレートをクラス外に定義できない

**確度**: 最小形で再現

**症状**
テンプレート仮引数リストが 2 段になる定義そのものが構文エラーになります。

```cpp
template<class T> struct Foo { template<class U> void test( U & ); };

template<class T>
template<class U>            /* Error! E121: syntax error */
void Foo<T>::test( U &u ) {}
```

周りは動くので気づきにくい形です。

| 形 | 可否 |
| --- | --- |
| メンバテンプレートをクラステンプレートの**中**で定義 | 通る |
| クラステンプレートの非テンプレートメンバをクラス外定義 | 通る |
| **普通のクラス**のメンバテンプレートをクラス外定義 | 通る |
| クラステンプレートのメンバテンプレートをクラス外定義 | **E121** |

static メンバテンプレートとコンストラクタテンプレートも同じです。
この構文は標準 C++ には存在します。無いのは **Watcom の構文解析器の文法定義**の側で、
2 段のテンプレート仮引数リストを受ける規則がありません。コンパイラの中には
「テンプレートは入れ子にできない」という診断まで用意されているのですが、
そこへ到達する前に構文解析が失敗します。

**回避策**: メンバテンプレートはクラステンプレートの**中**で定義する。

### 依存名の解決に残っている穴

[ccw_bugfix_jp.md](ccw_bugfix_jp.md) の 015（デフォルト引数の `typename`）と
018（未確定の値を含む引数）は直せましたが、次の 2 つが残っています。
性質が違うので分けて書きます。

#### (a) 入れ子の依存 typedef が型として扱われない

**確度**: 最小形が作れていない

`typedef typename helper<typename strip<T>::type>::type U;` のように、依存型を
別のテンプレートに食わせてまた型を取る形が E157
(`left expression must be integral`) になった例がありました。中間の typedef に
分けても消えませんでした。ただし、この形をそのまま切り出した次のコードは
現在のビルドでは通ってしまい、実コードで出た条件を絞り込めていません。

```cpp
template <class T> struct strip     { typedef T type; };
template <class T> struct strip<T&> { typedef T type; };
template <class T> struct helper    { typedef T *type; };
template <class T> struct User {
    typedef typename helper<typename strip<T>::type>::type U;   /* ここは通る */
    U p;
};
```

**回避策**: 依存名の入れ子を浅くする（`typedef typename strip<T>::type S;` を
先に置き、`typename helper<S>::type` と 1 段ずつ書く）。上記のとおり中間の
typedef で消えなかった例もあるので、効く保証はありません。

#### (b) 関数テンプレートの戻り値型の中で非型メンバを読めない

**確度**: 最小形で再現

戻り値型（および引数の型）の中に `X<T>::value` のような依存する非型メンバを
書くと E029 になります。

```cpp
template <int N>   struct Sel { typedef int type; };
template <class T> struct X   { enum { value = 3 }; };
template <class T> typename Sel<X<T>::value>::type g( T ) { return 1; }
int main() { return g( 1 ); }
/* Error! E029: symbol 'value' has not been declared
   Error! E189: overloaded function cannot be selected for arguments used in call */
```

同じ式を引数の既定値の型に書いても E029 になり、そのあとコンパイラが異常終了
することもあります。

**回避策**: 非型メンバの読み出しを関数テンプレートの外へ出し、クラステンプレートの
中に閉じ込める。次の形なら通ります（実測）。

```cpp
template <class T> struct GRet { typedef typename Sel<X<T>::value>::type type; };
template <class T> typename GRet<T>::type g( T ) { return 1; }
```

### 候補を見るだけでテンプレートが実体化され、失敗するとそこでエラーになる

**確度**: 最小形で再現

**症状**
オーバーロード候補を吟味する過程でテンプレートが実体化され、その実体化が
失敗するとその場でハードエラーになります。いわゆる SFINAE（置換に失敗した
候補が静かに脱落する）が効かない場面が多い、ということです。

置換失敗をどこに置いたかで結果が変わります。同じゲート
（`not_bool<bool>` に `type` を置かない）を使い、**必ず別の候補が生き残る**形にして
比べた実測は次のとおりです。

| ゲートの位置 | 生き残る候補があるとき | 候補がゼロになるとき |
| --- | --- | --- |
| パラメータの型 | 静かに脱落し、他の候補が選ばれる（規格どおり） | **コンパイラが異常終了する** |
| 戻り値型 | 脱落せず **E336 でコンパイルエラー** | E336 + E189 |

**(1) パラメータの型に置いた場合 — 静かに脱落する**

```cpp
#include <stdio.h>
template <class T> struct not_bool       { typedef T type; };
template <>        struct not_bool<bool> { };                   /* type が無い */

template <class T> int pick( T, typename not_bool<T>::type * = 0 ) { return 1; }
int pick( long ) { return 2; }        /* bool からは変換が要るので、順位は低い */

int main() {
    printf( "%d\n", pick( 5 ) );      /* 1 : テンプレートが選ばれる */
    printf( "%d\n", pick( true ) );   /* 2 : テンプレートが静かに脱落した結果 */
    return 0;
}
```

`pick( long )` は変換が要るぶん順位が低いので、テンプレートが候補として生きて
いれば必ずそちらが選ばれます。それでも 2 が出るので、置換失敗による脱落が
起きていると分かります。

ただし、この形で生き残る候補が 1 つも無くなると `wpp386` が異常終了します
（修正前のビルドでも同じ）。

```cpp
template <class T> struct not_bool       { typedef T type; };
template <>        struct not_bool<bool> { };
template <class T> int pick( T, typename not_bool<T>::type * = 0 ) { return 1; }
int main() { return pick( true ); }   /* Segmentation fault（診断が出ない） */
```

**(2) 戻り値型に置いた場合 — 脱落しない**

```cpp
#include <stdio.h>
template <class T> struct not_bool       { typedef T type; };
template <>        struct not_bool<bool> { };

template <class T> typename not_bool<T>::type gcd( T m, T n ) { return m < n ? m : n; }
int gcd( bool, bool ) { return 99; }   /* 完全一致で生き残るはずの候補 */

int main() { printf( "%d\n", gcd( true, false ) ); return 0; }
/* Error! E336: declaration specifiers are required to declare 'gcd' */
```

完全一致の `int gcd( bool, bool )` があるので、規格どおりなら 99 が出るはずです。
実際にはテンプレート側の置換失敗がその場でエラーになり、コンパイルが止まります。
つまり「候補ごと拒否してエラー」とは、**他の候補の有無に関わらず診断が出る**という
意味で、SFINAE としては使えません。逆に言えば「この型で呼んだらエラーにする」
という用途には確実に効きます。

**回避策**: 「置換に失敗した候補が静かに脱落する」ことを前提にした書き方は、
パラメータの型に置いたゲートに限り、かつ必ず生き残る候補を 1 つ用意した場合だけに
とどめる。戻り値型のゲートは使わない。

### コピー初期化のときにアクセス検査が行われない

**確度**: 最小形で再現

**症状**
コピーを禁止したいクラスは、コピーコンストラクタを private に「宣言だけして
定義しない」のが C++03 の定番です。うっかりコピーすればコンパイルエラーに
なる、という仕掛けです。

```cpp
class Holder {
    int *p_;
    Holder( Holder & );                  /* private: 宣言だけで定義しない */
    Holder &operator=( Holder & );
public:
    explicit Holder( int *p ) : p_( p ) {}
    ~Holder() { delete p_; }
    int get() const { return p_ ? *p_ : -1; }
};
```

ところが、次に試した 4 つの書き方のうち、**診断が出るのは直接初期化だけ**でした。
残る 3 つは素通りします（この 3 つ以外の形は試していません）。

```cpp
/* 上の Holder に続けて、そのままビルドできる形 */
void take( Holder v );

Holder make()
{
    Holder t( new int( 1 ) );
    return t;           /* 値返し       : 通ってしまう */
}

int main()
{
    Holder h( new int( 1 ) );

    Holder a( h );      /* 直接初期化   : 正しく E148 で止まる */
    Holder b = h;       /* コピー初期化 : 通ってしまう */
    take( h );          /* 値渡し       : 通ってしまう */
    return h.get();
}
```

素通りしたものは、コピーコンストラクタの**定義が無い**のでリンクで落ちます。

```
Error! E2028: Holder::Holder( Holder & ) is an undefined reference
```

実測（公式ビルド）では次のとおりでした。

| 書き方 | 結果 |
| --- | --- |
| `Holder a( h );`（直接初期化） | `E148: access to private member 'Holder::Holder' is not allowed` |
| `Holder b = h;`（コピー初期化） | 診断なし → リンクで E2028 |
| `return t;`（値返し） | 診断なし → リンクで E2028 |
| `take( h );`（値渡し） | 診断なし → リンクで E2028 |

**何が困るか**
コンパイル時に分かるはずの「ここでコピーしている」が、リンクまで分かりません。
しかもリンカのメッセージは「コピーコンストラクタが未定義だ」と言うだけで、
**どこでコピーしたのかは示しません**。コピー禁止のつもりの型が実は値で
受け渡しされていても、エラーが出る場所からは追えない、ということになります。

**回避策**: E2028 が出たら、その型を値で受け渡ししている箇所（`=` による
初期化・値返し・値渡し）を探す。`Holder a( h );` の形（直接初期化）に
書き換えれば、その場でコンパイルエラーとして出ます。

### `.template` 曖昧解消子が使えない

**確度**: 最小形で再現

**症状**
依存する名前に対する `obj.template f<int>()` が E929 になります。

```cpp
struct Obj { template <class T> T f() { return T(); } };
template <class U> int use( U &o ) { return o.template f<int>(); }
int main() { Obj o; return use( o ); }
/* Error! E929: syntax error: token 'template', but expected: 'id-expression' */
```

曖昧解消子を省いた `o.f<int>()` は Watcom では通りますが、その綴りは標準準拠の
コンパイラが拒否します。つまり、**同一のトークン列で Watcom と標準準拠処理系の
両方を満たすことはできません**。

**回避策**: 綴りを条件コンパイルで切り替える。ソースは 1 つで済みます。

```cpp
#ifdef __WATCOMC__
#define TPL_KW                  /* Watcom では書けない */
#else
#define TPL_KW template
#endif

template <class U> int use( U &o ) { return o.TPL_KW f<int>(); }
```

呼び出し側を非依存の型に固定できる場所まで追い出せるなら、そもそも `.template` が
不要になるので、そちらでも回避できます。ただしラッパー関数をテンプレートのまま
挟んでも、その中の `o` はやはり依存名なので効きません。

---

## C++ — 例外まわりで未確認のもの

[ccw_bugfix_jp.md の 025](ccw_bugfix_jp.md#025--xs-で配列とデストラクタが絡むとスタックが壊れる)
で、例外の状態表まわりの「配置しだいで落ちる」不具合の中核は直りました。
ただし次の 3 つは**最小形が作れておらず**、025 の修正で解消したのかどうかを
確かめられていません。実際のコードで似た症状に出会ったときの参考としてだけ
読んでください。

### inline 関数の中から throw するとクラッシュする（構成依存）

**確度**: 最小形が作れていない

**症状**
クラス外で `inline` として定義したコンストラクタが `throw` すると、投げた瞬間に
アクセス違反になります。`catch (...)` にも掛かりません（巻き戻しの前に壊れて
いるため）。同じ本体を非 inline にすると正常で、`main` から直接投げるのも正常
です。

025 と同じ一族と見ていますが、切り詰めると再現しなくなるため未確認です。

**回避策**: 投げる小さな関数は inline にしない（別の翻訳単位に置く）。
inline 関数に `std::exception` 派生の throw を新しく足して構成依存の壊れ方が
出たら、まず throw を非 inline のヘルパへ追い出してみる。

### 先頭の無名パラメータがオーバーロード解決を壊す（構成依存）

**確度**: 最小形が作れていない

**症状**
クラステンプレートのメンバで、「先頭が固定引数・残りが推論される関数
テンプレート」のオーバーロード集合を作ったとき、**先頭引数に名前が無い場合だけ**、
翻訳単位によって E189 になったり、通った上で実行時にクラッシュしたりします。

**回避策**: 先頭の固定引数には必ず名前を付ける（使わないなら `(void)h;` と
書いておく）。

### テンプレートコンストラクタに既定引数を足すと値が壊れる（構成依存）

**確度**: 最小形が作れていない

**症状**
コンストラクタテンプレートに置換失敗のゲート
（`typename gate<T>::type * = 0` のような既定引数）を足したところ、
**コンパイルは通るのに構築されたオブジェクトの値がゴミになる**という例が
ありました。型の検査は全部通るので「型は合っているのに数字だけ違う」という
見え方になります。別の構成では E189 になることもあります。

**回避策**: コンストラクタをテンプレート化しない構成に変える。ゲートを入れたら
値を実測して確かめる。

---

## C++ — その他

### テンプレートの static メンバがライブラリと exe で別実体になった（未確認）

**確度**: 最小形が作れていない

**症状（修正前に実際のコードで見たもの）**
クラステンプレートの static データメンバが、**あらかじめビルドした
ライブラリ (.lib) の中の翻訳単位と、exe 側の翻訳単位とで別のオブジェクト**に
なる、という症状に遭遇しました。「初回アクセスで通し番号を採る」型の id
オブジェクトで、登録側と参照側の番号がずれる形で表面化したものです。

**現在の状態**
[ccw_bugfix_jp.md の 029](ccw_bugfix_jp.md#029-クラステンプレートの静的メンバの初期化が-2-回走る)
で「初期化子が翻訳単位ごとに走る」問題を直したので、同じ症状の一部はこれで
説明が付きます。そのうえで、.lib を跨ぐ形を切り出して確かめたところ、
**修正後のビルドでも修正前のビルドでも正しく 1 つにまとまりました**。

```cpp
/* id.h : ライブラリ側と exe 側の両方が include する */
template <class T> struct Id {
    static int next;
    static int get() { return next++; }
};
template <class T> int Id<T>::next = 100;
```

ライブラリ側の翻訳単位で `Id<int>::get()` を呼び、`wlib` で .lib に固めてから
exe 側の翻訳単位で `Id<int>::get()` を呼ぶと、通し番号は 100 → 101 と続き、
`&Id<int>::next` の値も両側で一致しました。

つまり**現在も残る不具合として確認できてはいません**。最小形が作れていないので、
実コードで見た症状が 029 で消えたのか、別の経路が残っているのかは分かりません。

**回避策**: 念のため、ライブラリを跨いで共有する状態はテンプレートの static
メンバに置かない。

### グローバル初期化子からテンプレートの static メンバを参照できない

**確度**: 最小形が作れていない

**症状**
`static Sink &out = X<...>::member;` のような形が
`function templates can only name functions` になる構成があります。
最小形では再現していません。

**回避策**: 関数の中の static を返す関数にして、そこ越しに触る。

### ワイド文字列リテラルが 2 バイト境界に置かれないことがある

**確度**: 最小形が作れていない（リンク構成依存）

**症状**
`L"abc"` が**奇数アドレス**に置かれることがあり、それを指す `wchar_t*` が
アラインメント 2 を満たしません。リンク構成依存で、単独ビルドでは偶数、
フルビルドでは奇数、という実測があります。

x86 ではアクセス自体は動くので実害は限定的ですが、アラインメントを検査したり
仮定したりするコードは壊れます。

**回避策**: ワイドリテラルの中を指すポインタにアラインメントを仮定しない。

### `near` / `far` / `huge` が今も予約語

**確度**: 最小形で再現

DOS 期のメモリモデル修飾子がコンパイラの予約語のままです。include を 1 つも
しなくても、次の宣言は構文エラーになります（C も C++ も同じ）。

```cpp
bool near( double, double );      /* Error! E121: syntax error         (wpp386) */
int  near( double, double );      /* Error! E1009: Expecting ')' ...   (wcc386) */
```

**回避策**: 拡張を切る `-za` を付けると、これらは普通の識別子に戻ります（実測）。
上の 2 つとも `-za` を足せば通ります。ただし `-za` は `__declspec` や
`__int64` などの Watcom 拡張も同時に無効にするので、Win32 のヘッダを読む
翻訳単位では使えません。切り替えられないなら、これらの名前を避けます。

### `<stdlib.h>` が `__min` / `__max` / `min` / `max` をマクロにする

**確度**: 最小形で再現

こちらはコンパイラではなくヘッダの話です。include しなければ何も起きないので、
`near` などの予約語とは条件が違います。

```c
/* rel/h/stdlib.h（C++ では <cstdlib> 経由で __min / __max だけ） */
#ifndef __max
#define __max(a,b)  (((a) > (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a,b)  (((a) > (b)) ? (a) : (b))
#endif
/* __min / min も同じ形 */
```

`<stdlib.h>` を（直接／間接に）読んだあとは、これらの名前を関数やメンバとして
宣言・使用するとマクロ展開されて壊れます。

```c
#include <stdlib.h>
int __min( int, int );     /* Error! E1009 (C) / E121 (C++) : マクロ展開の結果 */
```

どれが定義されるかは言語モードで違います（実測）。

| 名前 | C 既定 | C `-za` | C++ 既定 | C++ `-za` |
| --- | --- | --- | --- | --- |
| `min` / `max` | 定義される | されない | されない | されない |
| `__min` / `__max` | 定義される | されない | 定義される | されない |

とくに C で `<stdlib.h>` を読むと、修飾なしの `min` / `max` まで来ます。

**回避策**: `<stdlib.h>` を読んだあとで `#undef min` / `#undef max` /
`#undef __min` / `#undef __max` する（実測で通ります）。呼び出し側だけなら
`(min)( a, b )` のように括弧で囲んでもマクロ展開を止められます。

---

## C ライブラリ

### ワイド書式の `%s` `%c` `%[...]` がナローとの変換をしない

**確度**: 最小形で再現

**症状**
C99 は「ワイド書式にナロー引数、ナロー書式にワイド引数」の双方向の変換を
定めていますが、記憶単位をそのままコピーしています。

```c
wchar_t w[8];  char n[8];

swprintf( w, 8, L"%s", "bc" );          /* w[0] == 0x6362, w[1] == 0x0000 */
swscanf( L"abcdefgh", L"%5s", n );      /* n = 61 00 62 00 63 00 64 00    */
sprintf( n, "%ls", L"bc" );             /* こちらは "bc" で正しい          */
```

`sprintf` の `%ls`（ワイド → ナローの向き）**だけは正常**なので、そこだけ
試すと見逃します。

なお、狭い側の穴（`%a` / 16 進浮動小数点数 / `%l[...]`）は
[ccw_bugfix_jp.md の 035](ccw_bugfix_jp.md#035-scanf-が-16-進浮動小数点数とワイド走査集合を読めない)
で直っています。残っているのはこの「変換の向き」の話だけです。

**直していない理由**
MSVC が同じ動作をするので、これは互換性を意図した設計判断と見られます。
直すと、この動作に合わせて書かれた既存のコードが壊れます。

**回避策**: ワイド書式にナロー引数を渡さない（逆も）。ナローで整形してから、
**変換は書式関数ではなく `mbsrtowcs` / `mbrtowc` に任せる**。これらは
[ccw_bugfix_jp.md の 032・033](ccw_bugfix_jp.md) で直してあり、マルチバイト文字も
正しく変換します。

```c
char buf[64];  wchar_t wbuf[64];  const char *p;  mbstate_t st;

sprintf( buf, "%s %d", name, n );          /* 整形はナロー側で */
p = buf;
memset( &st, 0, sizeof st );
mbsrtowcs( wbuf, &p, 64, &st );            /* 変換はこちらで   */
```

`(wchar_t)buf[i]` のように 1 バイトずつキャストする書き方は、ASCII の範囲でしか
正しくありません。マルチバイト文字を含む可能性があるなら使わないでください。

### `memset_s` の実体が無い

**確度**: 最小形で再現

**症状**
`__STDC_LIB_EXT1__` が 200509L で定義される（＝ Annex K を名乗っている）のに、
`memset_s` だけは `<string.h>` に宣言が無く、CRT にも実体がありません。
`<string.h>` の Annex K ブロックには `memcpy_s` / `memmove_s` / `strcpy_s` などは
並んでいて、これらは実際にリンクできます。抜けているのは `memset_s` です。

```c
#define __STDC_WANT_LIB_EXT1__ 1
#include <string.h>
int main( void ) { char b[8]; memset_s( b, sizeof b, 0, sizeof b ); return 0; }
```

- **C (`wcc386`、既定 / `-za99` とも)**: 宣言が無いので暗黙宣言になり、
  `Warning! W131: No prototype found for function 'memset_s'` が出ます。
  コンパイルはそこで止まらず、リンクで
  `Error! E2028: memset_s_ is an undefined reference` になります。
- **C++ (`wpp386`)**: 暗黙宣言が無いので、その場で
  `Error! E029: symbol 'memset_s' has not been declared` になります。

つまり E2028 まで進むのは C のときだけで、暗黙宣言が許された結果です。

**回避策**: 自分で書く。ただし「最適化で消されない」という Annex K の保証は
自前実装では得にくいので、`volatile` 経由で書く必要があります。

なお `<string.h>` の Annex K ブロックは、include の前に
`__STDC_WANT_LIB_EXT1__` を 1 に定義しないと有効になりません
（これは規格どおりの動作です）。

### errno の番号が POSIX / MSVC と全く違う

**確度**: 最小形で再現

**症状**
`ENOENT` が **1**、`EPERM` が **28**、`EINVAL` が **9**、`EACCES` が **6**
といった具合に、番号が他の処理系と一致しません。`EILSEQ` (40) までしか無く、
`EADDRINUSE` や `ETIMEDOUT` などは存在しません。

**直していない理由**
番号は ABI そのもので、変えると既存のバイナリ・ライブラリと食い違います。

実測値（`-bt=nt`）: `ENOENT=1`、`EPERM=28`、`EINVAL=9`、`EACCES=6`、
`EILSEQ=40`。`ETIMEDOUT` は未定義です。

**回避策**: 番号をソースに直書きせず、必ず `E*` マクロを使う。

**無い定数を自分で `#define` する場合の注意**: それは
「**コンパイルを通すためだけ**の措置」であって、動作上の代替にはなりません。

- CRT も OS API も、その値を `errno` に設定するようにはなりません。
  `errno` を読んで自分の定数と比較しても、決して一致しません。
- `strerror` / `perror` もその値を知らないので、意味のある文字列を返しません。

したがって、番号の出所と変換の位置を自分で決める必要があります。Win32 の
エラーを扱うなら、値は `GetLastError()` から取り、`errno` とは別の変数で持ち回り、
API 呼び出しの直後（＝出所が分かっている場所）で自前の対応表を通して分類する、
という形にします。`errno` に自分の値を書き戻すのは、CRT が同じ `errno` を
上書きするので避けてください。

### ロケール機構は事実上の飾り

**確度**: 最小形で再現

`setlocale` は `"C"` と `""` しか受け付けず、CRT の内部
（`ctype`、`printf`、`strftime`）は誰もロケール設定を参照しません。

```c
setlocale( LC_ALL, "C" )       /* -> "C"          */
setlocale( LC_ALL, "" )        /* -> ""（空文字列） */
setlocale( LC_ALL, "ja_JP" )   /* -> NULL         */
```

**回避策**: ロケール依存の書式化・文字分類を当てにしない。

### `sqrt(-1.0)` が 0.0 を返す

**確度**: 最小形で再現

[ccw_bugfix_jp.md の 040](ccw_bugfix_jp.md#040-数学関数のエラーが-errno-に出ない)
で `errno` には `EDOM` が入るようになりましたが、**戻り値そのものは 0.0 の
まま**です（NaN ですらありません）。実測では `sqrt(-1.0)` が `0`、`errno` が
`13`（= この処理系の `EDOM`）になります。定義域外での戻り値は処理系定義なので
規格違反ではなく、変えると既存の動作を変えてしまうため触っていません。

**回避策**: 戻り値ではなく `errno` を見る。あるいは呼ぶ前に引数を検査する。

---

## ヘッダ・ツール

### `<complex.h>` は張りぼて

**確度**: 最小形で再現

ヘッダは 400 行以上ありますが、実際に使えるのは型の宣言までです。
`-za99`（C99 モード）が要ります。付けないと
`Error! E1091: complex.h is for use with C++ or C99` で止まります。

`-za99` を付けたときの実測は次のとおりです。

| 書いたもの | 結果 |
| --- | --- |
| `double _Complex z;` / `z = 1.0;` / `z = z + z;` | 通る |
| `I`（虚数単位） | `Error! E1060: Invalid type` |
| `creal( z )` / `cabs( z )` などの呼び出し | **`wcc386` が異常終了する**（修正前のビルドでも同じ） |

`I` が通らないのは、`<complex.h>` が `#define I _Imaginary_I` としており、その
`_Imaginary` 型がコンパイラに無いためです。`creal` / `cabs` などは CRT
(`clib3r.lib`) にも実体がありません。

[ccw_bugfix_jp.md の 008](ccw_bugfix_jp.md#008-fenvh-が-c-の既定モードで空になる)
で `<fenv.h>` は使えるようにしましたが、`<complex.h>` の方は `_Imaginary` を
足すところと、コンパイラの異常終了を直すところの両方が要るので手を付けて
いません。

**回避策**: 複素数は実部・虚部の構造体を自分で用意する。

### `<stdlib.h>` などが `errno` マクロだけを定義する

**確度**: 最小形で再現

**症状**
`errno` がマクロとして定義済みでも `<errno.h>` が読まれたことにはならず、
`EDOM` 〜 `EILSEQ` の定数は来ていません。

```c
#include <stdlib.h>
#ifndef errno
#include <errno.h>       /* 通らないので、EDOM などが未定義のまま */
#endif
int main( void ) { return EDOM; }
/* Error! E1011: Symbol 'EDOM' has not been declared */
```

**回避策**: 「`errno` が定義済みなら `<errno.h>` は読まれている」という前提を
置かない。必要なら常に `<errno.h>` を include する。

### `wcl386` が同じコマンドラインの `.obj` を落とす（再現条件不明）

**確度**: 最小形が作れていない

**症状（実際のビルドで見たもの）**
`wcl386 a.cpp b.obj` の形で、`b.obj` の中のシンボルが未定義のままリンクエラーに
なることがありました。

**確かめた範囲**
上の構成（Windows 10 x64 ホスト、`-bt=nt -l=nt`）で、`b.cpp` から作った `b.obj`
の中の関数を `a.cpp` から呼ぶ最小形を作り、次の 4 通りを試したところ、
**いずれも正しくリンクされて実行できました**。

| コマンドライン | 結果 |
| --- | --- |
| `wcl386 a.cpp b.obj -bt=nt -l=nt` | 通る |
| `wcl386 b.obj a.cpp -bt=nt -l=nt`（順序を入替） | 通る |
| `wcl386 a.cpp b.obj -bt=nt -l=nt -fe=t.exe` | 通る |
| `wcl386 a.cpp sub/b.obj -bt=nt -l=nt -fe=t.exe`（別ディレクトリ） | 通る |

つまり、どのオプションの組み合わせで落ちるのかを特定できていません。実コードで
遭遇したときのコマンドラインを残していないため、再現条件は不明のままです。

**回避策**: `-c` でコンパイルとリンクを 2 段階に分け、`.obj` は `wlink` に直接
渡す。この形なら `wcl386` のコマンドライン解釈が入りません。

### 強制 include の下で `<windows.h>` を通すとハングすることがある

**確度**: 最小形が作れていない

**症状**
`-fi=` による強制 include を使った状態で `<windows.h>` を処理させると、
プリプロセッサが停止することがあります。エラーではなく停止なので、
自動テストには混ぜられません。再現条件は絞り込めていません。

**回避策**: `-fi=` と `<windows.h>` を組み合わせない。Win32 API を自前で
宣言して回避する場合は、
[ccw_bugfix_jp.md の 017](ccw_bugfix_jp.md#017-extern-c-関数の再宣言が-リンケージ違い-で弾かれる)
の話（戻り値が関数ポインタの API）に注意してください。

---

## 言語仕様上の制約（バグではないもの）

不具合ではなく「無い」ものです。直す対象にしていないので確度の表示は付けて
いませんが、この節の記述はすべて冒頭の構成で実際に確かめたものです。

### C++03 相当で、無い機能

| 無いもの | 代わりにできること |
| --- | --- |
| 可変長テンプレート | 0〜N の固定引数個数をマクロで展開する |
| 右辺値参照 | 無し |
| ラムダ | 関数オブジェクトに展開する |
| `enum class` | 無し。`struct` に入れ子の `enum` で代用する |
| `auto` / `constexpr` / `decltype` | 無し |
| 参照の collapsing | 無し |
| 完全な SFINAE | 上記「候補を見るだけで…」を参照 |

### `__declspec(selectany)` が無い

これは C++03 の言語機能ではなく、MSVC の処理系拡張です（上の表とは別の話なので
分けました）。Watcom には無く、書くと
`Error! E722: __declspec( 'selectany' ) is not supported` になります。

MSVC で `selectany` を使うのは、ヘッダに置いた名前空間スコープの定義を
「複数の翻訳単位から見えて、実体は 1 つ」にするためです。C++03 の範囲でこれを
そのまま置き換えるものはないので、**何を守りたいのかで書き方が変わります**。

| 守りたいもの | 書き方 |
| --- | --- |
| リンクが通ること（実体の数は問わない） | ヘッダに `static const`。翻訳単位ごとに別の実体ができます |
| 実体が 1 つで、アドレスも全翻訳単位で同じ | 関数内の `static` を返す `inline` 関数にする |
| 書き換え可能な状態の共有 | 同上（`inline` 関数 + 関数内 `static`） |

`static const` は内部リンケージなので、翻訳単位ごとの複製はむしろ確定します。
アドレスの同一性や状態の共有が要るなら使えません。その場合は次の形にします
（実測で、別々の翻訳単位から呼んでもアドレスが一致します）。

```cpp
/* k.h */
struct Big { int v; };
inline const Big &k() { static const Big b = { 5 }; return b; }
```

### `__cplusplus` が 1

規格は C++98 でも 199711L 以上と定めていますが、この処理系は **1** を返します
（ISO 標準化前の慣習値です）。`#if __cplusplus >= 199711L` のようなゲートも
偽になります。

### 型特性 intrinsic と `_Generic` が無い

`__is_enum` `__is_class` `__is_union` `__is_empty` `__is_polymorphic`
`__is_base_of` `__underlying_type` はすべて構文エラーになります。

C11 の `_Generic` も使えません。これは「C99 モードで試したから」ではありません。
`wcc386` の `-zastd=` は `c89` / `c99` のほかに `c11` / `c17` / `c23` も受け付ける
（`bld/cc/c/coptions.c` の `checkSTD`）ので、C11 を指定したうえで試せます。

```c
int main( void ) { int x = 0; return _Generic( x, int: 1, default: 0 ); }
```

これを `-zastd=c11` で通しても、`_Generic` は予約語として扱われず、ただの
関数呼び出しとして解析されます。

```
Warning! W131: No prototype found for function '_Generic'
Error!   E1063: Missing operand
Error!   E1009: Expecting ')' but found 'int'
```

既定（拡張あり）でも `-za99` でも同じ結果でした。つまり、**モードの選択の問題では
なく、構文自体が実装されていません**。

型を調べる手がかりとして、この処理系の性質を 2 つ挙げておきます。

- 空基底最適化は効きます（空のクラスを基底に持たせてもサイズが増えません）。
- enum は値が収まる**最小のサイズ**になります（`enum { A = 1 }` は 1 バイト）。
  昇格先の型から素性を測る書き方は使えません。

### `__builtin_LINE` / `__builtin_FILE` が無い

呼び出し位置の自動捕捉ができません。

**回避策**: `__LINE__` / `__FILE__` をマクロで明示的に渡す。

### `obj.method(f())` の評価順

C++03 では、呼ばれるオブジェクトと引数のどちらを先に評価するかは未規定です。
Watcom は**引数を先に**評価し、オブジェクト側の式はそのあとで評価します。

```cpp
#include <stdio.h>
struct Obj { int m( int ) { return 0; } };
Obj o;
Obj &obj() { printf( "object\n" ); return o; }
int   arg() { printf( "argument\n" ); return 0; }
int main() { obj().m( arg() ); return 0; }
/* argument -> object の順に出る。-od / -ox でも同じ */
```

そのため、`v[0].get( f() )` のように**オブジェクト側の式が `f()` の副作用で
無効になる**書き方をすると、オブジェクト側を先に確定する処理系（MSVC など）と
結果が食い違います。Watcom は `f()` のあとの状態で `&v[0]` を求めるので、
再確保後の新しい実体を掴みます。逆に、オブジェクト側を先に評価する処理系向けに
書かれたコードを持ち込むと、ここで挙動が変わります。

規格上は不具合ではありませんが、移植のときに踏みやすい差です。

**回避策**: どちらの式にも副作用を置かない。必要なら、オブジェクトも引数も
先に変数へ取り出してから呼ぶ。

---

## この一覧の確からしさについて

- 各項目の見出し直後の **確度** が、その項目の裏付けの強さです。
  - **最小形で再現** … 本文に載せたコードを冒頭の構成でそのままビルドすると
    必ず出ることを確認しています（この一覧のぶんの確認用ソースは
    [test/](test/) には入れていません。本文のコードがそのまま最小形です）。
  - **最小形が作れていない** … 実際のコードで遭遇したものの、切り詰めると
    消えてしまうものです。原因の特定も、直ったかどうかの確認もできていません。
    症状の見え方の参考としてだけ扱ってください。
- 基準にしているのは、master の `39349919cd52aa0fb37b896c79b1331f1dc00b7e` に
  [ccw_bugfix_jp.md](ccw_bugfix_jp.md) の修正を当てたビルドです。修正を当てていない
  ビルドでは、ccw_bugfix_jp.md 側の 40 項目もそのまま残ります。
- 「修正前のビルドでも同じ」と書いた箇所は、修正を当てていない同ソースの
  ビルド（2026-08-31 ビルド）でも同じ結果になることを確かめたものです。
