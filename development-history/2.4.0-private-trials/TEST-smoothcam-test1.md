# Outfit Gallery 2.4.0-smoothcam-test1

未公開の検証版 / DLL metadata 2.4.0.2 / 2026-12-05

## 今回の変更
SmoothCamのAPI要求は従来のPostPostLoadに加え、データ読み込み後とギャラリーを開く時にも、未取得の場合だけ再試行します。成功した受信登録は繰り返さず、失敗時の再試行は最低1秒間隔です。API取得後は追加要求しません。カメラ所有権の要求・拒否時の中止・終了時の返却は従来どおりです。

基にしたcleanup-test1の3項目（再クリック解除後の生成品回収、英字大小文字を区別しないメインギャラリー検索、Docs/OutfitGallery/への説明書整理）を含みます。生成品管理台帳、既存品保護、INI、写真、プリセット、翻訳は今回変更していません。DHH互換パッチは別物です。

## 導入と確認
1. Skyrimを終了します。通常のMOD管理方法で2.4.0のDLLよりこの検証版のDLLを優先させてください。別名DLLとして同時に読み込ませないでください。既存INI・写真・プリセットを保持してください。
2. SmoothCamを有効にしたままSkyrimを再起動し、通常のセーブを読み込みます。
3. ギャラリーを開く、閉じる、再度開く操作を試し、終了後に通常カメラへ戻ることを確認します。
4. 未表示の場合は1秒以上空けてもう一度開いてください。APIが依然取得できない場合、安全のため表示を中止します。
5. 成功・失敗どちらの場合も、同じゲーム起動のOutfitGallery.log、SmoothCam.log、skse64.logを保存してください。OG-SMOOTHCAM-RETRY1のlistener、request phase、callback、acquiredの記録で確認します。
6. 比較環境ではSmoothCam有効で通常起動、SmoothCamなしでの起動も確認してください。可能なら頭・小物、通常着替え、重ね着とカメラ終了後の状態も確認してください。

元に戻す場合はゲーム終了後、この検証版を無効にして元の2.4.0 DLLを使用してください。セーブや設定を削除する必要はありません。

## 相手に添える英文
Please try this test build with SmoothCam enabled. It retries the API request if the startup request was missed, while keeping the existing camera-control safety checks. Please restart Skyrim, try opening and closing the gallery, then send OutfitGallery.log, SmoothCam.log and skse64.log from that session, even if it works. Keep your existing settings, photos and presets. This is a test build, not a public release.

## 検証範囲
MSVC Releaseビルドと91件の選択テスト成功。新しいテストは起動通知欠落後の復旧、応答なし、登録失敗、送信失敗、同期コールバック、連打抑制、取得済み再要求抑止、SmoothCamなしを確認します。TrashVirtualPathSafetyは従来と同じ環境制約により対象外。実機での改善は未確認で、相手の確認待ちです。ゲーム環境への自動導入・公開・GitHub同期は行っていません。
