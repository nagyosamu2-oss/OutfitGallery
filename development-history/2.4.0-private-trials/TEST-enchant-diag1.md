# Outfit Gallery 2.4.0-enchant-diag1

未公開・原因調査用 / DLL metadata 2.4.0.3 / 2026-12-06

## 目的
「Enchantment recipe size invalid」で保存が止まる装備を特定する診断版です。付呪の再現制限・安全確認は緩和せず、元のエラーと登録中止を維持します。失敗時のみ常時有効のOG-ENCHANT-DIAG1ログで装備名・FormID・プラグイン・効果数・最初に失敗した効果番号（1から数える）・処理段階・原因を記録します。通常ログのままでこの失敗診断は出ます。

構造を取得できた後の検証失敗では、その装備の付呪レシピもログに含めます。空になったデータの長さだけで、付呪が強すぎる・多すぎるとは判断しません。全装備の全不具合を一括で列挙する版ではなく、保存で最初に止まった装備を特定します。

## テスト手順
1. Skyrimを終了してから、2.4.0のOutfitGallery.dllよりこの診断版のDLLを優先させます。別名DLLとして同時ロードせず、INI・既存写真・プリセット・セーブは保持してください。
2. ゲームを再起動し、以前エラーが出た装備の組み合わせで、一度保存を試してください。新しい空のプリセット名で試すと既存登録を上書きせずに確認できます。
3. 同じエラーになること自体は想定内です。直す版ではなく、理由を記録する版です。何を試したかと完全なOutfitGallery.logを送ってください。
4. ログで対象が分かった後、その装備だけの再現と付呪内容のスクリーンショット、付呪作成に使ったMOD名を確認します。最初から全装備を1個ずつ調べる必要はありません。
5. 元に戻すにはゲーム終了後に診断版を無効にし、元のDLLへ戻してください。

## 英文案内
Please try this diagnostic build with the same equipment combination that caused the error, then attempt to save it once and send the complete OutfitGallery.log. The same error may still appear: this build adds diagnostic information rather than changing enchantment support. Please keep your existing settings, photos, presets and saves. We can use the log to identify the first affected item before asking you to test items individually.

## 含まれる変更と検証範囲
smoothcam-test1（API再取得）とcleanup-test1（再クリック解除後の回収、衣装名検索の英字大小文字対応、Docs/OutfitGallery/への説明書整理）を継承しています。相手の付呪問題が実機で特定できるかは確認待ちです。

MSVC Releaseビルド、92件の選択テスト通過。新しいテストは旧実装とシグネチャの出力・拒否結果を比較し、13効果、条件付き効果、動的参照、欠落効果、非有限値、効果数・サイズ超過などを確認します。TrashVirtualPathSafetyは従来と同じ環境制約により除外。既存品・付呪・ベースレコードへ診断のための変更は加えません。元からの登録処理自体は変更していません。

公開版ではありません。公開・ゲーム環境への自動導入・GitHub同期は行っていません。SmoothCam検証版のZIPも変更していません。
