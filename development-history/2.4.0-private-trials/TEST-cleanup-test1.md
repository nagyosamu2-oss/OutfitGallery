# 解除後の生成品回収 検証版1 / 2026-12-05

基準：公開用Outfit Gallery 2.4.0。DLL識別番号2.4.0.1、画面・ログは2.4.0-cleanup-test1。

## 回収修正

装備セットの再クリック解除で、脱衣成功の確認後に既存の生成品回収処理を呼びます。
成功確認を待っている間や脱衣確認に失敗した場合は回収しません。
回収対象の識別、私物・装着中・お気に入り・追加強化／付呪等の保護条件は変更していません。
武器の復帰動作も維持します。既存台帳に無い装備を推測で生成品として削除しません。

今回の外部ログは、生成時に3点が追跡され、ロード後にセット解除が実行されたものです。
セット解除の成功経路で回収が呼ばれていなかった点を修正しています。
セーブ／ロードで台帳が失われる問題自体を確認・修正したという意味ではありません。
この版でなお残る場合は、保存前とロード後の完全なログで追加調査します。

## 併せて対応した次回予定

メイン画面の衣装名検索は英字の大文字・小文字を区別しません。
日本語を含むUTF-8は変更せず、A–Z/a–zだけ同じ文字として比較します。
説明書・ライセンス類は導入用ZIPのDocs/OutfitGallery/へまとめました。
ソースZIPのREADME位置、DLL・INI・設定案内画像の配置は従来どおりです。

## 確認手順

1. Skyrimを終了し、別MODとして導入してこのDLLを優先してください。元のINIは保持します。
2. 不足品を生成したセットを着用し、再クリックで外して生成品が回収されるか確認します。
3. 同じ条件で着用したまま保存→ロード→詳細ログON→再クリック解除を試します。
4. さらに別の衣装へ変更した場合の回収も確認します。
5. 元から持っていた品や、装着中・保護対象の品が維持されることを確認します。
6. 大文字・小文字の違う衣装名検索が同じ結果になるか確認します。

ログには脱衣確認後に OG-DIAG removal verified ...; cleanup allowed、続いて既存の
OG-DIAG reclaim ... tracked=... が出ます。ロード後も詳細ログをONにしてください。
取得時・保存時・ロード時を含む、切り抜いていないOutfitGallery.logが有用です。
戻す場合はゲームを終了し、この検証版を無効にして2.4.0へ戻します。

MSVC Releaseと90件の選択テストで確認。TrashVirtualPathSafetyは既存のワークスペース制限で除外。
ゲーム内動作、外部報告者の環境での改善は未確認です。
公開2.4.0のZIP・GitHub・実際の導入先は変更していません。

## English

This experimental build fixes a missing cleanup call after successful outfit-set
removal. Cleanup uses the existing generated-item ledger and protection rules;
it does not guess that untracked possessions were generated. Failed/pending
removal does not trigger cleanup. Original-weapon return behavior is preserved.

The provided logs show a removal operation after loading, whose success path
did not run cleanup. This does not yet prove a separate loss of tracking across
save/load has been fixed. Please test repeat-click removal both before and after
save/load, and also switching to a different outfit. Enable detailed logging
again after loading and provide the complete logs if items still remain.

Also includes case-insensitive English outfit-name search and moves runtime
documentation into Docs/OutfitGallery to avoid root README conflicts.
Keep your INI. Install as a separate mod with this DLL taking priority; exit
Skyrim before changing DLLs. Disable this test mod to return to 2.4.0.
