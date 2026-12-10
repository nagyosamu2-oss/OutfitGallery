# Outfit Gallery 2.6.2 — 2026-12-11

## 2.6.1からの更新内容

- 撮影エフェクトを追加しました。キラキラ・花びら・星・星2・落ち葉・白い羽・黒い羽・雪の結晶の8種類を選べます。
- 「ゆっくり舞う」「上から舞い落ちる」「風に流れる」「吹き上がる」「対象の周囲を旋回」の動きプリセットと、詳細調整に対応します。雪の「ゆっくり舞う」は低速で下へ舞う設定です。
- 密度・粒の大きさ・広がる範囲・不透明度・明るさ・上下位置、速度・流れ・浮遊感・ゆらぎ・ランダム感・表示時間・旋回方向を調整できます。
- 粒サイズの初期値は1.30倍。「撮影エフェクトを使用」の右に「初期値に戻す」を用意しました。種類とON/OFFを維持して共通設定と選択中の動きプリセットを戻し、カスタムは「ゆっくり舞う」に戻します。
- エフェクトの設定窓は暗い半透明で、開いたまま窓外の操作も可能です。起動ボタンは撮影照明→撮影背景の色ボタン列の右側にあります。
- 保存写真へエフェクトを写せます。Gallery終了・ロード時に撤去し、新しいGalleryセッションではOFFで始まります。調整値はゲーム起動中のみ保持します。

## Changes since 2.6.1

- Added eight photo effects: Sparkles, Petals, Stars, Pop Stars, Autumn leaves, White feathers, Black feathers and Snow crystals.
- Includes Gentle drift, Falling, Wind drift, Updraft and Orbit subject motion presets, plus custom motion controls. Gentle snow uses a slow downward drift.
- Adjust density, particle size/spread/opacity/brightness/height, speed, vertical/horizontal drift, floatiness, sway, randomness, lifetime and orbit direction.
- Default particle size is 1.30x. Reset effect settings beside Enable photo effects preserves the effect type and ON/OFF, resets common controls and reapplies the selected motion preset. Custom returns to Gentle drift.
- The dark translucent, non-modal settings window is opened from Photo lighting → Studio backdrop, at the right of the colour buttons. The backdrop itself can remain OFF.
- Effects are included in saved photos. They are removed on Gallery exit/load and start OFF in each new Gallery session. Adjustments are kept only for the current game process.

## 導入・更新 / Updating

Skyrimを終了し、ZIP全体を更新してください。専用エフェクトのNIF・テクスチャも必要です。既存の衣装、写真、INI、設定、Library.json、FollowerAutoAssignments.json、Translation.jsonなどは保持してください。MO2ではOverwrite・出力MOD・旧MOD内の保存データもご確認ください。ニューゲームや衣装の再登録は不要です。

Exit Skyrim and update the full ZIP, including effect meshes and textures. Keep existing outfits, photos, INI, settings, library, follower assignments and translations, including data in MO2 Overwrite/output mods or older mod folders. No new game or outfit re-registration is needed.

## 操作と補足 / Usage notes

電球→撮影背景を展開→「撮影エフェクト」→「撮影エフェクトを使用」。エフェクトは背景がOFFでも使用できます。窓のXは設定窓だけを閉じます。エフェクトを止めるには使用チェックをOFFにするかGalleryを閉じます。

種類・旋回・表示時間を変えた直後など、粒の出現を待つ必要があります。一時停止中に新しい粒が出ない場合は解除してから撮影してください。待機中の案内を表示します。

Bulb → expand Studio backdrop → Photo effects → Enable photo effects. Effects do not require the backdrop to be ON. The window X closes only its controls; disable the checkbox or close Gallery to stop the effect. After changing effect type, orbit or lifetime, particles may need time to appear. Resume a paused scene before capture if prompted.

Screenshot Lighting Assistant本体は不要です。素材はGallery専用パスで同梱しています。既存の4色背景・照明・着替え編集などは引き継ぎます。素材とコードの出典・ライセンスはTHIRD_PARTY.md、LICENSESと対応ソースをご覧ください。

Screenshot Lighting Assistant is not required. Assets use Gallery-specific paths. Existing backdrop, lighting and outfit features are retained. Credits, licences and matching source details are in THIRD_PARTY.md and LICENSES.
