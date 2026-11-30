# OutfitGallery 2.3.3-dual-generation-test1

2026-11-30 / DLL metadata 2.3.4.15（試験版識別用）

同じ片手武器を左右に登録した二刀流セットの復元を改善する試験版です。

- 登録済みの2本を個体番号で特定できれば、その2本を使います。
- 個体が失われていて「不足装備を追加」がONなら、左右とも新しい武器を生成します。
- 同じ武器が0本・1本・2本以上ある場合でも、生成する際は新しい2本でそろえます。
- 他の同名武器を推測で左右へ割り当てず、新規の2本を異なる個体番号で検証します。
- 左右それぞれの保存した強化値を使います（保存強化の再現設定がONの場合）。
- 生成品の回収は検証済みの個体番号単位。通常入手した私物を生成品として扱いません。
- 一度確認した新しい個体を、元の登録に対する現在セーブの対応先として記憶します。
- 生成OFFでは、登録した所持品の特定に従来どおり厳密な判定を使います。

既存の生成用extra-list作成・新規ID予約・生成前後の+1本・個体数1・新規IDの
検証を1本ずつ実行します。2本を確認してから持ち替えを始めます。
2本目などの生成検証に失敗した場合は、その武器の追加生成を停止します。
確認できた途中の生成品が残る場合があります。推測での削除や連続再生成はしません。
個体情報のない旧形式・壊れた登録は、引き続き再登録が必要な場合があります。
カスタム付呪の再現など、従来対応外の内容を追加する変更ではありません。

確認していただきたい項目：
1. 元のデイドラの剣2本のセットを、再登録せず選択できるか。
2. 0本／1本／別の2本を所持している時に、新しい2本で二刀流になるか。
3. ほかの武器へ切り替えて戻っても再度使えるか。
4. 通常入手した同名武器・強化品などが消えたり書き換わったりしないか。
5. 既存の片手武器・両手武器・弓・魔法セットもこれまで通り使えるか。

採用済みの登録キー設定UI（キーボード解除なし）を含みます。
PNGIIは任意対応で素材の同梱なし。SMF設定ファイルも同梱していません。
旧公開用ZIP・ソースを保持。自動配置・ゲーム起動・Git同期・公開は未実施です。

Same-base dual wield recovery: reuse an exact registered pair when available.
If identities are missing and generation is enabled, create two new one-handed
weapons as independently verified singleton instances, even with owned copies.
Bind each newly created UID to its intended hand before equipping. Existing
owned items are not guessed or claimed as generated copies. Per-hand saved
smithing follows the existing reproduction option. Failed pair generation is
blocked against repeated additions; a verified partial creation may remain.
Gameplay verification is pending.
