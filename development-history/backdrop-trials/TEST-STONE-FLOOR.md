# Outfit Gallery 2.6.3-stonefloor-test1

石壁選択時の床を、グレーの床からホワイトランの石畳へ変更した試作版です。背景色・背景ライト・照射プリセット・小窓配置・Cinematic DoF連携はtest4から維持しています。

撮影照明 → 撮影背景 →「石壁」を選び、「背景の床を表示」をONにしてください。同じチェックをOFFにすれば、ゲーム中の地面を使えます。「床の高さ」で既存の地面との重なりや足元の位置を調整できます。背景の大きさを変えると、石壁と石畳を一緒に拡大縮小します。

WRWallStrRubbled02Free.nif自体には撮影用の床はありません。今回追加した床はGallery独自の平面（幅10m、前後6.6m、4頂点・2三角形、衝突なし）です。ゲーム内の `textures/architecture/whiterun/wrstonefloor01.dds` と `wrstonefloor01_n.dds` を参照して、約2mごとに繰り返します。床は壁の下端より少し奥まで延ばしています。

バニラの壁NIF・石畳DDSは配布物に同梱していません。導入済みのテクスチャ置換は反映されます。生成用ソースは `tools/backdrop_nif_builder/create_stone_floor.cpp` です。niflyは開発時の生成ツールのみで、DLLにはリンクしません。

この試作ZIP一式をMO2で既存のOutfit Galleryより優先して導入してください。個人の写真・装備・設定を削除する必要はありません。ビルド・自動テストとパッケージ検証結果は BUILD-CHECKS-stonefloor-test1.txt を参照してください。

新しい床の石の大きさ、壁とのつなぎ目、足元の高さ、背景ライトや保存写真への反映は実機未確認です。まず全身撮影で確認してください。
