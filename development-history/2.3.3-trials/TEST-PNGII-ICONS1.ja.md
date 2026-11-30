# PNG Icon Injectorの標準素材を参照するお試し版

OutfitGallery 2.3.3-pngii-icons-test1 / 内部識別2.3.4.9

## 導入と確認

1. MO2で「PNG Icon Injector」を有効にしてください。今回確認した標準素材は1.0.6のSVGです。
2. このZIPを別MODとして導入し、以前のOutfitGalleryお試し版より優先してください。
3. ゲームを再起動し、魔法入りセットのアイコンを確認してください。
4. 左手は左下、右手は右下、シャウト／パワーは右下アイコンの上です。メイン一覧・整理・ランチャーで共通です。

参照するゲーム内パス：Data/Interface/PNGIconInjector/base/
MO2のインストール先を直接指定しないため、ユーザーごとのドライブ／MODフォルダー名には依存しません。

## 対象の標準素材

default_alteration、default_illusion、default_destruction、default_conjuration、default_restoration、default_power、default_shout、magic_fire、magic_frost、magic_shock。
同じ名前のSVGを優先し、なければPNGを参照します。火・氷・雷の色分けと配置は以前の処理を維持しています。
これは標準素材の直接参照です。PNGII/I4の個別ルールやカスタムパックの設定を問い合わせ、魔法一覧の全アイコンを一致させる連携ではありません。

## 任意対応

PNG Icon Injectorを入れていない場合や標準素材が見つからない場合は、そのアイコンを表示しません。武器・魔法・シャウトの登録や選択は引き続き使えます。
OutfitGalleryの旧Iconsフォルダーに残ったSkyUI書き出しPNGは、この版では参照しません。
素材がなくても警告の繰り返しや毎フレームのディスク検索を発生させないよう、有無をキャッシュします。
導入・有効化・素材の差し替え後はゲームを再起動してください。

SVGの読み込み・表示用変換はOutfitGallery内部で行い、PNGIIのDLLやAPIを直接呼び出しません。
変換した画像をファイルへ書き出さず、既存の表示テクスチャキャッシュで管理します。
SVG/PNG本体やPNGIIのDLL・設定は、このZIPにもソースZIPにも同梱していません。
SMFの設定ファイルも同梱せず、元MODのファイルを変更しません。

## 維持する内容

確認済みのランダム自動着替え、通常／重ね着、魔法・声枠の登録、未習得の部分スキップと通知、ページ、サブキー、Bでセット展開だけ閉じる修正を引き継ぎます。
ゲーム状態を変更する処理は差し替えていません。公開版への整理は、この素材参照方式を確認してから再開します。

SVG描画はNanoSVGを使用し、ライセンスと出典をLICENSES/NanoSVG.txt、THIRD_PARTY.mdへ記載しました。
ゲーム内の表示確認はユーザー待ちです。自動テスト結果はBUILD-CHECKS-PNGII-ICONS1.txtを参照してください。
