# 納刀時の起動互換 — MISL試作1（2026-12-12）

Outfit Gallery 2.6.4 misl-test1 / DLL metadata 2.6.4.7。
ポーズ試作6を土台にした確認用です。ポーズタブ・ゴミ箱等の変更も含みます。正式版の公開物は置き換えていません。

## 目的

ユーザー環境でMotion Matching Locomotion導入後、納刀時はresult=4（別pluginがTDMの方向移動無効化を所有、owner115）で起動拒否、抜刀時はresult=0（Gallery自身のowner140）で起動成功を確認。抜刀は撮影ポーズが変わるため回避策にしない方針です。

今回は、TDMが既に別pluginによって方向移動を無効化されている場合、その制御を保持したまま納刀状態で起動を続けます。従来のFluid Motion限定条件を、公開APIの実際の状態確認へ置き換えました。相手modの設定変更・DLL改変・強制解除は行いません。

## 確認手順

1. Motion Matching LocomotionとTDMを普段の設定のまま使い、納刀状態でGalleryを開いてください。
2. 起動した場合、納刀状態の姿勢が保たれ、カメラ操作・着替え・撮影ができるかを確認してください。ポーズプリセットを使っている場合は、その再生も確認してください。
3. Galleryを閉じた後、移動・方向転換・納刀／抜刀が正常かを確認してください。もう一度納刀状態で開いて閉じる操作も試してください。
4. ゲームを再起動する前のOutfitGallery.logを確認します。

ログにはOG-MOVEMENT-COMPAT1を記録します。
- phase=open: 自分のhandle、要求result、要求前後のowner、方向移動の実状態、判断mode、weaponDrawn。
- mode=0: 拒否、mode=1: Gallery自身が取得、mode=2: 外部所有を保持して起動。
- 納刀状態はweaponDrawn=false。result=4かつmode=2なら今回の経路です。
- phase=maintain: 外部modが制御を解放した後、Galleryが取得できたか、または安全な状態を維持できず中断したか。
- phase=release: localOwned=falseならGalleryは方向移動の解除APIを呼びません。

実際に方向移動が有効なまま、ownerが不正、APIがMustKeep等を返す場合は引き続き起動を拒否します。起動後に外部modが所有を解放した場合は取得を再要求し、取得できない／既に無効でもない場合はGalleryを閉じます。

この試作は起動判定と制御所有の扱いを調整したものです。MISLocomotion自身の全アニメーション・ポーズ互換を保証するものではなく、納刀状態での実機確認はこれからです。必要なら次段階で公式API連携を検討します。

## 保全と検証

ポーズ再生・登録・写真処理・UI、カメラ描画、照明・背景・DoF契約は試作6から維持。外部所有者を解放せず、自分に許可された制御だけを終了時に解放します。個人設定・写真・登録ファイルは同梱しません。MO2自動導入・Git更新・外部公開なし。

Releaseビルドと選択テストの結果はBUILD-CHECKS-MISL-TEST1.txt参照。ゲーム内成功は未確認です。
