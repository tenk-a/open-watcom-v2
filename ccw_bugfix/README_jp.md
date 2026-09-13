# ccwrap 作成でみつかった watcom バグ関係

ccwrap は 主に watcom/vc c++03 コンパイラ向けに
c++上位規格ライブラリを追加するプロジェクトで、
現在は AI(claude code) に全面的に作業させている。

https://github.com/tenk-a/ccwrap.git

その作成中に判明した watcom c/c++ のエラーについて、
2026-08-?? の watcom コンパイラ自体を claude code に
デバッグさせたところ、いくつか修正できた模様。

本家に修正送るには、こちらの理解が足りてないし
watcomコンパイラ内部を詳細に知る余裕もないので
とりあえず、野良修正で、ccwrap環境で試すだけ。

ものによっては互換的に直さないほうがよかったかもと
思わないでもなく。
__cplusplus 値とか敢えて直さなかったり。

バグ＆修正については
[ccw_bugfix_jp.md](ccw_bugfix_jp.md)、
[ccw_bugs_jp.md](ccw_bugs_jp.md)
を参照のこと。
