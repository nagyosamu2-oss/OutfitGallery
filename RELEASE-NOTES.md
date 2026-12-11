# Outfit Gallery 2.6.4 — 2026-12-11

## 日本語

- 撮影背景に「石壁」を追加。ホワイトランの城壁と石畳を組み合わせ、鎧などに合う背景として使用できます。床は個別に表示を切り替えられます。
- 既存のグレー・黒・白・ピンクに加え、カラーピッカー／RGB入力による背景色のカスタムに対応しました。背景の壁と床を同じ色にできます。
- 「フェイスライト」の右に独立した「背景ライト」を追加。背景オブジェクトを表示せず、ゲーム中の壁などを照らす用途にも使用できます。
- 背景ライトは移動できる小窓で、強さ（最大6.0）・広がり・左右・高さを調整できます。「白・暖色・青・カスタム」、下から／中央を照らす2つのプリセットとリセットを用意しました。カスタム編集は現在のライト色を引き継ぎます。
- 小窓の余白を詰め、背景ライトの入口を照明の列へ整理しました。Gallery終了・ロードや対象変更時には一時的な背景・ライトを撤去します。
- 2.6.3のCinematic DoF Standaloneとの任意連携を維持。プレビュー中の選択人物を公開し、Gallery終了時に一時対象を解除します。連携はCinematic DoF Standalone 1.0.16で導入されました。DoF本体はGalleryの必須条件ではありません。

背景と背景ライトの数値・カスタム色はゲーム起動中に保持し、ゲーム再起動後は既定値へ戻ります。Galleryを開き直す時は両方OFFから開始します。背景のON/OFFはライトのON/OFFに影響しません。

## English

- Added a stone-wall backdrop with Whiterun cobblestone flooring, suitable for armour and Skyrim-themed portraits. The floor can be toggled separately.
- Added custom backdrop colours using a colour picker and RGB input, alongside Grey, Black, White and Pink. The studio wall and floor share the chosen colour.
- Added an independent Backdrop light beside Face light. It also works without a backdrop object, allowing existing walls and scenery to be lit.
- The movable non-modal window provides strength (up to 6.0), spread, horizontal position and height; White, Warm, Blue and Custom colours; two lighting presets and Reset. Custom starts from the current light colour.
- Reduced unused window space and grouped the launcher with the other lighting controls. Temporary backgrounds and lights are removed on Gallery exit, load or target/scene changes.
- Preserved 2.6.3's optional Cinematic DoF Standalone integration: publish the selected preview actor and clear the temporary target on close. This integration was introduced with Cinematic DoF Standalone 1.0.16. DoF is not required to use Gallery.

Backdrop/light values and custom colours are retained during the game process, not across game restarts. New Gallery sessions begin with both OFF. Their ON/OFF switches are independent.

## 更新 / Installation

Skyrimを終了して更新してください。通常の配布ZIPは一式、Update ZIPは個人用INIを上書きしないよう既定INIを省いた更新用です。写真・装備・個人設定を削除する必要はありません。試作版を使っていた場合は、そのDLLが正式版を上書きしないよう優先順位を確認してください。

Exit Skyrim before updating. The main ZIP is a complete installation; the Update ZIP omits the default INI to preserve custom configuration. Existing photos, outfits and personal settings are retained. Ensure older trial DLLs do not override this version.

## 素材 / Assets

石壁・石畳はゲーム内素材を参照し、BethesdaのNIF・DDSの複製は同梱していません。石畳用の平面と単色背景は独自モデルです。テクスチャ置換・環境光・描画設定によって見え方は変わります。

The stone wall and cobblestone textures are referenced from the installed game; Bethesda meshes/textures are not redistributed. The floor plane and studio backdrops are original assets. Replacers and rendering/lighting settings affect appearance.

## 検証 / Validation

実機確認済みstonefloor-test1が基準です。公開版の製品コードはmain.cppの版表記のみ変更。104件の選択自動テスト、DoF公開API・DLL情報・素材とソースの一致・配布ZIPを検証します。正式版ラベルで再ビルドしたDLL自体は実機未起動です。全対応ランタイムや環境での網羅的検証は行っていません。

Based on the user-confirmed stonefloor-test1. Production code differs only in main.cpp version labels. Validation covers 104 selected tests, the DoF export and DLL metadata, source/asset parity and archives. The rebuilt public-labelled DLL has not been independently launched in-game; all supported runtimes/modlists are not exhaustively tested.
