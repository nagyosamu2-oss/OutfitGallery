# Outfit Gallery 2.6.3-backdrop-colour-test1

## 使い方

このZIP一式をMO2で導入し、既存のOutfit Galleryより優先してください。写真・装備・個人設定を削除する必要はありません。

撮影照明 → 撮影背景 →「カスタム」を選び、隣の色見本をクリックするとカラーピッカーが開きます。ピッカー内のRGB欄でも調整できます。色を編集するとカスタム背景へ切り替わります。背景の壁と床を同じ色にし、「背景の床を表示」で床を切り替えられます。

グレー・黒・白・ピンクの既存ボタンも使用できます。他の背景へ切り替えてもカスタム色は保持します。「背景位置をリセット」は色を保って位置・大きさを戻します。ゲーム起動中は色を保持し、ゲーム再起動後は既定色に戻ります。Galleryを開き直した時は従来どおり背景OFFで開始します。

石壁背景もこの試作に取り込んでいます。バニラのホワイトラン城壁を参照し、衝突リンクを外した表示用クローンを使います。石壁をカスタム色で塗り替える機能ではありません。床はグレーです。

この版は提供された2.6.3ソースをベースにしています。Cinematic DoF Standalone連携用の `OutfitGallery_GetPreviewTargetV1`、`PreviewFocus.h`、開始時の対象設定・終了時の解除を維持しています。

## 実機で確認したい点

- カスタム色の反映、床ON/OFF、単色・石壁との切り替え。
- 色を変更した後の写真保存と一時プレビューへの反映。
- DoFがプレビューで選択している人物に追従すること。
- 対象変更、背景OFF、Gallery終了、ロード時の撤去。

ビルドと自動チェック結果は BUILD-CHECKS-backdrop-colour-test1.txt に記載。ゲーム内の描画・ピッカー操作・写真保存・DoF連携はこの新しいDLLでは未確認です。

## Rendering implementation

The default lit backdrop shader is retained, with no emissive tint, skin/hair shader substitution, custom renderer hooks or runtime texture-file writes. A single immutable, original 512×512 RGBA8 RGB666 atlas provides 64 levels per channel (262,144 colours). A private property and unique material select one texel by a zero UV scale and texel-centre offset. The atlas has one mip. Quantisation differs from the picker's 8-bit input by at most 2/255 per channel; lighting and tone mapping also affect the visible colour.

The palette is shared read-only. Mutable shader/material state belongs to the backdrop clone, so cached models and other objects are not recoloured. Colour changes use the existing revision/capture gate and are applied on the game thread. Position reset preserves custom colour. Numerical settings remain process-local as before.

Generate Custom.dds with `tools/backdrop_nif_builder/create_textures.py`, then run the existing backdrop builder with `StudioBackdropCustom.nif Custom`. The original custom backdrop mesh is identical in shape to the existing studio background; its diffuse path refers to Custom.dds. The development-only nifly dependency and licence notices remain included. No vanilla wall assets are redistributed.
