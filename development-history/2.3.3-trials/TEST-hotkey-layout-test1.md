# OutfitGallery 2.3.3-hotkey-layout-test1

2026-11-30 / DLL metadata 2.3.4.12（試験版識別用）

メインの「登録キー設定」を「ショートカット設定」へ変更しました。
ギャラリー起動用と写真登録用を別の見出しに分けています。

- 表示中のキーボード／パッドのキーを押すと変更。
- メインキーとサブキーは別々のボタンで表示し、間に余白を配置。
- キーボードとパッドはそれぞれ1行。サブキー解除も各行へ配置。
- 組み合わせ方・長押し・他MODとの重複・登録キーの制約は［？］へ集約。
- 写真登録キーも現在のキーをボタンに表示。
- 自動着替えのショートカットも同じ並びに統一。

既存のキー設定を引き継ぎます。サブキーの追加は任意です。
ギャラリーのキーボード起動キーは従来どおり必須なので、解除ボタンはありません。
キー取得モード・保存時の競合確認・実際の起動条件は従来の処理を使います。
召喚武器修正・ランチャー改善など、2.3.3-finalまでの内容を含みます。

試していただきたい項目：
1. ショートカット設定の並び・［？］の説明が読みやすいこと。
2. 起動キーとサブキーをそれぞれ変更・解除できること。
3. 写真の登録キーを変更し、従来どおり登録できること。
4. 自動着替えのショートカットも設定・実行できること。

SMF設定ファイル・SkyUI/PNGII素材は同梱なし。PNGIIはアイコンだけの任意対応。
旧公開用ZIPは保持しています。配置・ゲーム起動・Git同期・公開は未実施です。

Gallery and automatic-outfit shortcuts now use compact keyboard/gamepad rows,
separate optional subkey controls, and [?] help for detailed guidance. Registration
shortcuts show their current keys directly on buttons. Existing capture modes,
validation and activation logic are retained. Gameplay verification is pending.
