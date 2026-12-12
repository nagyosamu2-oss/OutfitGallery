# Outfit Gallery 2.6.4 — Camera compatibility

## Camera compatibility

**Improved Alternate Conversation Camera:** With its SmoothCam compatibility mode enabled, Gallery may stop opening after a conversation (error 4). Disable **SmoothCam compatibility mode in IACC’s MCM**, then **restart Skyrim**. Turning it off after the issue occurs may not release the camera until restarting. Both IACC and SmoothCam can remain installed.

**FreeFlyCam:** In some setups, FreeFlyCam camera input can conflict with Gallery and cause shaking or prevent mouse interaction. Temporarily disable FreeFlyCam and restart Skyrim to compare. This was confirmed in one reported setup; it does not establish a conflict with every camera mod. Gallery’s F8 screen is an ImGui window, with no dedicated native Skyrim menu name for a `bOutfitGallery` whitelist entry.

## Detailed diagnostic logs

Enable **Record detailed diagnostic log** in Gallery’s Options or **SKSE Menu Framework → Outfit Gallery → Photo presets**. Reproduce the issue, then preserve the full **OutfitGallery.log** and **skse64.log** from the same run before restarting; include SmoothCam.log when installed. The Show log location button is beside the option. Logging samples camera/input state; it does not automatically fix or identify every conflict. Individual typed text is not recorded.

## カメラMODとの併用

**Improved Alternate Conversation Camera：** MCMのSmoothCam互換モードが有効だと、会話後にGalleryを開けなくなる場合があります（エラー4）。**IACC側のSmoothCam互換モードをOFFにして、Skyrimを再起動**してください。発生後にOFFにするだけでは制御が解放されない場合があります。IACC本体・SmoothCamのアンインストールは不要です。

**FreeFlyCam：** 一部環境でGalleryのカメラ操作と競合し、マウス移動で画面が揺れる・メニューを操作しにくい報告があります。FreeFlyCamを一時無効にして再起動し比較してください。1件の環境で解消確認済みで、全環境の競合を断定するものではありません。F8のメイン画面はImGuiのため、Skyrim Souls REへ追加する専用のネイティブメニュー名はありません。

## 詳細ログ

Galleryのオプション、または **SKSE Menu Framework → Outfit Gallery → Photo presets** から詳細ログをONにできます。症状を再現し、再起動前に同じ回のOutfitGallery.log・skse64.log、SmoothCam使用中ならSmoothCam.logを保存してください。ログ場所ボタンも利用できます。診断は原因調査用で、自動修復機能ではありません。入力した文章そのものは記録しません。


## My Precious...es - Multiple Rings SKSE

Its extra rings use its own virtual finger assignments. Outfit Gallery 2.6.2 registers standard worn equipment, but does not capture/restore those extra-ring assignments. The ordinary ring remains supported. Separate cross-plugin integration would be needed; this release does not modify MyPreciouses.

追加の指輪はMOD独自の仮想スロット管理のため、2.6.2ではその指別配置を登録・復元できません。通常の指輪は従来どおりです。MyPreciousesのDLLを変更するパッチは含みません。

## Optional Cinematic DoF integration

Retains 2.6.3's OutfitGallery_GetPreviewTargetV1 API. A compatible Cinematic DoF Standalone reads the selected preview actor (integration introduced in 1.0.16). No DoF dependency is added to Gallery; without a consumer, Gallery works normally. Closing Gallery clears the temporary actor. Original DoF presets are not edited.

Stone wall/floor appearance follows game asset replacements. The original stone floor plane uses WRStoneFloor01 diffuse/normal textures; these are not bundled. Studio and backdrop lights remain temporary and visual-only.

## 2.6.5 movement and poses

元のポーズmodと、そのアニメーションが登録された生成済みのビヘイビアが必要です。FNIS形式の単独・小物なしポーズが対象です。Poser Hotkeys Plus自体はGalleryからの再生に必須ではありません。アニメーションファイルは配布・コピーしません。OAR/DARの差し替え待機、武器構えなど複数クリップの合成、小物付き・ペアポーズ、アニメーション途中の姿勢の保存には対応していません。ランダム候補は導入済みの対応リストに依存します。

The original pose mod and generated behaviour registering its animations must remain installed. Supports single-actor, no-prop poses registered in FNIS-format lists. Poser Hotkeys Plus itself is not required for Gallery playback. No animation assets are bundled or copied. Arbitrary OAR/DAR replacement idles, multi-clip weapon stances, prop/paired poses and snapshots of an animation's intermediate frame are not supported. Browse candidates depend on installed compatible lists.


Motion Matching Locomotion sheathed entry was user-tested. TDM remains optional; other movement-control conflicts are not universally bypassed. Gallery only releases control it owns.
