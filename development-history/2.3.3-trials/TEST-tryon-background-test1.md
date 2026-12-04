# OutfitGallery 2.3.3-tryon-background-test1

2026-12-01 / DLL metadata 2.3.5.1（試験版識別用）

「装備カスタマイズ」と「プラグインの装備を取得」の取得確認画面を
背景不透明に変更しました。メインUIの透過設定にかかわらず、背後の
ギャラリーや文字が透けないようにします。既存の装備管理などの
ダイアログと同じ SetNextWindowBgAlpha(1.f) を使っています。

機能変更は2画面の背景指定のみです。公開2.3.3-final3を基準にしています。
部品のクリック切り替え・一覧配置・履歴機能などは追加していません。
MSVC DLLビルドとソース差分・メタデータ・ZIPを確認します。
表示だけの小さな変更なので、変更のない74テストは再実行しません。
ゲーム内での表示は確認待ちです。旧ZIP・ソースは保持しています。
SMF設定ファイル・SkyUI/PNGII素材の同梱なし。配置・起動・Git同期・公開は未実施。

The Customize equipment window and Acquire plugin equipment confirmation now
use fully opaque backgrounds. Only these two background overrides and trial
version labels differ from public 2.3.3-final3. No inventory, try-on or transmog
logic changes. Gameplay appearance verification is pending.
